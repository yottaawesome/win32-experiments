module;

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <Sddl.h>
#include <UserEnv.h>

#pragma comment(lib, "Advapi32.lib")
#pragma comment(lib, "Ole32.lib")
#pragma comment(lib, "Userenv.lib")

module PrivilegedBrokerWorker:Win32;

namespace PrivilegedBrokerWorker::Win32
{
	using DWORD = ::DWORD;
	using DWORD64 = ::DWORD64;
	using DWORD_PTR = ::DWORD_PTR;
	using HANDLE = ::HANDLE;
	using HRESULT = ::HRESULT;
	using JOBOBJECT_EXTENDED_LIMIT_INFORMATION = ::JOBOBJECT_EXTENDED_LIMIT_INFORMATION;
	using LARGE_INTEGER = ::LARGE_INTEGER;
	using LPPROC_THREAD_ATTRIBUTE_LIST = ::LPPROC_THREAD_ATTRIBUTE_LIST;
	using PROCESS_INFORMATION = ::PROCESS_INFORMATION;
	using PSID = ::PSID;
	using SECURITY_ATTRIBUTES = ::SECURITY_ATTRIBUTES;
	using SECURITY_CAPABILITIES = ::SECURITY_CAPABILITIES;
	using SIZE_T = ::SIZE_T;
	using STARTUPINFOEXW = ::STARTUPINFOEXW;
	using TOKEN_GROUPS = ::TOKEN_GROUPS;
	using TOKEN_MANDATORY_LABEL = ::TOKEN_MANDATORY_LABEL;

	// MSVC does not preserve SDK using-declarations across internal partition imports.
	constexpr auto& AssignProcessToJobObject = ::AssignProcessToJobObject;
	constexpr auto& CloseHandle = ::CloseHandle;
	constexpr auto& CoTaskMemFree = ::CoTaskMemFree;
	constexpr auto& ConvertSidToStringSidW = ::ConvertSidToStringSidW;
	constexpr auto& CopyFileW = ::CopyFileW;
	constexpr auto& CreateAppContainerProfile = ::CreateAppContainerProfile;
	constexpr auto& CreateFileW = ::CreateFileW;
	constexpr auto& CreateJobObjectW = ::CreateJobObjectW;
	constexpr auto& CreatePipe = ::CreatePipe;
	constexpr auto& CreateProcessW = ::CreateProcessW;
	constexpr auto& DeleteAppContainerProfile = ::DeleteAppContainerProfile;
	constexpr auto& DeleteFileW = ::DeleteFileW;
	constexpr auto& DeleteProcThreadAttributeList = ::DeleteProcThreadAttributeList;
	constexpr auto& FormatMessageW = ::FormatMessageW;
	constexpr auto& FreeSid = ::FreeSid;
	constexpr auto& GetAppContainerFolderPath = ::GetAppContainerFolderPath;
	constexpr auto& GetCurrentProcessId = ::GetCurrentProcessId;
	constexpr auto& GetExitCodeProcess = ::GetExitCodeProcess;
	constexpr auto& GetLastError = ::GetLastError;
	constexpr auto& GetModuleFileNameW = ::GetModuleFileNameW;
	constexpr auto& GetSidSubAuthority = ::GetSidSubAuthority;
	constexpr auto& GetSidSubAuthorityCount = ::GetSidSubAuthorityCount;
	constexpr auto& GetTempFileNameW = ::GetTempFileNameW;
	constexpr auto& GetTempPathW = ::GetTempPathW;
	constexpr auto& GetTickCount64 = ::GetTickCount64;
	constexpr auto& GetTokenInformation = ::GetTokenInformation;
	constexpr auto& InitializeProcThreadAttributeList = ::InitializeProcThreadAttributeList;
	constexpr auto& LocalFree = ::LocalFree;
	constexpr auto& OpenProcessToken = ::OpenProcessToken;
	constexpr auto& ReadFile = ::ReadFile;
	constexpr auto& ResumeThread = ::ResumeThread;
	constexpr auto& SetFilePointerEx = ::SetFilePointerEx;
	constexpr auto& SetHandleInformation = ::SetHandleInformation;
	constexpr auto& SetInformationJobObject = ::SetInformationJobObject;
	constexpr auto& TerminateProcess = ::TerminateProcess;
	constexpr auto& UpdateProcThreadAttribute = ::UpdateProcThreadAttribute;
	constexpr auto& WaitForSingleObject = ::WaitForSingleObject;
	constexpr auto& WriteFile = ::WriteFile;

