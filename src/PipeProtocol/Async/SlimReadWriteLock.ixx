export module PipeProtocol:Async.SlimReadWriteLock;
import std;
import Win32;

export namespace Async
{
	struct [[nodiscard]] SlimReadWriteLock final
	{
		SlimReadWriteLock()
		{
			Win32::InitializeSRWLock(&m_srwLock);
		}

		//https://docs.microsoft.com/en-us/windows/win32/api/synchapi/nf-synchapi-initializesrwlock
		// "An SRW lock cannot be moved or copied."
		SlimReadWriteLock(const SlimReadWriteLock&) = delete;
		auto operator=(const SlimReadWriteLock&) -> SlimReadWriteLock & = delete;

		auto TryAcquireSharedLock() -> bool
		{
			return Win32::TryAcquireSRWLockShared(&m_srwLock);
		}

		auto TryAcquireExclusiveLock() -> bool
		{
			auto currentThreadId = Win32::GetCurrentThreadId();
			if (m_threadOwningExclusiveLock == currentThreadId)
				return true;
			if (Win32::TryAcquireSRWLockExclusive(&m_srwLock))
			{
				m_threadOwningExclusiveLock = currentThreadId;
				return true;
			}
			return false;
		}

		void AcquireSharedLock()
		{
			Win32::AcquireSRWLockShared(&m_srwLock);
		}

		void AcquireExclusiveLock()
		{
			auto currentThreadId = Win32::GetCurrentThreadId();
			if (m_threadOwningExclusiveLock != currentThreadId)
			{
				Win32::AcquireSRWLockExclusive(&m_srwLock);
				m_threadOwningExclusiveLock = currentThreadId;
			}
		}

		void ReleaseSharedLock()
		{
			Win32::ReleaseSRWLockShared(&m_srwLock);
		}

		void ReleaseExclusiveLock()
		{
			if (m_threadOwningExclusiveLock != Win32::GetCurrentThreadId())
				return;
			Win32::ReleaseSRWLockExclusive(&m_srwLock);
			m_threadOwningExclusiveLock = 0;
		}

		[[nodiscard]]
		auto GetLock() noexcept -> Win32::SRWLOCK&
		{
			return m_srwLock;
		}

	private:
		Win32::SRWLOCK m_srwLock;
		Win32::DWORD m_threadOwningExclusiveLock = 0;
	};

	template<bool IsShared>
	struct [[nodiscard]] SlimLockScope final
	{
		~SlimLockScope()
		{
			if constexpr (IsShared)
				Win32::ReleaseSRWLockShared(&m_srwLock);
			else
				Win32::ReleaseSRWLockExclusive(&m_srwLock);
		}

		SlimLockScope(Win32::SRWLOCK& srwLock) noexcept
			: m_srwLock{srwLock}
		{
			if constexpr (IsShared)
				Win32::AcquireSRWLockShared(&m_srwLock);
			else
				Win32::AcquireSRWLockExclusive(&m_srwLock);
		}

		SlimLockScope(SlimReadWriteLock& srwLock) noexcept
			: m_srwLock{srwLock.GetLock()}
		{
			if constexpr (IsShared)
				Win32::AcquireSRWLockShared(&m_srwLock);
			else
				Win32::AcquireSRWLockExclusive(&m_srwLock);
		}

		SlimLockScope(const SlimLockScope&) = delete;
		auto operator=(const SlimLockScope&) -> SlimLockScope & = delete;

	private:
		Win32::SRWLOCK& m_srwLock;
	};

	using SharedLockScope = SlimLockScope<true>;
	using ExclusiveLockScope = SlimLockScope<false>;
}