export module PipeProtocol:UI.TopLevelWindow;
import std;
import Win32;
import :UI.CustomWindow;
import :UI.Messaging;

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

		auto HandleMessage(TypedWindowMessage<Win32::Messages::Destroy> message) -> std::optional<Win32::LRESULT>
		{
			Win32::PostQuitMessage(0);
			return std::nullopt;
		}
	};
}