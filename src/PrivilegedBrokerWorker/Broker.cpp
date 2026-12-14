module;

#include <cstdio>
#include <cwchar>
#include <iterator>
#include <string>
#include <utility>

module PrivilegedBrokerWorker:Broker;

import :AppContainerProfile;
import :Error;
import :Pipe;
import :Protocol;
import :UniqueHandle;
import :Win32;
import :WorkerProcess;

namespace PrivilegedBrokerWorker
{
	namespace
	{
		constexpr Win32::DWORD WorkerTimeoutMilliseconds = 10'000;

		struct ProtectedFile
		{
			UniqueHandle Handle;
			std::wstring Path;
		};

		auto CreateProtectedFile() -> ProtectedFile
		{
			wchar_t tempFolder[Win32::MaxPath]{};
			const Win32::DWORD folderLength = Win32::GetTempPathW(
				static_cast<Win32::DWORD>(std::size(tempFolder)),
				tempFolder);

			if (folderLength == 0 or folderLength >= std::size(tempFolder))
			{
				ThrowWin32(L"GetTempPathW");
			}

			wchar_t filePath[Win32::MaxPath]{};
			if (Win32::GetTempFileNameW(tempFolder, L"PBW", 0, filePath) == 0)
			{
				ThrowWin32(L"GetTempFileNameW");
			}

			UniqueHandle file(Win32::CreateFileW(
				filePath,
				Win32::GenericRead | Win32::GenericWrite,
				Win32::FileShareRead | Win32::FileShareWrite | Win32::FileShareDelete,
				nullptr,
				Win32::CreateAlways,
				Win32::FileAttributeTemporary | Win32::FileFlagDeleteOnClose,
				nullptr));

			if (not file)
			{
				const Win32::DWORD error = Win32::GetLastError();
				Win32::DeleteFileW(filePath);
				ThrowWin32(L"CreateFileW", error);
			}

			const auto greeting = std::string(
				"Broker-owned value generated for worker PID isolation demo.");
			WriteAll(file.Get(), greeting.data(), greeting.size());

			Win32::LARGE_INTEGER beginning{};
			if (not Win32::SetFilePointerEx(file.Get(), beginning, nullptr, Win32::FileBegin))
			{
				ThrowWin32(L"SetFilePointerEx");
			}

			return ProtectedFile{
				.Handle = std::move(file),
				.Path = filePath
			};
		}

		auto ReadProtectedValue(const Win32::HANDLE file) -> Response
		{
			Win32::LARGE_INTEGER beginning{};
			if (not Win32::SetFilePointerEx(file, beginning, nullptr, Win32::FileBegin))
			{
				ThrowWin32(L"SetFilePointerEx");
			}

			Response response{};
			Win32::DWORD bytesRead = 0;
			if (not Win32::ReadFile(
				file,
				response.Data.data(),
				static_cast<Win32::DWORD>(response.Data.size()),
				&bytesRead,
				nullptr))
			{
				ThrowWin32(L"ReadFile for protected value");
			}

			response.Size = bytesRead;
			return response;
		}
	}

	auto RunBroker() -> int
	{
		AppContainerProfile profile(CreateProfileName());
		const auto profileFolder = profile.GetFolderPath();
		const auto workerPath = CopyWorkerToProfile(profileFolder);
		auto protectedFile = CreateProtectedFile();

		auto requests = CreateInheritablePipe();
		auto responses = CreateInheritablePipe();
		RemoveInheritance(requests.Read.Get());
		RemoveInheritance(responses.Write.Get());

		auto worker = LaunchWorker(
			workerPath,
			profileFolder,
			profile.GetSid(),
			requests.Write.Get(),
			responses.Read.Get(),
			protectedFile.Path);

		requests.Write.Reset();
		responses.Read.Reset();

		std::wprintf(
			L"Broker PID %lu launched AppContainer worker PID %lu.\n",
			Win32::GetCurrentProcessId(),
			worker.ProcessId);

		std::wprintf(
			L"Worker token: AppContainer=yes, integrity RID=0x%04lX, capabilities=none.\n",
			worker.Sandbox.IntegrityRid);

		const auto directAccess = ReadRequest(
			requests.Read.Get(),
			RequestKind::DirectAccessResult);

		if (directAccess.Value != Win32::ErrorAccessDenied)
		{
			throw Failure{
				L"Direct worker access was not denied as expected; error was "
					+ std::to_wstring(directAccess.Value)
					+ L"."
			};
		}

		std::wprintf(
			L"Direct worker access to the broker's temp file was denied "
			L"(ERROR_ACCESS_DENIED).\n");

		ReadRequest(requests.Read.Get(), RequestKind::ReadGreeting);
		const auto response = ReadProtectedValue(protectedFile.Handle.Get());
		WriteAll(responses.Write.Get(), &response, sizeof(response));

		std::printf(
			"Broker serviced the fixed ReadGreeting operation: %.*s\n",
			static_cast<int>(response.Size),
			response.Data.data());

		const auto completion = ReadRequest(
			requests.Read.Get(),
			RequestKind::Complete);

		if (completion.Value != Win32::ErrorSuccess)
		{
			throw Failure{
				L"The worker rejected the broker response with error "
					+ std::to_wstring(completion.Value)
					+ L"."
			};
		}

		const Win32::DWORD waitResult = Win32::WaitForSingleObject(
			worker.Process.Get(),
			WorkerTimeoutMilliseconds);

		if (waitResult == Win32::WaitTimeout)
		{
			throw Failure{ L"The worker did not exit before the timeout." };
		}

		if (waitResult != Win32::WaitObject0)
		{
			ThrowWin32(L"WaitForSingleObject");
		}

		Win32::DWORD exitCode = 0;
		if (not Win32::GetExitCodeProcess(worker.Process.Get(), &exitCode))
		{
			ThrowWin32(L"GetExitCodeProcess");
		}

		if (exitCode != 0)
		{
			throw Failure{
				L"The worker exited with code "
					+ std::to_wstring(exitCode)
					+ L"."
			};
		}

		worker.Process.Reset();
		worker.Job.Reset();
		protectedFile.Handle.Reset();
		profile.Cleanup();

		std::wprintf(L"Worker exited successfully; temporary profile removed.\n");
		return 0;
	}
}
