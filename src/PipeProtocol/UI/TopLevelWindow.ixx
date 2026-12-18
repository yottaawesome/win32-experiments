export module PipeProtocol:UI.TopLevelWindow;
import std;
import Win32;
import :UI.CustomWindow;
import :UI.Messaging;

export namespace UI
{
	template<typename T>
	using EventFn = std::move_only_function<T>;

	struct Callbacks
	{
		EventFn<auto(const Win32::RECT&, unsigned)->void> 
			OnDpiChanged;
		EventFn<auto(unsigned, unsigned)->void> 
			OnMaximized;
		EventFn<auto()->void> 
			OnMinimized;
		EventFn<auto(unsigned, unsigned)->void> 
			OnRestoreOrResizing;
	};

	struct TopLevelCreateParams
	{
		Win32::DWORD ExStyle = 0;
		std::wstring Title = L"Window";
		Win32::DWORD Style = Win32::WindowStyles::OverlappedWindow | Win32::WindowStyles::Visible;
		int X = 0;
		int Y = 0;
		int Width = 800;
		int Height = 600;
		Win32::HMENU Menu = nullptr;
		Callbacks WindowCallbacks;

		operator WindowCreateParams() const noexcept
		{
			return WindowCreateParams{
				.ExStyle = ExStyle,
				.Title = Title,
				.Style = Style,
				.X = X,
				.Y = Y,
				.Width = Width,
				.Height = Height,
				.Parent = nullptr,
				.Menu = Menu
			};
		}
	};

	class TopLevelWindow : public CustomWindow
	{
	public:
		TopLevelWindow(TopLevelCreateParams params)
			: m_callbacks{ std::move(params.WindowCallbacks) }
		{
			Initialize(static_cast<WindowCreateParams>(std::move(params)));
		}

		[[nodiscard]]
		consteval auto GetClassName(this auto&&) noexcept -> std::wstring_view
		{
			return L"TopLevelWindow";
		}

		[[nodiscard]]
		auto GetWndClassExW(this auto&& self) noexcept -> Win32::WNDCLASSEXW
		{
			return WNDCLASSEXW{
				.cbSize = sizeof(WNDCLASSEXW),
				.style = 0,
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

		// Enumerates all direct and indirect child windows of the top-level window and sets the font for each one.
		auto SetFontOnHierarchy(this auto&& self, Win32::HFONT font) -> decltype(self)
		{
			if (not self.GetHwnd())
				return self;
			if (not font)
				throw Error::RuntimeError{ "Invalid font handle passed to SetFontOnHierarchy()" };
			Win32::SendMessageW(self.GetHwnd(), Win32::WindowMessages::SetFont, reinterpret_cast<Win32::WPARAM>(font), true);
			Win32::EnumChildWindows(
				self.GetHwnd(),
				[](Win32::HWND child, Win32::LPARAM fontValue) -> Win32::BOOL
				{
					Win32::SendMessageW(child, Win32::WindowMessages::SetFont, static_cast<Win32::WPARAM>(fontValue), true);
					return true;
				},
				reinterpret_cast<Win32::LPARAM>(font)
			);
			return self;
		}

		auto HandleMessage(TypedWindowMessage<Win32::WindowMessages::Destroy> message) -> std::optional<Win32::LRESULT>
		{
			Win32::PostQuitMessage(0);
			return std::nullopt;
		}

		auto HandleMessage(this auto&& self, TypedWindowMessage<Win32::WindowMessages::DpiChanged> message) -> std::optional<Win32::LRESULT>
		{
			auto dpi = Win32::HiWord(message.WParam);
			const auto suggested = reinterpret_cast<const Win32::RECT*>(message.LParam);

			Win32::SetWindowPos(
				message.Hwnd,
				nullptr,
				suggested->left,
				suggested->top,
				suggested->right - suggested->left,
				suggested->bottom - suggested->top,
				Win32::SetWindowPosFlags::NoZOrder | Win32::SetWindowPosFlags::NoActivate);

			if (self.m_callbacks.OnDpiChanged)
				self.m_callbacks.OnDpiChanged(*suggested, dpi);
			return 0;
		}

		auto HandleMessage(this auto&& self, TypedWindowMessage<Win32::WindowMessages::Size> message) -> std::optional<Win32::LRESULT>
		{
			switch (message.WParam)
			{
				case Win32::WindowSizeState::Maximized:
					if (self.m_callbacks.OnMaximized)
						self.m_callbacks.OnMaximized(Win32::LoWord(message.LParam), Win32::HiWord(message.LParam));
					break;
				case Win32::WindowSizeState::Minimized:
					if (self.m_callbacks.OnMinimized)
						self.m_callbacks.OnMinimized();
					break;
				case Win32::WindowSizeState::Restored:
					if (self.m_callbacks.OnRestoreOrResizing)
						self.m_callbacks.OnRestoreOrResizing(Win32::LoWord(message.LParam), Win32::HiWord(message.LParam));
					break;
				default:
					break;
			}
			return std::nullopt;
		}

	protected:
		Callbacks m_callbacks;
	};
}