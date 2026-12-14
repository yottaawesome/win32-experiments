module;

#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cwchar>
#include <limits>
#include <string>

export module PrivilegedBrokerWorker;

import :Broker;
import :Error;
import :UniqueHandle;
import :Win32;
import :Worker;

namespace PrivilegedBrokerWorker
{
	namespace
	{
		auto ParseHandle(const wchar_t* text) -> Win32::HANDLE
		{
			errno = 0;
			wchar_t* end = nullptr;
			const unsigned long long value = std::wcstoull(text, &end, 10);

			if (errno != 0
				or end == text
				or *end != L'\0'
				or value > std::numeric_limits<std::uintptr_t>::max())
			{
				throw Failure{ L"An inherited handle value is invalid." };
			}

			return reinterpret_cast<Win32::HANDLE>(
				static_cast<std::uintptr_t>(value));
		}

		void PrintUsage(const wchar_t* executable)
		{
			std::wprintf(
				L"Usage:\n"
				L"  %ls\n\n"
				L"The --worker mode is internal and requires inherited broker handles.\n",
				executable);
		}
	}

	export auto RunApplication(const int argumentCount, wchar_t* arguments[]) -> int
	try
	{
		if (argumentCount == 1)
		{
			return RunBroker();
		}

		if (argumentCount == 8
			and std::wcscmp(arguments[1], L"--worker") == 0
			and std::wcscmp(arguments[2], L"--request-handle") == 0
			and std::wcscmp(arguments[4], L"--response-handle") == 0
			and std::wcscmp(arguments[6], L"--protected-file") == 0)
		{
			const UniqueHandle requestPipe(ParseHandle(arguments[3]));
			const UniqueHandle responsePipe(ParseHandle(arguments[5]));
			return RunWorker(
				requestPipe.Get(),
				responsePipe.Get(),
				arguments[7]);
		}

		PrintUsage(arguments[0]);
		return 2;
	}
	catch (const Failure& failure)
	{
		std::fwprintf(stderr, L"Error: %ls\n", failure.Message.c_str());
		return 1;
	}
	catch (...)
	{
		std::fwprintf(stderr, L"Error: unexpected exception.\n");
		return 1;
	}
}