	constexpr auto JobObjectExtendedLimitInformation = ::JobObjectExtendedLimitInformation;
	constexpr auto TokenCapabilities = ::TokenCapabilities;
	constexpr auto TokenIntegrityLevel = ::TokenIntegrityLevel;
	constexpr auto TokenIsAppContainer = ::TokenIsAppContainer;

	constexpr auto ErrorSuccess = ERROR_SUCCESS;
	constexpr auto ErrorAccessDenied = ERROR_ACCESS_DENIED;
	constexpr auto ErrorInsufficientBuffer = ERROR_INSUFFICIENT_BUFFER;
	constexpr auto ErrorInvalidData = ERROR_INVALID_DATA;
	constexpr auto ErrorRevisionMismatch = ERROR_REVISION_MISMATCH;
	constexpr auto FacilityWin32 = FACILITY_WIN32;
	constexpr auto FormatMessageAllocateBuffer = FORMAT_MESSAGE_ALLOCATE_BUFFER;
	constexpr auto FormatMessageFromSystem = FORMAT_MESSAGE_FROM_SYSTEM;
	constexpr auto FormatMessageIgnoreInserts = FORMAT_MESSAGE_IGNORE_INSERTS;

	constexpr auto CreateAlways = CREATE_ALWAYS;
	constexpr auto FileAttributeNormal = FILE_ATTRIBUTE_NORMAL;
	constexpr auto FileAttributeTemporary = FILE_ATTRIBUTE_TEMPORARY;
	constexpr auto FileBegin = FILE_BEGIN;
	constexpr auto FileFlagDeleteOnClose = FILE_FLAG_DELETE_ON_CLOSE;
	constexpr auto FileShareDelete = FILE_SHARE_DELETE;
	constexpr auto FileShareRead = FILE_SHARE_READ;
	constexpr auto FileShareWrite = FILE_SHARE_WRITE;
	constexpr auto GenericRead = GENERIC_READ;
	constexpr auto GenericWrite = GENERIC_WRITE;
	constexpr auto HandleFlagInherit = HANDLE_FLAG_INHERIT;
	constexpr auto MaxPath = MAX_PATH;
	constexpr auto OpenExisting = OPEN_EXISTING;

	constexpr auto CreateSuspended = CREATE_SUSPENDED;
	constexpr auto CreateUnicodeEnvironment = CREATE_UNICODE_ENVIRONMENT;
	constexpr auto ExtendedStartupInfoPresent = EXTENDED_STARTUPINFO_PRESENT;
	constexpr auto Infinite = INFINITE;
	constexpr auto JobObjectLimitActiveProcess = JOB_OBJECT_LIMIT_ACTIVE_PROCESS;
	constexpr auto JobObjectLimitKillOnJobClose = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
	constexpr auto ChildProcessPolicyAttribute = PROC_THREAD_ATTRIBUTE_CHILD_PROCESS_POLICY;
	constexpr auto HandleListAttribute = PROC_THREAD_ATTRIBUTE_HANDLE_LIST;
	constexpr auto MitigationPolicyAttribute = PROC_THREAD_ATTRIBUTE_MITIGATION_POLICY;
	constexpr auto SecurityCapabilitiesAttribute = PROC_THREAD_ATTRIBUTE_SECURITY_CAPABILITIES;
	constexpr auto ProcessCreationChildProcessRestricted = PROCESS_CREATION_CHILD_PROCESS_RESTRICTED;
	constexpr auto ProcessCreationMitigationPolicyExtensionPointDisableAlwaysOn =
		PROCESS_CREATION_MITIGATION_POLICY_EXTENSION_POINT_DISABLE_ALWAYS_ON;
	constexpr auto ProcessCreationMitigationPolicyProhibitDynamicCodeAlwaysOn =
		PROCESS_CREATION_MITIGATION_POLICY_PROHIBIT_DYNAMIC_CODE_ALWAYS_ON;
	constexpr auto TokenQuery = TOKEN_QUERY;
	constexpr auto WaitObject0 = WAIT_OBJECT_0;
	constexpr auto WaitTimeout = WAIT_TIMEOUT;

	inline auto InvalidHandleValue() noexcept -> HANDLE
	{
		return INVALID_HANDLE_VALUE;
	}

	constexpr auto Failed(const HRESULT result) noexcept -> bool
	{
		return FAILED(result);
	}

	constexpr auto HresultFacility(const HRESULT result) noexcept
	{
		return HRESULT_FACILITY(result);
	}

	constexpr auto HresultCode(const HRESULT result) noexcept
	{
		return HRESULT_CODE(result);
	}
}
