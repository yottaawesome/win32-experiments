export module PipeProtocol:Async.Threads;
import std;
import Win32;
import :Async.Events;

export namespace Async
{
	class BasicThread
	{
	public:
		BasicThread() = default;
		BasicThread(const BasicThread&) = delete;
		auto operator=(const BasicThread&) -> BasicThread & = delete;

		void join()
		{
			if (m_thread.joinable())
				m_thread.join();
		}

		auto joinable() const noexcept -> bool
		{
			return m_thread.joinable();
		}

		void detach()
		{
			if (m_thread.joinable())
				m_thread.detach();
		}

		auto GetThreadId() const noexcept -> std::jthread::id
		{
			return m_thread.get_id();
		}

		auto GetThreadHandle() noexcept -> Win32::HANDLE
		{
			return m_thread.native_handle();
		}

		auto Start(this auto&& self) -> void
		{
			if (self.m_thread.joinable())
				throw Error::RuntimeError{ "Thread is already running" };
			self.m_thread = std::jthread{ [&self] { self.Run(); } };
		}

	protected:
		void Run(this auto&& self)
		{
		};

		std::jthread m_thread;
	};
}

export namespace Async
{
	template<typename T>
	concept ThreadRunnable = requires(T t) { t.Run(); };

	template<ThreadRunnable TThreadRunnable, typename TThreadType = std::jthread, bool ExposeThreadType = false>
	class ThreadRunner
	{
	public:
		constexpr ThreadRunner(TThreadRunnable runnable, bool start)
			: m_runnable{ std::move(runnable) }
		{
			if (start)
				Start();
		}
		ThreadRunner(const ThreadRunner&) = delete;
		auto operator=(const ThreadRunner&) -> ThreadRunner & = delete;

		constexpr void Start()
		{
			if (not m_thread.joinable())
				m_thread = TThreadType{ [this] { m_runnable.Run(); } };
		}

		constexpr void join() noexcept
		{
			if (m_thread.joinable())
				m_thread.join();
		}

		constexpr auto joinable() const noexcept -> bool
		{
			return m_thread.joinable();
		}

		constexpr void detach() noexcept
		{
			if (m_thread.joinable())
				m_thread.detach();
		}

		constexpr auto GetThreadId() const noexcept -> std::jthread::id
		{
			return m_thread.get_id();
		}

		constexpr auto GetThreadHandle() noexcept -> Win32::HANDLE
		{
			return m_thread.native_handle();
		}

		constexpr auto operator->(this auto&& self) noexcept -> decltype(auto)
		{
			// Unlike GetRunnable(), keep the member as an lvalue: std::addressof rejects
			// rvalues, and member access already propagates constness.
			return std::addressof(self.m_runnable);
		}

		constexpr auto GetRunnable(this auto&& self) noexcept -> decltype(auto)
		{
			return std::forward_like<decltype(self)>(self.m_runnable);
		}

		constexpr auto GetThread(this auto&& self) noexcept -> decltype(auto)
		requires ExposeThreadType
		{
			return std::forward_like<decltype(self)>(self.m_thread);
		}

	protected:
		TThreadRunnable m_runnable;
		TThreadType m_thread;
	};
}


namespace
{
	struct TestRunnable
	{
		bool Started = false;

		constexpr void Run()
		{
			Started = true;
		}
	};
	struct Threadtype
	{
		int Dummy = 0;
		constexpr Threadtype() noexcept {}

		constexpr Threadtype(auto&& fn) noexcept
		{
			fn();
		}

		constexpr auto joinable() const noexcept -> bool
		{
			return false;
		}

		constexpr void join() noexcept {}

		constexpr void detach() noexcept {}

		constexpr auto get_id() const noexcept -> std::jthread::id
		{
			return std::jthread::id{};
		}

		constexpr auto native_handle() noexcept -> Win32::HANDLE
		{
			return static_cast<Win32::HANDLE>(&Dummy);
		}
	};

	static_assert(
		[] -> bool
		{
			auto runner = Async::ThreadRunner<TestRunnable, Threadtype, true>{ TestRunnable{}, false };
			runner.Start();
			if (not runner->Started)
				throw "Thread did not start correctly";
			if (not runner.GetRunnable().Started)
				throw "Thread did not start correctly";
			if (runner.GetThreadHandle() != &runner.GetThread().Dummy)
				throw "GetThreadHandle() did not return the correct handle";

			return true;
		}()
	);
}
