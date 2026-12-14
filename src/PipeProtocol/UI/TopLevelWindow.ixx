export module PipeProtocol:UI.TopLevelWindow;
import std;
import Win32;
import :UI.Window;

export namespace UI
{
	struct WndCreateParams
	{
		Win32::DWORD ExStyle = 0;
		std::wstring Title = L"Window";
		Win32::DWORD Style = Win32::WindowStyles::OverlappedWindow | Win32::WindowStyles::Visible;
		int X = 0;
		int Y = 0;
		int Width = 800;
		int Height = 600;
		Win32::HWND Parent = nullptr;
		Win32::HMENU Menu = nullptr;
		Win32::HINSTANCE Instance = nullptr;
	};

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
		{ t.Instance } -> std::convertible_to<Win32::HINSTANCE>;
	};

	class TopLevelWindow : public Window
	{
	public:
		~TopLevelWindow()
		{
			m_hwnd.reset();
		}

		TopLevelWindow(WndCreateParamsLike auto&& params)
		{
			Initialize(std::forward<decltype(params)>(params));
		}

	protected:
		[[nodiscard]]
		constexpr auto GetClassName(this auto&&) noexcept -> std::wstring_view
		{
			return L"TopLevelWindow";
		}

		[[nodiscard]]
		auto GetWndClassExW(this auto&& self) -> Win32::WNDCLASSEXW
		{
			return WNDCLASSEXW{
				.cbSize = sizeof(WNDCLASSEXW),
				.style = 0,
				.lpfnWndProc = WndProc<std::remove_cvref_t<decltype(self)>>,
				.cbClsExtra = 0,
				.cbWndExtra = 0,
				.hInstance = Win32::GetModuleHandleW(nullptr),
				.hIcon = nullptr,
				.hCursor = nullptr,
				.hbrBackground = static_cast<Win32::HBRUSH>(Win32::GetStockObject(Win32::Brushes::White)),
				.lpszMenuName = nullptr,
				.lpszClassName = self.GetClassName().data(),
				.hIconSm = nullptr
			};
		}

		void Initialize(this auto&& self, const WndCreateParamsLike auto& params)
		{
			constexpr auto HasWndClassExW = 
				requires { { self.GetWndClassExW() } -> std::same_as<Win32::WNDCLASSEXW>; };

			if constexpr (HasWndClassExW)
			{
				auto wndClass = self.GetWndClassExW();
				auto result = Win32::RegisterClassExW(&wndClass);
				if (not result)
					if (auto error = Win32::GetLastError(); error != Win32::SystemCodes::ClassAlreadyExists)
						throw Error::Win32Error{ error, "RegisterClassExW failed" };
			}
			
			auto hwnd = 
				Win32::CreateWindowExW(
					params.ExStyle,
					self.GetClassName().data(),
					params.Title.data(),
					params.Style,
					params.X,
					params.Y,
					params.Width,
					params.Height,
					nullptr,
					params.Menu,
					Win32::GetModuleHandleW(nullptr),
					&self
				);
			if (not hwnd)
				throw Error::Win32Error{ Win32::GetLastError(), "CreateWindowExW failed" };
			self.m_hwnd = Raii::HwndUniquePtr{hwnd};
			Win32::SetWindowLongPtrW(hwnd, Win32::Gwlp::UserData, reinterpret_cast<Win32::LONG_PTR>(&self));
		}

		template<typename TDerived>
		static auto WndProc(
			Win32::HWND hwnd, 
			Win32::UINT message, 
			Win32::WPARAM wParam, 
			Win32::LPARAM lParam
		) -> Win32::LRESULT
		{
			switch (message)
			{
				case Win32::Messages::Destroy:
				{
					auto self = reinterpret_cast<TDerived*>(Win32::GetWindowLongPtrW(hwnd, Win32::Gwlp::UserData));
					if (self)
					{
						Win32::SetWindowLongPtrW(hwnd, Win32::Gwlp::UserData, 0);
						self->m_hwnd.release();
					}

					Win32::PostQuitMessage(0);
					return 0;
				}

				default:
				{
					return Win32::DefWindowProcW(hwnd, message, wParam, lParam);
				}
			}
		}
	};
}