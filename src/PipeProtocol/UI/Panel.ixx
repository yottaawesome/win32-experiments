export module PipeProtocol:UI.Panel;
import std;
import Win32;
import :Raii;
import :Error;
import :UI.CustomWindow;
import :UI.Messaging;

export namespace UI
{
	struct PanelCallbacks
	{

	};

	struct PanelCreateParams
	{
		Win32::DWORD ExStyle = 0;
		Win32::DWORD Style = Win32::WindowStyles::Child | Win32::WindowStyles::Visible | Win32::WindowStyles::ClipChildren;
		int X = 0;
		int Y = 0;
		int Width = 800;
		int Height = 600;
		Win32::HWND Parent = nullptr;
		PanelCallbacks PanelCallbacks;

		operator WindowCreateParams() const noexcept
		{
			return WindowCreateParams{
				.ExStyle = ExStyle,
				.Style = Style,
				.X = X,
				.Y = Y,
				.Width = Width,
				.Height = Height,
				.Parent = Parent
			};
		}
	};

	class Panel : public CustomWindow
	{
	public:
		Panel(PanelCreateParams createParams)
			: m_callbacks(std::move(createParams.PanelCallbacks))
		{
			if (not createParams.Parent)
				throw Error::RuntimeError{ "Panel must have a parent window" };
			Initialize(static_cast<WindowCreateParams>(std::move(createParams)));
			ResizeToParent();
		}

		[[nodiscard]]
		auto GetWndClassExW(this auto&& self) noexcept -> Win32::WNDCLASSEXW
		{
			return Win32::WNDCLASSEXW{
				.cbSize = sizeof(Win32::WNDCLASSEXW),
				.hInstance = Win32::GetModuleHandleW(nullptr),
				.hbrBackground = static_cast<Win32::HBRUSH>(Win32::GetStockObject(Win32::Brushes::White)),
				.lpszClassName = self.GetClassName().data()
			};
		}

		[[nodiscard]]
		auto GetClassName(this auto&& self) noexcept -> std::wstring_view
		{
			return L"Panel";
		}

		auto ResizeToParent(this auto&& self) -> decltype(self)
		{
			auto hwnd = self.GetHwnd();
			if (not hwnd)
				return self;
			auto parent = Win32::GetParent(hwnd);
			if (not parent)
				return self;

			Win32::SetLastError(0);
			auto parentRect = Win32::RECT{};
			if (not Win32::GetClientRect(parent, &parentRect))
				throw Error::Win32Error{ Win32::GetLastError(), "GetClientRect failed" };
			Win32::SetWindowPos(
				hwnd,
				nullptr,
				parentRect.left,
				parentRect.top,
				parentRect.right - parentRect.left,
				parentRect.bottom - parentRect.top,
				Win32::SetWindowPosFlags::NoZOrder | Win32::SetWindowPosFlags::NoActivate
			);
			// Check for errors after SetWindowPos. SetWindowPos() can actually return FALSE 
			// even if it succeeds, as in the case of no change to the window's dimensions, 
			// so we check GetLastError() to determine if an error occurred.
			if (auto lastError = Win32::GetLastError(); lastError != 0)
				throw Error::Win32Error{ lastError, "SetWindowPos failed" };

			return self;
		}

		auto SetFontOnHierarchy(this auto&& self, Win32::HFONT font) -> decltype(self)
		{
			if (not self.GetHwnd())
				return self;
			if (not font)
				throw Error::RuntimeError{ "Invalid font handle passed to SetFontOnHierarchy()" };
			Win32::SendMessageW(
				self.GetHwnd(),
				Win32::WindowMessages::SetFont,
				reinterpret_cast<Win32::WPARAM>(font),
				true
			);
			Win32::EnumChildWindows(
				self.GetHwnd(),
				[](Win32::HWND child, Win32::LPARAM fontValue) -> Win32::BOOL
				{
					Win32::SendMessageW(
						child,
						Win32::WindowMessages::SetFont,
						static_cast<Win32::WPARAM>(fontValue),
						true
					);
					return true;
				},
				reinterpret_cast<Win32::LPARAM>(font)
			);
			return self;
		}

		auto HandleMessage(this auto&& self, TypedWindowMessage<Win32::WindowMessages::CtlColorStatic> msg) -> std::optional<Win32::LRESULT>
		{
			return reinterpret_cast<Win32::LRESULT>(Win32::GetStockObject(Win32::Brushes::White));
		}

		/*auto HandleMessage(this auto&& self, TypedWindowMessage<Win32::WindowMessages::SetFont> msg) -> std::optional<Win32::LRESULT>
		{
			if (not self.GetHwnd())
				return std::nullopt;
			auto font = reinterpret_cast<Win32::HFONT>(msg.WParam);
			Win32::EnumChildWindows(
				self.GetHwnd(),
				[](Win32::HWND child, Win32::LPARAM fontValue) -> Win32::BOOL
				{
					Win32::SendMessageW(child, Win32::Messages::SetFont, static_cast<Win32::WPARAM>(fontValue), true);
					return true;
				},
				reinterpret_cast<Win32::LPARAM>(font)
			);
			return std::nullopt;
		}*/

	protected:
		PanelCallbacks m_callbacks;
	};
}
