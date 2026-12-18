export module PipeProtocol:UI.ControlWindow;
import std;
import Win32;
import :Error;
import :Raii;
import :Concepts;
import :UI.Messaging;
import :UI.Common;

export namespace UI
{
	struct ControlCreateParams
	{
		unsigned ControlId = NextControlId();
		Win32::DWORD ExStyle = 0;
		std::optional<std::wstring> Title;
		Win32::DWORD Style = 0;
		int X = 0;
		int Y = 0;
		int Width = 100;
		int Height = 100;
		Win32::HWND Parent = nullptr;
		Win32::HMENU Menu = nullptr;
	};

	class ControlWindow
	{
	public:
		ControlWindow() = default;

		[[nodiscard]]
		constexpr auto GetClassName(this auto&& self) noexcept -> std::wstring_view
		{
			static_assert(Concepts::FalseType<decltype(self)>{}, "GetClassName() must be overridden in derived class");
		}

		[[nodiscard]]
		constexpr auto GetHwnd() const noexcept -> Win32::HWND
		{
			return m_hwnd.get();
		}
	protected:
		constexpr void Initialize(this auto&& self, const ControlCreateParams& params)
		{
			if constexpr(self.GetClassName() == L"")
				throw Error::RuntimeError{ "GetClassName() must be overridden in derived class" };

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
					reinterpret_cast<Win32::HMENU>(static_cast<Win32::ULONG_PTR>(params.ControlId)),
					Win32::GetModuleHandleW(nullptr),
					&self
				);
			if (not hwnd)
				throw Error::Win32Error{ Win32::GetLastError(), "CreateWindowExW failed" };
			self.m_hwnd = Raii::HwndUniquePtr{ hwnd };

			Win32::SetWindowSubclass(
				hwnd,
				SubclassProc<std::remove_cvref_t<decltype(self)>>,
				0,
				reinterpret_cast<Win32::DWORD_PTR>(&self)
			);
		}

		template<typename TDerived>
		static auto SubclassProc(
			Win32::HWND hwnd,
			Win32::UINT message,
			Win32::WPARAM wParam,
			Win32::LPARAM lParam,
			Win32::UINT_PTR subclassId,
			Win32::DWORD_PTR dwRefData
		) -> Win32::LRESULT
		{
			auto self = reinterpret_cast<TDerived*>(dwRefData);
			if (not self)
			{
				return Win32::DefSubclassProc(hwnd, message, wParam, lParam);
			}
			else if (message == Win32::WindowMessages::NonClientDestroy)
			{
				Win32::RemoveWindowSubclass(hwnd, SubclassProc<TDerived>, 0);
				self->m_hwnd.release();
				return Win32::DefSubclassProc(hwnd, message, wParam, lParam);
			}

			auto result = [&]<size_t...Ix>(std::index_sequence<Ix...>) -> std::optional<LRESULT>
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

			return result ? *result : Win32::DefSubclassProc(hwnd, message, wParam, lParam);
		}

	protected:
		Raii::HwndUniquePtr m_hwnd;
	};
}