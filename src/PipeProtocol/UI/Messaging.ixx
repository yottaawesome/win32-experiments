export module PipeProtocol:UI.Messaging;
import std;
import Win32;

export namespace UI
{
	constexpr auto KnownMessages = std::array{
		Win32::WindowMessages::Create,
		Win32::WindowMessages::Destroy,
		Win32::WindowMessages::Paint,
		Win32::WindowMessages::Size,
		Win32::WindowMessages::Sizing,
		Win32::WindowMessages::ExitSizeMove,
		Win32::WindowMessages::ButtonClick,
		Win32::WindowMessages::KeyDown,
		Win32::WindowMessages::KeyUp,
		Win32::WindowMessages::LeftButtonUp,
		Win32::WindowMessages::Command,
		Win32::WindowMessages::Notify,
		Win32::WindowMessages::DrawItem,
		Win32::WindowMessages::MouseHover,
		Win32::WindowMessages::MouseLeave,
		Win32::WindowMessages::MouseMove,
		Win32::WindowMessages::EraseBackground,
		Win32::WindowMessages::NonClientDestroy,
		Win32::WindowMessages::CtlColorStatic,
		Win32::WindowMessages::ReflectedCommand,
		Win32::WindowMessages::ReflectedCtlColorStatic,
		Win32::WindowMessages::ReflectedNotify,
		Win32::WindowMessages::UnhandledException,
		Win32::WindowMessages::Timer,
		Win32::WindowMessages::SetFont,
		Win32::WindowMessages::DpiChanged,
	};

	struct WindowMessage
	{
		Win32::HWND Hwnd = nullptr;
		Win32::UINT Message = 0;
		Win32::WPARAM WParam = 0;
		Win32::LPARAM LParam = 0;
	};

	template<Win32::UINT VMessage>
	struct TypedWindowMessage : WindowMessage
	{
		Win32::HWND Hwnd = nullptr;
		Win32::LPARAM LParam = 0;
		Win32::WPARAM WParam = 0;
		static inline constexpr auto Message = VMessage;
	};

	using DestroyMessage = TypedWindowMessage<Win32::WindowMessages::Destroy>;
}