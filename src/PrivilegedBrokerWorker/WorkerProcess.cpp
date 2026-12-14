module;

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

module PrivilegedBrokerWorker:WorkerProcess;

import :Error;
import :Sandbox;
import :UniqueHandle;
import :Win32;

namespace PrivilegedBrokerWorker
{
	namespace
	{
		class ProcessThreadAttributeList
		{
		public:
			explicit ProcessThreadAttributeList(const Win32::DWORD attributeCount)
			{
				Win32::SIZE_T bytes = 0;
				Win32::InitializeProcThreadAttributeList(
					nullptr,
					attributeCount,
					0,
					&bytes);

				if (Win32::GetLastError() != Win32::ErrorInsufficientBuffer)
				{
					ThrowWin32(L"InitializeProcThreadAttributeList sizing");
				}

				Storage.resize(bytes);
				List = reinterpret_cast<Win32::LPPROC_THREAD_ATTRIBUTE_LIST>(Storage.data());

				if (not Win32::InitializeProcThreadAttributeList(
					List,
					attributeCount,
					0,
					&bytes))
				{
					ThrowWin32(L"InitializeProcThreadAttributeList");
				}
			}

			~ProcessThreadAttributeList()
			{
				if (List != nullptr)
				{
					Win32::DeleteProcThreadAttributeList(List);
				}
			}

			ProcessThreadAttributeList(const ProcessThreadAttributeList&) = delete;
			auto operator=(const ProcessThreadAttributeList&)
				-> ProcessThreadAttributeList& = delete;

			[[nodiscard]] auto Get() const noexcept
				-> Win32::LPPROC_THREAD_ATTRIBUTE_LIST
			{
				return List;
			}

			void Set(
				const Win32::DWORD_PTR attribute,
				void* value,
				const Win32::SIZE_T bytes)
			{
				if (not Win32::UpdateProcThreadAttribute(
					List,
					0,
					attribute,
					value,
					bytes,
					nullptr,
					nullptr))
				{
					ThrowWin32(L"UpdateProcThreadAttribute");
				}
			}

		private:
			std::vector<std::byte> Storage;
			Win32::LPPROC_THREAD_ATTRIBUTE_LIST List = nullptr;
		};

		auto GetExecutablePath() -> std::wstring
		{
			auto path = std::wstring(32'768, L'\0');
			const Win32::DWORD length = Win32::GetModuleFileNameW(
				nullptr,
				path.data(),
				static_cast<Win32::DWORD>(path.size()));

			if (length == 0)
			{
				ThrowWin32(L"GetModuleFileNameW");
			}

			if (length == path.size())
			{
				throw Failure{ L"The executable path is too long." };
			}

			path.resize(length);
			return path;
		}

		auto Quote(const std::wstring_view value) -> std::wstring
		{
			return L"\"" + std::wstring(value) + L"\"";
		}

		auto HandleValue(const Win32::HANDLE handle) -> std::wstring
		{
			return std::to_wstring(
				reinterpret_cast<std::uintptr_t>(handle));
		}
	}

	auto CopyWorkerToProfile(const std::wstring_view profileFolder)
		-> std::wstring
	{
		auto workerPath = std::wstring(profileFolder)
			+ L"\\PrivilegedBrokerWorker.Worker.exe";

		const auto executablePath = GetExecutablePath();
		if (not Win32::CopyFileW(
			executablePath.c_str(),
			workerPath.c_str(),
			false))
		{
			ThrowWin32(L"CopyFileW");
		}

		return workerPath;
	}

	struct WorkerProcess
	{
		UniqueHandle Process;
		UniqueHandle Job;
		Win32::DWORD ProcessId = 0;
		SandboxState Sandbox;
	};

