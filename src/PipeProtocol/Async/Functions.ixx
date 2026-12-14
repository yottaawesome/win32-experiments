export module PipeProtocol:Async.Functions;
import std;
import Win32;
import :Error;
import :Concepts;
import :Util.Duration;

//
// Wait types
export namespace Async
{
	struct WaitAnyType
	{
		constexpr operator bool() const noexcept { return false; }
	} constexpr WaitAny{};
	struct WaitAllType
	{
		constexpr operator bool() const noexcept { return true; }
	} constexpr WaitAll{};
	struct AlertableWaitType
	{
		constexpr operator bool() const noexcept { return true; }
	} constexpr Alertable{};
	struct NotAlertableWaitType
	{
		constexpr operator bool() const noexcept { return false; }
	} constexpr NotAlertable{};

	template<typename T>
	concept AnyAlertable = Concepts::OneOf<T, AlertableWaitType, NotAlertableWaitType>;

	struct WaitResult
	{
		Win32::DWORD Result = 0;
		constexpr auto IoCompletion() const noexcept -> bool
		{
			return Result == Win32::WaitResult::IoCompletion;
		}
		constexpr auto Timeout() const noexcept -> bool
		{
			return Result == Win32::WaitResult::Timeout;
		}
		constexpr auto Success() const noexcept -> bool
		{
			return Result >= Win32::WaitResult::Success and Result < Win32::WaitResult::Abandoned;
		}
		constexpr auto Abandoned() const noexcept -> bool
		{
			return Result >= Win32::WaitResult::Abandoned and Result < Win32::WaitResult::IoCompletion;
		}
		constexpr auto Failed() const noexcept -> bool
		{
			return Result == Win32::WaitResult::Failed;
		}
		constexpr auto operator==(Win32::DWORD other) const noexcept -> bool
		{
			return Result == other;
		}
		constexpr auto operator==(const WaitResult& other) const noexcept -> bool
		{
			return Result == other.Result;
		}
	};
}

//
// WaitFor() functions
export namespace Async
{
	// Wait for a set of handles, either all or any, interruptible or not, with a specified timeout duration.
	// At least one handle must be provided, and no more than the maximum allowed by the system. No handle
	// can be null or invalid. Handles must remain alive and valid for the duration of the wait. The function 
	// returns the result of the wait operation, provided it does not indicate a failure or an abandoned wait. 
	// If the wait fails or is abandoned, an exception is thrown.
	auto WaitFor(
		Concepts::OneOf<WaitAnyType, WaitAllType> auto waitType, 
		Concepts::OneOf<AlertableWaitType, NotAlertableWaitType> auto alertable,
		Win32::DWORD waitTimeMillis, 
		Concepts::AnyConvertible<Win32::HANDLE> auto&&... handles
	) -> WaitResult
	{
		static_assert(sizeof...(handles) > 0, "At least one handle must be provided.");
		static_assert(sizeof...(handles) <= Win32::MaximumWaitObjects, "Too many handles provided.");

		auto array = std::array{ static_cast<Win32::HANDLE>(handles)... };
		for (auto i = 0u; i < array.size(); ++i)
			if (array[i] == nullptr)
				throw Error::RuntimeError{ std::format("Handle cannot be null: {}", i) };

		auto result = 
			Win32::WaitForMultipleObjectsEx(
				sizeof...(handles), 
				array.data(), 
				waitType,
				waitTimeMillis, 
				alertable
			);
		if (result == Win32::WaitResult::Failed)
			throw Error::Win32Error{ Win32::GetLastError(), "WaitForMultipleObjects failed" };
		if (result >= Win32::WaitResult::Abandoned and result < Win32::WaitResult::IoCompletion)
			throw Error::RuntimeError{ "WaitForMultipleObjects returned an abandoned wait result" };

		return { result };
	}

	// Wait for a set of handles, either all or any, interruptible or not, with a specified timeout duration.
	// At least one handle must be provided, and no more than the maximum allowed by the system. No handle
	// can be null or invalid. Handles must remain alive and valid for the duration of the wait. The function 
	// returns the result of the wait operation, provided it does not indicate a failure or an abandoned wait. 
	// If the wait fails or is abandoned, an exception is thrown.
	// Duration timeouts must be finite and non-negative, and round up to whole milliseconds.
	// Values above INFINITE - 1 milliseconds are rejected; use the DWORD overload for explicit infinite waits.
	auto WaitFor(
		Concepts::OneOf<WaitAnyType, WaitAllType> auto waitType,
		Concepts::OneOf<AlertableWaitType, NotAlertableWaitType> auto alertable,
		Concepts::Duration auto&& time, 
		Concepts::AnyConvertible<Win32::HANDLE> auto&&... handles
	) -> WaitResult
	{
		auto timeout = Util::CheckedDurationCount<std::milli>(time, Win32::Infinite - 1, "Wait timeout");
		return WaitFor(
			waitType, 
			alertable, 
			static_cast<Win32::DWORD>(timeout.Count + (timeout.HasFraction ? 1 : 0)),
			std::forward<decltype(handles)>(handles)...
		);
	}
}

