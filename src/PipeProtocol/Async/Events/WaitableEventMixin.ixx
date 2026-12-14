export module PipeProtocol:Async.Events.WaitableEventMixin;
import std;
import Win32;
import :Concepts;
import :Error;

export namespace Async
{
	struct WaitableEventMixin
	{
		void WaitOnEvent(this auto&& self)
		{
			auto status = Win32::WaitForSingleObject(self.GetHandle(), Win32::Infinite);
			if (status == Win32::WaitResult::Failed)
				throw Error::Win32Error{ Win32::GetLastError(), "WaitForSingleObject failed" };
			if (status == Win32::WaitResult::Abandoned)
				throw Error::RuntimeError{ "The wait was abandoned" };
		}

		auto WaitOnEvent(this auto&& self, Win32::DWORD millis, bool interruptible) -> bool
		{
			return self.WaitOnEvent(std::chrono::milliseconds(millis), interruptible);
		}

		[[nodiscard]]
		auto IsSignalled(this auto&& self) -> bool
		{
			return self.WaitOnEvent(std::chrono::milliseconds{ 0 }, false);
		}

		auto WaitOnEvent(this auto&& self, Concepts::Duration auto&& time, bool alertable) -> bool
		{
			using std::chrono::duration_cast;
			using std::chrono::milliseconds;

			auto millis = static_cast<unsigned long>(duration_cast<milliseconds>(time).count());
			switch (auto status = Win32::WaitForSingleObjectEx(self.GetHandle(), millis, alertable))
			{
				case Win32::WaitResult::Success:
					return true;
				case Win32::WaitResult::Timeout:
					return false;
				case Win32::WaitResult::Abandoned:
					throw Error::RuntimeError{ "The wait was abandoned" };
				case Win32::WaitResult::Failed:
					throw Error::Win32Error{ Win32::GetLastError(), "WaitForSingleObject() failed" };
			}
			return false;
		}

		auto TryWaitOnEvent(this auto&& self, Concepts::Duration auto&& time, bool alertable) noexcept -> bool
		try
		{
			//https://codeyarns.com/tech/2018-08-22-how-to-get-function-name-in-c.html
			self.WaitOnEvent(time, alertable);
			return true;
		}
		catch (const std::exception& ex)
		{
			return false;
		}
	};
}
