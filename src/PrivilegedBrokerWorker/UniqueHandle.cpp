module;

#include <utility>

module PrivilegedBrokerWorker:UniqueHandle;

import :Win32;

namespace PrivilegedBrokerWorker
{
	class UniqueHandle
	{
	public:
		UniqueHandle() = default;

		explicit UniqueHandle(const Win32::HANDLE handle) noexcept
			: Handle(handle)
		{
		}

		~UniqueHandle()
		{
			Reset();
		}

		UniqueHandle(const UniqueHandle&) = delete;
		auto operator=(const UniqueHandle&) -> UniqueHandle& = delete;

		UniqueHandle(UniqueHandle&& other) noexcept
			: Handle(std::exchange(other.Handle, nullptr))
		{
		}

		auto operator=(UniqueHandle&& other) noexcept -> UniqueHandle&
		{
			if (this != &other)
			{
				Reset();
				Handle = std::exchange(other.Handle, nullptr);
			}

			return *this;
		}

		[[nodiscard]] auto Get() const noexcept -> Win32::HANDLE
		{
			return Handle;
		}

		[[nodiscard]] explicit operator bool() const noexcept
		{
			return Handle != nullptr and Handle != Win32::InvalidHandleValue();
		}

		void Reset(const Win32::HANDLE handle = nullptr) noexcept
		{
			if (*this)
			{
				Win32::CloseHandle(Handle);
			}

			Handle = handle;
		}

	private:
		Win32::HANDLE Handle = nullptr;
	};
}