	auto LaunchWorker(
		const std::wstring& workerPath,
		const std::wstring& profileFolder,
		const Win32::PSID appContainerSid,
		const Win32::HANDLE requestWrite,
		const Win32::HANDLE responseRead,
		const std::wstring& protectedFilePath) -> WorkerProcess
	{
		auto job = UniqueHandle(Win32::CreateJobObjectW(nullptr, nullptr));
		if (not job)
		{
			ThrowWin32(L"CreateJobObjectW");
		}

		Win32::JOBOBJECT_EXTENDED_LIMIT_INFORMATION jobLimits{};
		jobLimits.BasicLimitInformation.LimitFlags =
			Win32::JobObjectLimitActiveProcess
			| Win32::JobObjectLimitKillOnJobClose;
		jobLimits.BasicLimitInformation.ActiveProcessLimit = 1;

		if (not Win32::SetInformationJobObject(
			job.Get(),
			Win32::JobObjectExtendedLimitInformation,
			&jobLimits,
			sizeof(jobLimits)))
		{
			ThrowWin32(L"SetInformationJobObject");
		}

		std::array<Win32::HANDLE, 2> inheritedHandles{
			requestWrite,
			responseRead
		};

		Win32::SECURITY_CAPABILITIES securityCapabilities{
			.AppContainerSid = appContainerSid,
			.Capabilities = nullptr,
			.CapabilityCount = 0,
			.Reserved = 0
		};

		Win32::DWORD64 mitigationPolicy =
			Win32::ProcessCreationMitigationPolicyProhibitDynamicCodeAlwaysOn
			| Win32::ProcessCreationMitigationPolicyExtensionPointDisableAlwaysOn;
		Win32::DWORD childProcessPolicy = Win32::ProcessCreationChildProcessRestricted;

		ProcessThreadAttributeList attributes(4);
		attributes.Set(
			Win32::HandleListAttribute,
			inheritedHandles.data(),
			sizeof(inheritedHandles));
		attributes.Set(
			Win32::SecurityCapabilitiesAttribute,
			&securityCapabilities,
			sizeof(securityCapabilities));
		attributes.Set(
			Win32::MitigationPolicyAttribute,
			&mitigationPolicy,
			sizeof(mitigationPolicy));
		attributes.Set(
			Win32::ChildProcessPolicyAttribute,
			&childProcessPolicy,
			sizeof(childProcessPolicy));

		Win32::STARTUPINFOEXW startupInfo{};
		startupInfo.StartupInfo.cb = sizeof(startupInfo);
		startupInfo.lpAttributeList = attributes.Get();

		Win32::PROCESS_INFORMATION processInformation{};
		auto commandLine =
			Quote(workerPath)
			+ L" --worker --request-handle "
			+ HandleValue(requestWrite)
			+ L" --response-handle "
			+ HandleValue(responseRead)
			+ L" --protected-file "
			+ Quote(protectedFilePath);

		auto mutableCommandLine = std::vector<wchar_t>(
			commandLine.begin(),
			commandLine.end());
		mutableCommandLine.push_back(L'\0');

		const Win32::DWORD creationFlags =
			Win32::CreateSuspended
			| Win32::CreateUnicodeEnvironment
			| Win32::ExtendedStartupInfoPresent;

		if (not Win32::CreateProcessW(
			workerPath.c_str(),
			mutableCommandLine.data(),
			nullptr,
			nullptr,
			true,
			creationFlags,
			nullptr,
			profileFolder.c_str(),
			&startupInfo.StartupInfo,
			&processInformation))
		{
			ThrowWin32(L"CreateProcessW");
		}

		auto process = UniqueHandle(processInformation.hProcess);
		auto thread = UniqueHandle(processInformation.hThread);

		if (not Win32::AssignProcessToJobObject(job.Get(), process.Get()))
		{
			const Win32::DWORD error = Win32::GetLastError();
			Win32::TerminateProcess(process.Get(), 1);
			Win32::WaitForSingleObject(process.Get(), Win32::Infinite);
			ThrowWin32(L"AssignProcessToJobObject", error);
		}

		const auto sandboxState = QuerySandboxState(process.Get());

		if (Win32::ResumeThread(thread.Get()) == static_cast<Win32::DWORD>(-1))
		{
			const Win32::DWORD error = Win32::GetLastError();
			Win32::TerminateProcess(process.Get(), 1);
			Win32::WaitForSingleObject(process.Get(), Win32::Infinite);
			ThrowWin32(L"ResumeThread", error);
		}

		return WorkerProcess{
			.Process = std::move(process),
			.Job = std::move(job),
			.ProcessId = processInformation.dwProcessId,
			.Sandbox = sandboxState
		};
	}
}
