export module PipeProtocol:Async.Events.ExitEvent;
import std;
import Win32;
import :Concepts;
import :Error;
import :Async.Events.EventView;

export namespace Async
{
	class ExitEvent
	{
	public:
		~ExitEvent()
		{
			m_event.Signal();
		}

		ExitEvent(EventView<true> event)
			: m_event{event}
		{ 
		}

		auto Signal()
		{
			m_event.Signal();
		}

		auto WaitOnEvent() -> void
		{
			m_event.WaitOnEvent();
		}

		auto WaitOnEvent(Concepts::Duration auto&& duration) -> bool
		{
			return m_event->WaitOnEvent(std::forward<decltype(duration)>(duration));
		}

	protected:
		EventView<true> m_event;
	};
}