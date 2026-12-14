export module PipeProtocol:Async.Events.EventView;
import std;
import Win32;
import :Error;
import :Async.Events.WaitableEventMixin;
import :Async.Events.SignallableEventMixin;

export namespace Async
{
	template<bool VIsManualReset>
	class EventView
		: public WaitableEventMixin
		, public SignallableEventMixin<VIsManualReset>
	{
	public:
		EventView(Win32::HANDLE event)
			: m_event{ event }
		{
			if (not m_event)
				throw Error::RuntimeError{ "Event handle cannot be null" };
		}

		[[nodiscard]]
		constexpr auto GetHandle() const noexcept -> Win32::HANDLE
		{
			return m_event;
		}

	protected:
		Win32::HANDLE m_event = nullptr;
	};
}