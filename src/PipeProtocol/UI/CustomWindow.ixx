export module PipeProtocol:UI.CustomWindow;
import std;
import Win32;
import :UI.Window;
import :UI.Messaging;
import :Concepts;

export namespace UI
{
	template<typename T>
	concept WndCreateParamsLike = requires(T t)
	{
		{ t.ExStyle } -> std::convertible_to<Win32::DWORD>;
		{ t.Title } -> std::convertible_to<std::wstring>;
		{ t.Style } -> std::convertible_to<Win32::DWORD>;
		{ t.X } -> std::convertible_to<int>;
		{ t.Y } -> std::convertible_to<int>;
		{ t.Width } -> std::convertible_to<int>;
		{ t.Height } -> std::convertible_to<int>;
		{ t.Parent } -> std::convertible_to<Win32::HWND>;
		{ t.Menu } -> std::convertible_to<Win32::HMENU>;
	};

	struct WindowCreateParams
	{
		Win32::DWORD ExStyle = 0;
		std::optional<std::wstring> Title;
		Win32::DWORD Style = Win32::WindowStyles::OverlappedWindow | Win32::WindowStyles::Visible;
		int X = 0;
		int Y = 0;
		int Width = 800;
		int Height = 600;
		Win32::HWND Parent = nullptr;
		Win32::HMENU Menu = nullptr;
	};

	class CustomWindow : public Window
	{
	public:
		constexpr CustomWindow() = default;

		[[nodiscard]]
		consteval auto GetClassName(this auto&& self) noexcept -> std::wstring_view
		{
			static_assert(Concepts::FalseType<decltype(self)>{}, "GetClassName() must be overridden in derived class");
		}

		[[nodiscard]]
		auto GetDpiForWindow(this auto&& self) noexcept -> unsigned
		{
			return Win32::GetDpiForWindow(self.m_hwnd.get());
		}

	protected:
		void Initialize(this auto&& self, const WindowCreateParams& params)
		{
			constexpr auto HasWndClassExW = 
				requires { { self.GetWndClassExW() } -> std::same_as<Win32::WNDCLASSEXW>; };

			if constexpr (HasWndClassExW)
			{
				auto wndClass = self.GetWndClassExW();
				// Always fill in some members in case the derived class forgot to do so.
				wndClass.cbSize = sizeof(Win32::WNDCLASSEXW);
				wndClass.lpfnWndProc = WndProc<std::remove_cvref_t<decltype(self)>>;
				wndClass.hInstance = Win32::GetModuleHandleW(nullptr);
				auto result = Win32::RegisterClassExW(&wndClass);
				if (not result)
					if (auto error = Win32::GetLastError(); error != Win32::SystemCodes::ClassAlreadyExists)
						throw Error::Win32Error{ error, "RegisterClassExW failed" };
			}
			
			auto hwnd = 
				Win32::CreateWindowExW(
					params.ExStyle,
					self.GetClassName().data(),
					params.Title ? params.Title->data() : nullptr,
					params.Style,
					params.X,
					params.Y,
					params.Width,
					params.Height,
					params.Parent,
					params.Menu,
					Win32::GetModuleHandleW(nullptr),
					&self
				);
			if (not hwnd)
				throw Error::Win32Error{ Win32::GetLastError(), "CreateWindowExW failed" };
			self.m_hwnd = Raii::HwndUniquePtr{hwnd};
			Win32::SetWindowLongPtrW(hwnd, Win32::Gwlp::UserData, reinterpret_cast<Win32::LONG_PTR>(&self));
		}

		auto HandleMessage(
			this auto&& self,
			Win32::HWND hwnd,
			Win32::UINT message,
			Win32::WPARAM wParam,
			Win32::LPARAM lParam
		) -> std::optional<Win32::LRESULT>
		{
			return std::nullopt;
		}

		template<typename TDerived>
		static auto WndProc(
			Win32::HWND hwnd, 
			Win32::UINT message, 
			Win32::WPARAM wParam, 
			Win32::LPARAM lParam
		) -> Win32::LRESULT
		{
			// If no self is attached to the HWND, just forward to DefWindowProcW().
			auto self = reinterpret_cast<TDerived*>(Win32::GetWindowLongPtrW(hwnd, Win32::Gwlp::UserData));
			if (not self)
				return Win32::DefWindowProcW(hwnd, message, wParam, lParam);

			// Destroy messages are special, because we need to detach the self pointer from the window
			// to prevent a double delete when the window is destructed. We still check to see if the 
			// derived class has a handler for the destroy message.
			if (message == Win32::Messages::NonClientDestroy)
			{
				constexpr auto HandlesDestroyMessage = requires { self->HandleMessage(DestroyMessage{}); };
				if constexpr (HandlesDestroyMessage)
					self->HandleMessage(DestroyMessage{.Hwnd = hwnd, .LParam = lParam, .WParam = wParam });
				Win32::SetWindowLongPtrW(hwnd, Win32::Gwlp::UserData, 0);
				self->m_hwnd.release();
				return 0;
			}

			// This is the default case and the main dispatching mechanism. We check to see if the derived 
			// class has a handler for the typed message, and if so, we call it. If not, we forward to 
			// DefWindowProcW.

			auto result =
				[&]<size_t...Ix>(std::index_sequence<Ix...>) -> std::optional<LRESULT>
				{
					auto result = std::optional<LRESULT>{};
					auto wasHandled = (
						// MSVC bug: keep the receiver (target) dependent on this lambda to avoid eager member lookup.
						[&]<typename TMessage = TypedWindowMessage<KnownMessages[Ix]>>(auto* target) -> bool
						{
							if (message != TMessage::Message)
								return false;

							constexpr auto TypedMessageCanBeHandled = requires { target->HandleMessage(TMessage{}); };
							if constexpr (TypedMessageCanBeHandled)
								result = target->HandleMessage(TMessage{ .Hwnd = hwnd, .LParam = lParam, .WParam = wParam });
							return TypedMessageCanBeHandled;
						}(self) or ...);

					// No strongly typed handler handled the message, but does the type support a generic handler?
					if (not wasHandled)
					{
						using TDerived = std::remove_cvref_t<decltype(*self)>;
						constexpr auto GenericMessageCanBeHandled =
							requires (TDerived target){ target->HandleMessage(Win32::HWND{}, Win32::UINT{}, Win32::WPARAM{}, Win32::LPARAM{}); };
						if constexpr (GenericMessageCanBeHandled)
							result = self->HandleMessage(hwnd, message, wParam, lParam);
					}
					return result;
				}(std::make_index_sequence<KnownMessages.size()>{});

			return result ? *result : Win32::DefWindowProcW(hwnd, message, wParam, lParam);
		}
	};
}