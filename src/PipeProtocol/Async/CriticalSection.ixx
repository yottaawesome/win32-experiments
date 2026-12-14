export module PipeProtocol:Async.CriticalSection;
import std;
import Win32;
import :Error;

export namespace Async
{
	class CriticalSection final
	{
	public:
		~CriticalSection()
		{
			Win32::DeleteCriticalSection(&m_criticalSection);
		}
		// Non-movable and non-copyable, because the underlying
		// primitive is not movable and not copyable.
		CriticalSection(const CriticalSection&) = delete;
		auto operator=(const CriticalSection&) -> CriticalSection & = delete;
		CriticalSection(const CriticalSection&&) = delete;
		auto operator=(const CriticalSection&&) -> CriticalSection & = delete;

		CriticalSection(Win32::DWORD spinCount = 0)
		{
			// https://learn.microsoft.com/en-us/windows/win32/api/synchapi/nf-synchapi-initializecriticalsectionex
			if (not Win32::InitializeCriticalSectionEx(&m_criticalSection, spinCount, 0))
				throw Error::Win32Error{ Win32::GetLastError(), "InitializeCriticalSectionEx() failed" };
		}

		operator Win32::CRITICAL_SECTION* () noexcept
		{
			return &m_criticalSection;
		}

		void lock() noexcept
		{
			Win32::EnterCriticalSection(&m_criticalSection);
		}

		void unlock() noexcept
		{
			Win32::LeaveCriticalSection(&m_criticalSection);
		}

	private:
		Win32::CRITICAL_SECTION m_criticalSection;
	};

	using CriticalSectionLock = std::scoped_lock<CriticalSection>;
}