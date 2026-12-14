export module PipeProtocol:Async.Events.SignallableEventView;
export import std;
export import Win32;
import :Async.Events.SignallableEventMixin;

export namespace Async
{
	template<bool VIsManualReset>
	class SignallableEventView : public SignallableEventMixin<VIsManualReset>
	{
	public:
		SignallableEventView(Win32::HANDLE event)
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