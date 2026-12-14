export module PipeProtocol:Async.Events.Event;
import std;
import Win32;
import :Error;
import :Concepts;
import :Raii;
import :Async.Events.SignallableEventMixin;
import :Async.Events.WaitableEventMixin;
import :Async.Events.WaitableEventView;
import :Async.Events.EventView;
import :Async.Events.SignallableEventView;

export namespace Async
{
	struct EventCreateParams
	{
		bool IsSignaled = false;
		bool IsInheritable = false;
		std::optional<std::wstring> Name = std::nullopt;
	};

	struct EventOpenParams
	{
		bool IsInheritable = false;
		std::wstring Name;
		Win32::DWORD DesiredAccess = Win32::Synchronize;
	};

	/// Encapsulates a Win32 Event synchronization object.
	template<bool VIsManualReset = false>
	class Event final 
		: public WaitableEventMixin
		, public SignallableEventMixin<VIsManualReset>
	{
		// Constructors and assignment operators
	public:
		// No copy
		Event(const Event& other) = delete;
		auto operator=(const Event& other) -> Event& = delete;
		// Moveable
		Event(Event&& other) noexcept = default;
		auto operator=(Event&& other) noexcept -> Event& = default;

		//	Constructor for a named or anonymous Event object.
		Event(const EventCreateParams& params = {})
			: m_name{ params.Name }
		{
			InternalCreate(params.IsSignaled, params.IsInheritable);
		}

		// Constructor for opening an existing named Event object.
		Event(const EventOpenParams& params)
			: m_name{ params.Name }
		{
			if (not m_name or m_name->empty())
				throw Error::RuntimeError{ "Name of Event to open cannot be empty" };

			m_event = Win32::OpenEventW(params.DesiredAccess, params.IsInheritable, m_name->c_str());
			if (not m_event)
				throw Error::Win32Error{ Win32::GetLastError(), "Failed to create or open event" };
		}

		// Operators
	public:
		[[nodiscard]]
		constexpr operator Win32::HANDLE() const noexcept
		{
			return m_event.get();
		}

		constexpr operator bool() const noexcept
		{
			return m_event != nullptr;
		}

		// Public methods
	public:
		[[nodiscard]]
		auto ToWaitableEventView() const noexcept -> WaitableEventView
		{
			return { m_event.get() };
		}

		[[nodiscard]]
		auto ToSignallableEventView() const noexcept -> SignallableEventView<VIsManualReset>
		{
			return { m_event.get() };
		}

		[[nodiscard]]
		constexpr auto Detach() noexcept -> Win32::HANDLE
		{
			return m_event.release();
		}

		[[nodiscard]]
		constexpr auto GetHandle() const noexcept -> Win32::HANDLE
		{
			return m_event.get();
		}

		constexpr void Close()
		{
			m_event = nullptr;
		}

		[[nodiscard]]
		constexpr auto GetName() const noexcept -> std::optional<std::wstring>
		{
			return m_name;
		}

		[[nodiscard]]
		constexpr auto IsManualReset() const noexcept -> bool
		{
			return VIsManualReset;
		}

		[[nodiscard]]
		constexpr auto ToView() const noexcept -> EventView<VIsManualReset>
		{
			return { m_event.get() };
		}

	private:
		void InternalCreate(bool isSignaled, bool isInheritable)
		{
			m_event = Raii::HandleUniquePtr{
				Win32::CreateEventW(
					nullptr,			// security attributes
					VIsManualReset,	// manual reset event
					isSignaled,			// is initially signalled
					m_name and not m_name->empty() ? m_name->c_str() : nullptr // name
				)};
			if (not m_event)
				throw Error::Win32Error{ Win32::GetLastError(), "Failed to create or open event" };
			Raii::Win32Handle::SetInheritance(m_event.get(), isInheritable);
		}

		Raii::HandleUniquePtr m_event;
		std::optional<std::wstring> m_name;
	};

	template<typename T>
	struct IsAnyEventT : std::false_type {};
	template<bool VIsManualReset>
	struct IsAnyEventT<Event<VIsManualReset>> : std::true_type {};
	template<typename T>
	constexpr bool IsAnyEventV = IsAnyEventT<T>::value;
	template<typename T>
	concept AnyEvent = IsAnyEventV<T>;

	using ManualResetEvent = Event<true>;
	using AutoResetEvent = Event<false>;
}