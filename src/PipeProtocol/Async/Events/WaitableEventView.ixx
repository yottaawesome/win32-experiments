export module PipeProtocol:Async.Events.WaitableEventView;
import std;
import Win32;
import :Error;
import :Async.Events.WaitableEventMixin;

export namespace Async
{
	// Readonly wrapper
	class WaitableEventView : public WaitableEventMixin
	{
	public:
		WaitableEventView(Win32::HANDLE event)
			: m_event{ event }
		{
			if (not m_event)
				throw Error::RuntimeError{ "Invalid event handle" };
		}

		[[nodiscard]]
		auto GetHandle() const noexcept -> Win32::HANDLE
		{
			return m_event;
		}

	protected:
		Win32::HANDLE m_event = nullptr;
	};
}