export module PipeProtocol:Async.ThreadSafeQueue;
import std;
import :Util;
import :Async.Events;
import :Async.CriticalSection;
import :Async.SlimReadWriteLock;

export namespace Async
{
	template<typename T>
	class ThreadSafeQueue final
	{
	public:
		ThreadSafeQueue() = default;
		ThreadSafeQueue(const ThreadSafeQueue&) = delete;
		auto operator=(const ThreadSafeQueue&) -> ThreadSafeQueue& = delete;
		ThreadSafeQueue(ThreadSafeQueue&& other)
		{ 
			Move(other); 
		};
		auto operator=(ThreadSafeQueue&& other) -> ThreadSafeQueue&
		{
			if (this != &other)
				Move(other);
			return *this;
		}

		void push_back(std::convertible_to<T> auto&& value)
		{
			auto lock = ExclusiveLockScope{ m_mutex };
			m_vector.push_back(std::forward<decltype(value)>(value));
			m_hasItems.Signal();
		}

		void emplace_back(std::convertible_to<T> auto&& value)
		{
			auto lock = ExclusiveLockScope{ m_mutex };
			m_vector.emplace_back(std::forward<decltype(value)>(value));
			m_hasItems.Signal();
		}

		[[nodiscard]]
		auto pop_back() -> std::optional<T>
		{
			auto lock = ExclusiveLockScope{ m_mutex };
			if (m_vector.empty())
				return std::nullopt;
			auto value = std::move(m_vector.back());
			m_vector.pop_back();
			if (m_vector.empty())
				m_hasItems.Reset();
			return value;
		}

		[[nodiscard]]
		auto pop_front() -> std::optional<T>
		{
			auto lock = ExclusiveLockScope{ m_mutex };
			if (m_vector.empty())
				return std::nullopt;
			auto value = std::move(m_vector.front());
			m_vector.erase(m_vector.begin());
			if (m_vector.empty())
				m_hasItems.Reset();
			return value;
		}

		/// Waits indefinitely for a FIFO item; event-wait failures propagate.
		[[nodiscard]]
		auto wait_pop() -> T
		{
			while (true)
			{
				m_hasItems.WaitOnEvent();
				if (auto value = pop_front())
					return std::move(*value);
			}
		}

		[[nodiscard]]
		auto size() const noexcept -> size_t
		{
			auto lock = SharedLockScope{ m_mutex };
			return m_vector.size();
		}

		void clear()
		{
			auto lock = ExclusiveLockScope{ m_mutex };
			m_vector.clear();
			m_hasItems.Reset();
		}

		[[nodiscard]]
		auto GetWaitableEvent() noexcept -> ManualResetEvent&
		{
			return m_hasItems;
		}

		[[nodiscard]]
		auto GetWaitableHandle() const noexcept -> Util::BorrowedHandle
		{
			return m_hasItems.GetHandle();
		}

	private:
		void Move(ThreadSafeQueue& other)
		{
			auto lock = ExclusiveLockScope{ m_mutex };
			auto otherLock = ExclusiveLockScope{ other.m_mutex };
			m_vector = std::move(other.m_vector);
			m_vector.empty() ? m_hasItems.Reset() : m_hasItems.Signal();
			other.m_hasItems.Reset();
		}

	private:
		mutable SlimReadWriteLock m_mutex;
		ManualResetEvent m_hasItems;
		std::deque<T> m_vector;
	};
}