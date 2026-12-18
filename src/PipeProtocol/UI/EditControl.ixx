export module PipeProtocol:UI.EditControl;
import std;
import Win32;
import :Error;
import :UI.ControlWindow;
import :UI.Common;

export namespace UI
{
	struct EditControlCreateParams
	{
		unsigned ControlId = NextControlId();
		Win32::DWORD ExStyle = Win32::WindowStylesExtended::ClientEdge;
		std::wstring Title;
		Win32::DWORD Style = 
			Win32::WindowStyles::Child 
			| Win32::WindowStyles::Visible 
			| Win32::EditControl::Styles::Left
			| Win32::EditControl::Styles::Multiline
			| Win32::EditControl::Styles::ReadOnly;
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

	class EditControl : public ControlWindow
	{
	public:
		EditControl(EditControlCreateParams params)
		{
			if (not params.Parent)
				throw Error::RuntimeError{ "EditControl must have a parent window" };
			Initialize(static_cast<ControlCreateParams>(params));
		}

		[[nodiscard]]
		constexpr auto GetClassName(this auto&&) noexcept -> std::wstring_view
		{
			return Win32::WindowClasses::Edit;
		}
	};
}
