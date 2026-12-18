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
			| Win32::WindowStyles::VScroll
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

		[[nodiscard]]
		auto GetText(this auto&& self) -> std::wstring
		{
			if (not self.GetHwnd())
				throw Error::RuntimeError{ "EditControl window handle is invalid" };
			auto length = Win32::GetWindowTextLengthW(self.GetHwnd());
			auto text = std::wstring(length, L'\0');
			if (not Win32::GetWindowTextW(self.GetHwnd(), text.data(), static_cast<int>(text.size()) + 1))
				if (auto lastError = Win32::GetLastError(); lastError != 0)
					throw Error::Win32Error{ lastError, "Failed to get text from EditControl" };
			return text;
		}

		auto SetText(this auto&& self, std::wstring_view text) -> decltype(self)
		{
			if (not self.GetHwnd())
				throw Error::RuntimeError{ "EditControl window handle is invalid" };
			if (not Win32::SetWindowTextW(self.GetHwnd(), text.data()))
				throw Error::Win32Error{ Win32::GetLastError(), "Failed to set text on EditControl" };
			return self;
		}

		auto AppendText(this auto&& self, const std::wstring& text) -> decltype(self)
		{
			if (not self.GetHwnd())
				throw Error::RuntimeError{ "EditControl window handle is invalid" };
			auto length = Win32::GetWindowTextLengthW(self.GetHwnd());
			Win32::SendMessageW(self.GetHwnd(), Win32::EditControl::Messages::SetSelection, static_cast<Win32::WPARAM>(length), static_cast<Win32::LPARAM>(length));
			Win32::SendMessageW(self.GetHwnd(), Win32::EditControl::Messages::ReplaceSelection, 0, reinterpret_cast<Win32::LPARAM>(text.data()));
			return self;
		}

		auto AppendLine(this auto&& self, const std::wstring& line) -> decltype(self)
		{
			if (line.ends_with(L"\r\n"))
				return self.AppendText(line);
			else
				return self.AppendText(line + L"\r\n");
		}
	};
}
