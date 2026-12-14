module;

#include <cwchar>
#include <iterator>
#include <string>
#include <string_view>

module PrivilegedBrokerWorker:Error;

import :Win32;

namespace PrivilegedBrokerWorker
{
	struct Failure
	{
		std::wstring Message;
	};

	namespace
	{
		auto GetSystemMessage(const Win32::DWORD error) -> std::wstring
		{
			wchar_t* buffer = nullptr;
			const Win32::DWORD length = Win32::FormatMessageW(
				Win32::FormatMessageAllocateBuffer
					| Win32::FormatMessageFromSystem
					| Win32::FormatMessageIgnoreInserts,
				nullptr,
				error,
				0,
				reinterpret_cast<wchar_t*>(&buffer),
				0,
				nullptr);

			if (length == 0)
			{
				return L"Unknown error";
			}

			auto message = std::wstring(buffer, length);
			Win32::LocalFree(buffer);

			while (not message.empty()
				and (message.back() == L'\r' or message.back() == L'\n'))
			{
				message.pop_back();
			}

			return message;
		}
	}

	[[noreturn]] void ThrowWin32(
		const std::wstring_view operation,
		const Win32::DWORD error = Win32::GetLastError())
	{
		throw Failure{
			std::wstring(operation)
				+ L" failed with error "
				+ std::to_wstring(error)
				+ L": "
				+ GetSystemMessage(error)
		};
	}

	[[noreturn]] void ThrowHresult(
		const std::wstring_view operation,
		const Win32::HRESULT result)
	{
		if (Win32::HresultFacility(result) == Win32::FacilityWin32)
		{
			ThrowWin32(operation, Win32::HresultCode(result));
		}

		wchar_t resultText[16]{};
		std::swprintf(
			resultText,
			std::size(resultText),
			L"0x%08lX",
			static_cast<unsigned long>(result));

		throw Failure{
			std::wstring(operation)
				+ L" failed with HRESULT "
				+ resultText
		};
	}
}
