#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <Sddl.h>
#include <UserEnv.h>

#include <array>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cwchar>
#include <limits>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#pragma comment(lib, "Advapi32.lib")
#pragma comment(lib, "Ole32.lib")
#pragma comment(lib, "Userenv.lib")

namespace
{
	constexpr std::uint32_t ProtocolVersion = 1;
	constexpr DWORD WorkerTimeoutMilliseconds = 10'000;

	struct Failure
	{
		std::wstring Message;
	};

	auto GetSystemMessage(const DWORD error) -> std::wstring
	{
		wchar_t* buffer = nullptr;
		const DWORD length = FormatMessageW(
			FORMAT_MESSAGE_ALLOCATE_BUFFER
				| FORMAT_MESSAGE_FROM_SYSTEM
				| FORMAT_MESSAGE_IGNORE_INSERTS,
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
		LocalFree(buffer);

		while (not message.empty()
			and (message.back() == L'\r' or message.back() == L'\n'))
		{
			message.pop_back();
		}

		return message;
	}

	[[noreturn]] void ThrowWin32(
		const std::wstring_view operation,
		const DWORD error = GetLastError())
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
		const HRESULT result)
	{
		if (HRESULT_FACILITY(result) == FACILITY_WIN32)
		{
			ThrowWin32(operation, HRESULT_CODE(result));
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

	class UniqueHandle
	{
	public:
		UniqueHandle() = default;

		explicit UniqueHandle(const HANDLE handle) noexcept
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

		[[nodiscard]] auto Get() const noexcept -> HANDLE
		{
			return Handle;
		}

		[[nodiscard]] explicit operator bool() const noexcept
		{
			return Handle != nullptr and Handle != INVALID_HANDLE_VALUE;
		}

		void Reset(const HANDLE handle = nullptr) noexcept
		{
			if (*this)
			{
				CloseHandle(Handle);
			}

			Handle = handle;
		}

	private:
		HANDLE Handle = nullptr;
	};

	struct SidDeleter
	{
		void operator()(void* sid) const noexcept
		{
			if (sid != nullptr)
			{
				FreeSid(sid);
			}
		}
	};

	struct LocalMemoryDeleter
	{
		void operator()(wchar_t* memory) const noexcept
		{
			if (memory != nullptr)
			{
				LocalFree(memory);
			}
		}
	};

	struct CoTaskMemoryDeleter
	{
		void operator()(wchar_t* memory) const noexcept
		{
			CoTaskMemFree(memory);
		}
	};

	using UniqueSid = std::unique_ptr<void, SidDeleter>;
	using UniqueLocalString = std::unique_ptr<wchar_t, LocalMemoryDeleter>;
	using UniqueCoTaskString = std::unique_ptr<wchar_t, CoTaskMemoryDeleter>;

	class AppContainerProfile
	{
	public:
		explicit AppContainerProfile(std::wstring name)
			: Name(std::move(name))
		{
			PSID sid = nullptr;
			const HRESULT result = CreateAppContainerProfile(
				Name.c_str(),
				L"Privileged broker worker demonstration",
				L"Temporary no-capability AppContainer used by the Win32 experiment",
				nullptr,
				0,
				&sid);

			if (FAILED(result))
			{
				ThrowHresult(L"CreateAppContainerProfile", result);
			}

			Sid.Reset(sid);
		}

		~AppContainerProfile()
		{
			Cleanup();
		}

		AppContainerProfile(const AppContainerProfile&) = delete;
		auto operator=(const AppContainerProfile&) -> AppContainerProfile& = delete;

		[[nodiscard]] auto GetSid() const noexcept -> PSID
		{
			return Sid.get();
		}

		[[nodiscard]] auto GetFolderPath() const -> std::wstring
		{
			wchar_t* sidText = nullptr;
			if (not ConvertSidToStringSidW(GetSid(), &sidText))
			{
				ThrowWin32(L"ConvertSidToStringSidW");
			}

			const UniqueLocalString ownedSidText(sidText);

			wchar_t* folderPath = nullptr;
			const HRESULT result = GetAppContainerFolderPath(
				ownedSidText.get(),
				&folderPath);

			if (FAILED(result))
			{
				ThrowHresult(L"GetAppContainerFolderPath", result);
			}

			const UniqueCoTaskString ownedFolderPath(folderPath);
			return ownedFolderPath.get();
		}

		void Cleanup() noexcept
		{
			if (not Active)
			{
				return;
			}

			const HRESULT result = DeleteAppContainerProfile(Name.c_str());
			if (FAILED(result))
			{
				std::fwprintf(
					stderr,
					L"Warning: DeleteAppContainerProfile failed with HRESULT 0x%08lX.\n",
					static_cast<unsigned long>(result));
			}

			Active = false;
		}

	private:
		struct ResettableSid : UniqueSid
		{
			using UniqueSid::UniqueSid;

			void Reset(PSID sid) noexcept
			{
				reset(sid);
			}
		};

		std::wstring Name;
		ResettableSid Sid;
		bool Active = true;
	};

	class ProcessThreadAttributeList
	{
	public:
		explicit ProcessThreadAttributeList(const DWORD attributeCount)
		{
			SIZE_T bytes = 0;
			InitializeProcThreadAttributeList(
				nullptr,
				attributeCount,
				0,
				&bytes);

			if (GetLastError() != ERROR_INSUFFICIENT_BUFFER)
			{
				ThrowWin32(L"InitializeProcThreadAttributeList sizing");
			}

			Storage.resize(bytes);
			List = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(Storage.data());

			if (not InitializeProcThreadAttributeList(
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
				DeleteProcThreadAttributeList(List);
			}
		}

		ProcessThreadAttributeList(const ProcessThreadAttributeList&) = delete;
		auto operator=(const ProcessThreadAttributeList&)
			-> ProcessThreadAttributeList& = delete;

		[[nodiscard]] auto Get() const noexcept
			-> LPPROC_THREAD_ATTRIBUTE_LIST
		{
			return List;
		}

		void Set(
			const DWORD_PTR attribute,
			void* value,
			const SIZE_T bytes)
		{
			if (not UpdateProcThreadAttribute(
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
		LPPROC_THREAD_ATTRIBUTE_LIST List = nullptr;
	};

	struct Pipe
	{
		UniqueHandle Read;
		UniqueHandle Write;
	};

	auto CreateInheritablePipe() -> Pipe
	{
		SECURITY_ATTRIBUTES securityAttributes{
			.nLength = sizeof(SECURITY_ATTRIBUTES),
			.lpSecurityDescriptor = nullptr,
			.bInheritHandle = TRUE
		};

		HANDLE read = nullptr;
		HANDLE write = nullptr;

		if (not CreatePipe(&read, &write, &securityAttributes, 0))
		{
			ThrowWin32(L"CreatePipe");
		}

		return Pipe{
			.Read = UniqueHandle(read),
			.Write = UniqueHandle(write)
		};
	}

	void RemoveInheritance(const HANDLE handle)
	{
		if (not SetHandleInformation(handle, HANDLE_FLAG_INHERIT, 0))
		{
			ThrowWin32(L"SetHandleInformation");
		}
	}

	void WriteAll(
		const HANDLE handle,
		const void* data,
		const std::size_t bytes)
	{
		auto remaining = bytes;
		auto cursor = static_cast<const std::byte*>(data);

		while (remaining != 0)
		{
			const auto chunk = static_cast<DWORD>(
				(remaining > std::numeric_limits<DWORD>::max())
					? std::numeric_limits<DWORD>::max()
					: remaining);

			DWORD written = 0;
			if (not WriteFile(handle, cursor, chunk, &written, nullptr))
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
		const HANDLE handle,
		void* data,
		const std::size_t bytes)
	{
		auto remaining = bytes;
		auto cursor = static_cast<std::byte*>(data);

		while (remaining != 0)
		{
			const auto chunk = static_cast<DWORD>(
				(remaining > std::numeric_limits<DWORD>::max())
					? std::numeric_limits<DWORD>::max()
					: remaining);

			DWORD read = 0;
			if (not ReadFile(handle, cursor, chunk, &read, nullptr))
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

	enum class RequestKind : std::uint32_t
	{
		DirectAccessResult = 1,
		ReadGreeting = 2,
		Complete = 3
	};

	struct Request
	{
		std::uint32_t Version = ProtocolVersion;
		RequestKind Kind{};
		std::uint32_t Value = 0;
		std::uint32_t Detail = 0;
	};

	struct Response
	{
		std::uint32_t Version = ProtocolVersion;
		std::uint32_t Status = ERROR_SUCCESS;
		std::uint32_t Size = 0;
		std::uint32_t Reserved = 0;
		std::array<char, 256> Data{};
	};

	static_assert(std::is_trivially_copyable_v<Request>);
	static_assert(std::is_trivially_copyable_v<Response>);

	void WriteRequest(const HANDLE pipe, const Request& request)
	{
		WriteAll(pipe, &request, sizeof(request));
	}

	auto ReadRequest(const HANDLE pipe, const RequestKind expectedKind)
		-> Request
	{
		Request request{};
		ReadAll(pipe, &request, sizeof(request));

		if (request.Version != ProtocolVersion)
		{
			throw Failure{ L"The worker used an unsupported protocol version." };
		}

		if (request.Kind != expectedKind)
		{
			throw Failure{ L"The worker sent a request out of sequence." };
		}

		return request;
	}

	auto GetExecutablePath() -> std::wstring
	{
		auto path = std::wstring(32'768, L'\0');
		const DWORD length = GetModuleFileNameW(
			nullptr,
			path.data(),
			static_cast<DWORD>(path.size()));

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

	auto CreateProfileName() -> std::wstring
	{
		return L"Win32Experiments.BrokerWorker."
			+ std::to_wstring(GetCurrentProcessId())
			+ L"."
			+ std::to_wstring(GetTickCount64());
	}

	auto CopyWorkerToProfile(const std::wstring_view profileFolder)
		-> std::wstring
	{
		auto workerPath = std::wstring(profileFolder)
			+ L"\\PrivilegedBrokerWorker.Worker.exe";

		const auto executablePath = GetExecutablePath();
		if (not CopyFileW(
			executablePath.c_str(),
			workerPath.c_str(),
			FALSE))
		{
			ThrowWin32(L"CopyFileW");
		}

		return workerPath;
	}

	struct ProtectedFile
	{
		UniqueHandle Handle;
		std::wstring Path;
	};

	auto CreateProtectedFile() -> ProtectedFile
	{
		wchar_t tempFolder[MAX_PATH]{};
		const DWORD folderLength = GetTempPathW(
			static_cast<DWORD>(std::size(tempFolder)),
			tempFolder);

		if (folderLength == 0 or folderLength >= std::size(tempFolder))
		{
			ThrowWin32(L"GetTempPathW");
		}

		wchar_t filePath[MAX_PATH]{};
		if (GetTempFileNameW(tempFolder, L"PBW", 0, filePath) == 0)
		{
			ThrowWin32(L"GetTempFileNameW");
		}

		UniqueHandle file(CreateFileW(
			filePath,
			GENERIC_READ | GENERIC_WRITE,
			FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
			nullptr,
			CREATE_ALWAYS,
			FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE,
			nullptr));

		if (not file)
		{
			const DWORD error = GetLastError();
			DeleteFileW(filePath);
			ThrowWin32(L"CreateFileW", error);
		}

		const auto greeting = std::string(
			"Broker-owned value generated for worker PID isolation demo.");
		WriteAll(file.Get(), greeting.data(), greeting.size());

		LARGE_INTEGER beginning{};
		if (not SetFilePointerEx(file.Get(), beginning, nullptr, FILE_BEGIN))
		{
			ThrowWin32(L"SetFilePointerEx");
		}

		return ProtectedFile{
			.Handle = std::move(file),
			.Path = filePath
		};
	}

	auto Quote(const std::wstring_view value) -> std::wstring
	{
		return L"\"" + std::wstring(value) + L"\"";
	}

	auto HandleValue(const HANDLE handle) -> std::wstring
	{
		return std::to_wstring(
			reinterpret_cast<std::uintptr_t>(handle));
	}

	struct SandboxState
	{
		DWORD IntegrityRid = 0;
		DWORD CapabilityCount = 0;
	};

	auto QuerySandboxState(const HANDLE process) -> SandboxState
	{
		HANDLE rawToken = nullptr;
		if (not OpenProcessToken(process, TOKEN_QUERY, &rawToken))
		{
			ThrowWin32(L"OpenProcessToken");
		}
		const UniqueHandle token(rawToken);

		DWORD isAppContainer = 0;
		DWORD bytes = 0;
		if (not GetTokenInformation(
			token.Get(),
			TokenIsAppContainer,
			&isAppContainer,
			sizeof(isAppContainer),
			&bytes))
		{
			ThrowWin32(L"GetTokenInformation(TokenIsAppContainer)");
		}

		if (isAppContainer == 0)
		{
			throw Failure{
				L"Windows created the worker without an AppContainer token."
			};
		}

		bytes = 0;
		GetTokenInformation(
			token.Get(),
			TokenIntegrityLevel,
			nullptr,
			0,
			&bytes);

		if (GetLastError() != ERROR_INSUFFICIENT_BUFFER)
		{
			ThrowWin32(L"GetTokenInformation(TokenIntegrityLevel) sizing");
		}

		auto integrityStorage = std::vector<std::byte>(bytes);
		if (not GetTokenInformation(
			token.Get(),
			TokenIntegrityLevel,
			integrityStorage.data(),
			bytes,
			&bytes))
		{
			ThrowWin32(L"GetTokenInformation(TokenIntegrityLevel)");
		}

		const auto label = reinterpret_cast<TOKEN_MANDATORY_LABEL*>(
			integrityStorage.data());
		const auto subAuthorityCount = *GetSidSubAuthorityCount(
			label->Label.Sid);
		const DWORD integrityRid = *GetSidSubAuthority(
			label->Label.Sid,
			subAuthorityCount - 1);

		bytes = 0;
		GetTokenInformation(
			token.Get(),
			TokenCapabilities,
			nullptr,
			0,
			&bytes);

		if (GetLastError() != ERROR_INSUFFICIENT_BUFFER)
		{
			ThrowWin32(L"GetTokenInformation(TokenCapabilities) sizing");
		}

		auto capabilityStorage = std::vector<std::byte>(bytes);
		if (not GetTokenInformation(
			token.Get(),
			TokenCapabilities,
			capabilityStorage.data(),
			bytes,
			&bytes))
		{
			ThrowWin32(L"GetTokenInformation(TokenCapabilities)");
		}

		const auto capabilities = reinterpret_cast<TOKEN_GROUPS*>(
			capabilityStorage.data());

		if (capabilities->GroupCount != 0)
		{
			throw Failure{
				L"Windows created the worker with unexpected capabilities."
			};
		}

		return SandboxState{
			.IntegrityRid = integrityRid,
			.CapabilityCount = capabilities->GroupCount
		};
	}

	struct WorkerProcess
	{
		UniqueHandle Process;
		UniqueHandle Job;
		DWORD ProcessId = 0;
		SandboxState Sandbox;
	};

	auto LaunchWorker(
		const std::wstring& workerPath,
		const std::wstring& profileFolder,
		const PSID appContainerSid,
		const HANDLE requestWrite,
		const HANDLE responseRead,
		const std::wstring& protectedFilePath) -> WorkerProcess
	{
		auto job = UniqueHandle(CreateJobObjectW(nullptr, nullptr));
		if (not job)
		{
			ThrowWin32(L"CreateJobObjectW");
		}

		JOBOBJECT_EXTENDED_LIMIT_INFORMATION jobLimits{};
		jobLimits.BasicLimitInformation.LimitFlags =
			JOB_OBJECT_LIMIT_ACTIVE_PROCESS
			| JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
		jobLimits.BasicLimitInformation.ActiveProcessLimit = 1;

		if (not SetInformationJobObject(
			job.Get(),
			JobObjectExtendedLimitInformation,
			&jobLimits,
			sizeof(jobLimits)))
		{
			ThrowWin32(L"SetInformationJobObject");
		}

		std::array<HANDLE, 2> inheritedHandles{
			requestWrite,
			responseRead
		};

		SECURITY_CAPABILITIES securityCapabilities{
			.AppContainerSid = appContainerSid,
			.Capabilities = nullptr,
			.CapabilityCount = 0,
			.Reserved = 0
		};

		DWORD64 mitigationPolicy =
			PROCESS_CREATION_MITIGATION_POLICY_PROHIBIT_DYNAMIC_CODE_ALWAYS_ON
			| PROCESS_CREATION_MITIGATION_POLICY_EXTENSION_POINT_DISABLE_ALWAYS_ON;
		DWORD childProcessPolicy = PROCESS_CREATION_CHILD_PROCESS_RESTRICTED;

		ProcessThreadAttributeList attributes(4);
		attributes.Set(
			PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
			inheritedHandles.data(),
			sizeof(inheritedHandles));
		attributes.Set(
			PROC_THREAD_ATTRIBUTE_SECURITY_CAPABILITIES,
			&securityCapabilities,
			sizeof(securityCapabilities));
		attributes.Set(
			PROC_THREAD_ATTRIBUTE_MITIGATION_POLICY,
			&mitigationPolicy,
			sizeof(mitigationPolicy));
		attributes.Set(
			PROC_THREAD_ATTRIBUTE_CHILD_PROCESS_POLICY,
			&childProcessPolicy,
			sizeof(childProcessPolicy));

		STARTUPINFOEXW startupInfo{};
		startupInfo.StartupInfo.cb = sizeof(startupInfo);
		startupInfo.lpAttributeList = attributes.Get();

		PROCESS_INFORMATION processInformation{};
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

		const DWORD creationFlags =
			CREATE_SUSPENDED
			| CREATE_UNICODE_ENVIRONMENT
			| EXTENDED_STARTUPINFO_PRESENT;

		if (not CreateProcessW(
			workerPath.c_str(),
			mutableCommandLine.data(),
			nullptr,
			nullptr,
			TRUE,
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

		if (not AssignProcessToJobObject(job.Get(), process.Get()))
		{
			const DWORD error = GetLastError();
			TerminateProcess(process.Get(), 1);
			WaitForSingleObject(process.Get(), INFINITE);
			ThrowWin32(L"AssignProcessToJobObject", error);
		}

		const auto sandboxState = QuerySandboxState(process.Get());

		if (ResumeThread(thread.Get()) == static_cast<DWORD>(-1))
		{
			const DWORD error = GetLastError();
			TerminateProcess(process.Get(), 1);
			WaitForSingleObject(process.Get(), INFINITE);
			ThrowWin32(L"ResumeThread", error);
		}

		return WorkerProcess{
			.Process = std::move(process),
			.Job = std::move(job),
			.ProcessId = processInformation.dwProcessId,
			.Sandbox = sandboxState
		};
	}

	auto ReadProtectedValue(const HANDLE file) -> Response
	{
		LARGE_INTEGER beginning{};
		if (not SetFilePointerEx(file, beginning, nullptr, FILE_BEGIN))
		{
			ThrowWin32(L"SetFilePointerEx");
		}

		Response response{};
		DWORD bytesRead = 0;
		if (not ReadFile(
			file,
			response.Data.data(),
			static_cast<DWORD>(response.Data.size()),
			&bytesRead,
			nullptr))
		{
			ThrowWin32(L"ReadFile for protected value");
		}

		response.Size = bytesRead;
		return response;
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
			GetCurrentProcessId(),
			worker.ProcessId);

		std::wprintf(
			L"Worker token: AppContainer=yes, integrity RID=0x%04lX, capabilities=none.\n",
			worker.Sandbox.IntegrityRid);

		const auto directAccess = ReadRequest(
			requests.Read.Get(),
			RequestKind::DirectAccessResult);

		if (directAccess.Value != ERROR_ACCESS_DENIED)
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

		if (completion.Value != ERROR_SUCCESS)
		{
			throw Failure{
				L"The worker rejected the broker response with error "
					+ std::to_wstring(completion.Value)
					+ L"."
			};
		}

		const DWORD waitResult = WaitForSingleObject(
			worker.Process.Get(),
			WorkerTimeoutMilliseconds);

		if (waitResult == WAIT_TIMEOUT)
		{
			throw Failure{ L"The worker did not exit before the timeout." };
		}

		if (waitResult != WAIT_OBJECT_0)
		{
			ThrowWin32(L"WaitForSingleObject");
		}

		DWORD exitCode = 0;
		if (not GetExitCodeProcess(worker.Process.Get(), &exitCode))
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

	auto ParseHandle(const wchar_t* text) -> HANDLE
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

		return reinterpret_cast<HANDLE>(
			static_cast<std::uintptr_t>(value));
	}

	auto RunWorker(
		const HANDLE requestPipe,
		const HANDLE responsePipe,
		const wchar_t* protectedFilePath) -> int
	{
		UniqueHandle directAccess(CreateFileW(
			protectedFilePath,
			GENERIC_READ,
			FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
			nullptr,
			OPEN_EXISTING,
			FILE_ATTRIBUTE_NORMAL,
			nullptr));

		const DWORD directAccessError = directAccess
			? ERROR_SUCCESS
			: GetLastError();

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

		DWORD result = ERROR_SUCCESS;
		if (response.Version != ProtocolVersion)
		{
			result = ERROR_REVISION_MISMATCH;
		}
		else if (response.Status != ERROR_SUCCESS)
		{
			result = response.Status;
		}
		else if (response.Size == 0 or response.Size > response.Data.size())
		{
			result = ERROR_INVALID_DATA;
		}

		WriteRequest(
			requestPipe,
			Request{
				.Version = ProtocolVersion,
				.Kind = RequestKind::Complete,
				.Value = result
			});

		return result == ERROR_SUCCESS ? 0 : 1;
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

auto wmain(const int argumentCount, wchar_t* arguments[]) -> int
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
