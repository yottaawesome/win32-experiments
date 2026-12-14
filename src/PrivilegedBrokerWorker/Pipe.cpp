module;

#include <cstddef>
#include <limits>

module PrivilegedBrokerWorker:Pipe;

import :Error;
import :UniqueHandle;
import :Win32;

namespace PrivilegedBrokerWorker
{
	struct Pipe
	{
		UniqueHandle Read;
		UniqueHandle Write;
	};

	auto CreateInheritablePipe() -> Pipe
	{
		Win32::SECURITY_ATTRIBUTES securityAttributes{
			.nLength = sizeof(Win32::SECURITY_ATTRIBUTES),
			.lpSecurityDescriptor = nullptr,
			.bInheritHandle = true
		};

		Win32::HANDLE read = nullptr;
		Win32::HANDLE write = nullptr;

		if (not Win32::CreatePipe(&read, &write, &securityAttributes, 0))
		{
			ThrowWin32(L"CreatePipe");
		}

		return Pipe{
			.Read = UniqueHandle(read),
			.Write = UniqueHandle(write)
		};
	}

	void RemoveInheritance(const Win32::HANDLE handle)
	{
		if (not Win32::SetHandleInformation(handle, Win32::HandleFlagInherit, 0))
		{
			ThrowWin32(L"SetHandleInformation");
		}
	}

	void WriteAll(
		const Win32::HANDLE handle,
		const void* data,
		const std::size_t bytes)
	{
		auto remaining = bytes;
		auto cursor = static_cast<const std::byte*>(data);

		while (remaining != 0)
		{
			const auto chunk = static_cast<Win32::DWORD>(
				(remaining > std::numeric_limits<Win32::DWORD>::max())
					? std::numeric_limits<Win32::DWORD>::max()
					: remaining);

			Win32::DWORD written = 0;
			if (not Win32::WriteFile(handle, cursor, chunk, &written, nullptr))
			{
				ThrowWin32(L"WriteFile");
			}

			if (written == 0)
			{
				throw Failure{ L"WriteFile completed without writing data." };
			}

			cursor += written;
			remaining -= written;
		}
	}

	void ReadAll(
		const Win32::HANDLE handle,
		void* data,
		const std::size_t bytes)
	{
		auto remaining = bytes;
		auto cursor = static_cast<std::byte*>(data);

		while (remaining != 0)
		{
			const auto chunk = static_cast<Win32::DWORD>(
				(remaining > std::numeric_limits<Win32::DWORD>::max())
					? std::numeric_limits<Win32::DWORD>::max()
					: remaining);

			Win32::DWORD read = 0;
			if (not Win32::ReadFile(handle, cursor, chunk, &read, nullptr))
			{
				ThrowWin32(L"ReadFile");
			}

			if (read == 0)
			{
				throw Failure{ L"The IPC pipe closed before the message was complete." };
			}

			cursor += read;
			remaining -= read;
		}
	}
}
