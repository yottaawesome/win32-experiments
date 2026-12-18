export module PipeProtocol:UI.Messaging;
import std;
import Win32;

export namespace UI
{
	constexpr auto KnownMessages = std::array{
		Win32::Messages::Create,
		Win32::Messages::Destroy,
		Win32::Messages::Paint,
		Win32::Messages::Size,
		Win32::Messages::Sizing,
		Win32::Messages::ExitSizeMove,
		Win32::Messages::ButtonClick,
		Win32::Messages::KeyDown,
		Win32::Messages::KeyUp,
		Win32::Messages::LeftButtonUp,
		Win32::Messages::Command,
		Win32::Messages::Notify,
		Win32::Messages::DrawItem,
		Win32::Messages::MouseHover,
		Win32::Messages::MouseLeave,
		Win32::Messages::MouseMove,
		Win32::Messages::EraseBackground,
		Win32::Messages::NonClientDestroy,
		Win32::Messages::CtlColorStatic,
		Win32::Messages::ReflectedCommand,
		Win32::Messages::ReflectedCtlColorStatic,
		Win32::Messages::ReflectedNotify,
		Win32::Messages::UnhandledException,
		Win32::Messages::Timer,
		Win32::Messages::SetFont,
		Win32::Messages::DpiChanged,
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

	using DestroyMessage = TypedWindowMessage<Win32::Messages::Destroy>;
}