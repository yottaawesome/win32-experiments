export module PipeProtocol:UI.TextControl;
import std;
import Win32;
import :Error;
import :UI.ControlWindow;
import :UI.Common;

export namespace UI
{
	struct TextControlCreateParams
	{
		unsigned ControlId = NextControlId();
		Win32::DWORD ExStyle = 0;
		std::wstring Title;
		Win32::DWORD Style = 0;
		int X = 0;
		int Y = 0;
		int Width = 100;
		int Height = 100;
		Win32::HWND Parent = nullptr;

		operator ControlCreateParams() const
		{
			return ControlCreateParams{
				.ControlId = ControlId,
				.ExStyle = ExStyle,
				.Title = Title,
				.Style = Style,
				.X = X,
				.Y = Y,
				.Width = Width,
				.Height = Height,
				.Parent = Parent
			};
		}
	};

	class TextControl : public ControlWindow
	{
	public:
		TextControl(TextControlCreateParams params)
		{
			Initialize(static_cast<ControlCreateParams>(params));
		}

		[[nodiscard]]
		constexpr auto GetClassName(this auto&&) noexcept -> std::wstring_view
		{
			return Win32::WindowClasses::Static;
		}
	};
}