// TryWaitFor() functions
export namespace Async
{
	struct WaitExpectedResult
	{
		Win32::DWORD Result = Win32::WaitResult::InvalidHandle;
		// Only populated if Result is WaitResult::Abandoned or WaitResult::InvalidHandle
		std::optional<Win32::DWORD> Index = std::nullopt;
		// Only populated if Result is WaitResult::Failed
		std::optional<Win32::DWORD> LastError = std::nullopt;
		constexpr auto HasFailed() const noexcept -> bool
		{
			return Result == Win32::WaitResult::Failed;
		}
		constexpr auto HasAbandoned() const noexcept -> bool
		{
			return Result >= Win32::WaitResult::Abandoned and Result < Win32::WaitResult::IoCompletion;
		}
	};
	using WaitExpected = std::expected<Win32::DWORD, WaitExpectedResult>;

	auto TryWaitFor(
		Concepts::OneOf<WaitAnyType, WaitAllType> auto waitType,
		Concepts::OneOf<AlertableWaitType, NotAlertableWaitType> auto alertable,
		Win32::DWORD waitTimeMillis,
		Concepts::AnyConvertible<Win32::HANDLE> auto&&... handles
	) noexcept -> WaitExpected
	{
		static_assert(sizeof...(handles) > 0, "At least one handle must be provided.");
		static_assert(sizeof...(handles) <= Win32::MaximumWaitObjects, "Too many handles provided.");

		auto array = std::array{ static_cast<Win32::HANDLE>(handles)... };
		for (auto i = 0u; i < array.size(); ++i)
			if (array[i] == nullptr)
				return std::unexpected(WaitExpectedResult{ .Result = Win32::WaitResult::InvalidHandle, .Index = i });

		auto result = 
			Win32::WaitForMultipleObjectsEx(
				sizeof...(handles),
				array.data(),
				waitType,
				waitTimeMillis,
				alertable
			);
		if (result == Win32::WaitResult::Failed)
			return std::unexpected({ .Result = result, .LastError = Win32::GetLastError() });
		if (result >= Win32::WaitResult::Abandoned and result < Win32::WaitResult::IoCompletion)
			return std::unexpected({ .Result = result, .Index = static_cast<Win32::DWORD>(result) });

		return static_cast<Win32::DWORD>(result);
	}
}

//
// WaitForAll() functions
export namespace Async
{
	auto WaitForAll(
		Concepts::OneOf<AlertableWaitType, NotAlertableWaitType> auto isAlertable,
		Concepts::Duration auto&& time,
		Concepts::AnyConvertible<Win32::HANDLE> auto&&... handles
	) -> bool
	{
		return WaitFor(WaitAll, isAlertable, std::forward<decltype(time)>(time), std::forward<decltype(handles)>(handles)...) == Win32::WaitResult::Success;
	}

	auto WaitForAll(
		Concepts::Duration auto&& time,
		Concepts::AnyConvertible<Win32::HANDLE> auto&&... handles
	) -> bool
	{
		return WaitFor(WaitAll, NotAlertable, std::forward<decltype(time)>(time), std::forward<decltype(handles)>(handles)...) == Win32::WaitResult::Success;
	}

	// As this function waits for all handles to be signaled, it will only 
	// return when all handles are signaled or the wait fails, so there's
	// no need to return a value. If the wait fails, an exception will be thrown.
	auto WaitForAll(Concepts::AnyConvertible<Win32::HANDLE> auto&&... handles)
	{
		WaitFor(WaitAll, NotAlertable, Win32::Infinite, std::forward<decltype(handles)>(handles)...);
	}
}

//
// WaitForAny() functions
export namespace Async
{
	auto WaitForAny(
		Concepts::OneOf<AlertableWaitType, NonAlertableWaitType> auto isAlertable,
		Concepts::Duration auto&& time,
		Concepts::AnyConvertible<Win32::HANDLE> auto&&... handles
	) -> WaitResult
	{
		return WaitFor(WaitAny, isAlertable, std::forward<decltype(time)>(time), std::forward<decltype(handles)>(handles)...);
	}

	auto WaitForAny(
		Concepts::Duration auto&& time,
		Concepts::AnyConvertible<Win32::HANDLE> auto&&... handles
	) -> WaitResult
	{
		return WaitFor(WaitAny, NotAlertable, std::forward<decltype(time)>(time), std::forward<decltype(handles)>(handles)...);
	}

	auto WaitForAny(
		Concepts::AnyConvertible<Win32::HANDLE> auto&&... handles
	) -> WaitResult
	{
		return WaitFor(WaitAny, NotAlertable, Win32::Infinite, std::forward<decltype(handles)>(handles)...);
	}
}
