export module PipeProtocol:UI.TopLevelWindow;
import std;
import Win32;
import :UI.CustomWindow;

export namespace UI
{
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
		{
			Initialize(static_cast<WindowCreateParams>(std::move(params)));
		}

		auto HandleMessage(
			this auto&& self,
			Win32::HWND hwnd,
			Win32::UINT message,
			Win32::WPARAM wParam,
			Win32::LPARAM lParam
		) -> std::optional<Win32::LRESULT>
		{
			switch (message)
			{
				case Win32::Messages::Destroy:
				{
					Win32::PostQuitMessage(0);
					return std::nullopt;
				}

				default:
				{
					return std::nullopt;
				}
			}
		}
	};
}