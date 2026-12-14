export module PipeProtocol:Async.Events.SignallableEventMixin;
import std;
import Win32;
import :Concepts;
import :Error;

export namespace Async
{
	template<bool VIsManualReset = false>
	struct SignallableEventMixin
	{
		void Signal(this auto&& self)
		{
			if (not self.GetHandle())
				throw Error::RuntimeError{ "No Event to signal" };
			if (not Win32::SetEvent(self.GetHandle()))
				throw Error::Win32Error{ Win32::GetLastError(), "Failed to signal event" };
		}

		auto TrySignal(this auto&& self) noexcept -> std::expected<void, std::exception>
		try
		{
			self.Signal();
			return {};
		}
		catch (const std::exception& ex)
		{
			return std::unexpected(ex);
		}

		void Reset(this auto&& self) requires VIsManualReset
		{
			if (not self.GetHandle())
				return;
			if (not Win32::ResetEvent(self.GetHandle()))
				throw Error::Win32Error{ Win32::GetLastError(), "ResetEvent() failed" };
		}

		auto TryReset(this auto&& self) noexcept -> std::expected<void, std::string>
			requires VIsManualReset
		try
		{
			self.Reset();
			return {};
		}
		catch (const std::exception& ex)
		{
			return std::unexpected(ex.what());
		}
	};
}
