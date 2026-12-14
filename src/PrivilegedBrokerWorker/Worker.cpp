module PrivilegedBrokerWorker:Worker;

import :Pipe;
import :Protocol;
import :UniqueHandle;
import :Win32;

namespace PrivilegedBrokerWorker
{
	auto RunWorker(
		const Win32::HANDLE requestPipe,
		const Win32::HANDLE responsePipe,
		const wchar_t* protectedFilePath) -> int
	{
		UniqueHandle directAccess(Win32::CreateFileW(
			protectedFilePath,
			Win32::GenericRead,
			Win32::FileShareRead | Win32::FileShareWrite | Win32::FileShareDelete,
			nullptr,
			Win32::OpenExisting,
			Win32::FileAttributeNormal,
			nullptr));

		const Win32::DWORD directAccessError = directAccess
			? Win32::ErrorSuccess
			: Win32::GetLastError();

		WriteRequest(
			requestPipe,
			Request{
				.Version = ProtocolVersion,
				.Kind = RequestKind::DirectAccessResult,
				.Value = directAccessError
			});

		if (directAccess)
		{
			return 1;
		}

		WriteRequest(
			requestPipe,
			Request{
				.Version = ProtocolVersion,
				.Kind = RequestKind::ReadGreeting
			});

		Response response{};
		ReadAll(responsePipe, &response, sizeof(response));

		Win32::DWORD result = Win32::ErrorSuccess;
		if (response.Version != ProtocolVersion)
		{
			result = Win32::ErrorRevisionMismatch;
		}
		else if (response.Status != Win32::ErrorSuccess)
		{
			result = response.Status;
		}
		else if (response.Size == 0 or response.Size > response.Data.size())
		{
			result = Win32::ErrorInvalidData;
		}

		WriteRequest(
			requestPipe,
			Request{
				.Version = ProtocolVersion,
				.Kind = RequestKind::Complete,
				.Value = result
			});

		return result == Win32::ErrorSuccess ? 0 : 1;
	}
}
