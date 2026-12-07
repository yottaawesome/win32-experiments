#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <Shlwapi.h>

#include <cstdio>
#include <cwchar>

#pragma comment(lib, "Shlwapi.lib")

namespace
{
	void PrintWin32Error(const wchar_t* operation, const DWORD error)
	{
		wchar_t message[512]{};
		const DWORD length = FormatMessageW(
			FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
			nullptr,
			error,
			0,
			message,
			static_cast<DWORD>(_countof(message)),
			nullptr);

		if (length != 0)
		{
			std::fwprintf(stderr, L"%ls failed with error %lu: %ls", operation, error, message);
		}
		else
		{
			std::fwprintf(stderr, L"%ls failed with error %lu.\n", operation, error);
		}
	}

	bool EnableStrictControlFlowGuard()
	{
		// CFG instrumentation is added by /guard:cf at build time. At runtime,
		// StrictMode additionally refuses to load DLLs that contain executable
		// code but were not built with CFG.
		PROCESS_MITIGATION_CONTROL_FLOW_GUARD_POLICY policy{};
		policy.StrictMode = 1;

		if (!SetProcessMitigationPolicy(ProcessControlFlowGuardPolicy, &policy, sizeof(policy)))
		{
			PrintWin32Error(L"Enabling strict Control Flow Guard", GetLastError());
			return false;
		}

		return true;
	}

	bool EnableBinarySignaturePolicy()
	{
		// MitigationOptIn permits only images signed by Microsoft, the Microsoft
		// Store, or WHQL. It does not trust an arbitrary Authenticode certificate,
		// including the application's own publisher certificate.
		PROCESS_MITIGATION_BINARY_SIGNATURE_POLICY policy{};
		policy.MitigationOptIn = 1;

		if (!SetProcessMitigationPolicy(ProcessSignaturePolicy, &policy, sizeof(policy)))
		{
			PrintWin32Error(L"Enabling the binary signature policy", GetLastError());
			return false;
		}

		return true;
	}

	bool ProhibitDynamicCode()
	{
		// Do not permit a thread opt-out or a remote downgrade. Those options are
		// compatibility aids and weaken this policy as a security boundary.
		PROCESS_MITIGATION_DYNAMIC_CODE_POLICY policy{};
		policy.ProhibitDynamicCode = 1;

		if (!SetProcessMitigationPolicy(ProcessDynamicCodePolicy, &policy, sizeof(policy)))
		{
			PrintWin32Error(L"Prohibiting dynamic code", GetLastError());
			return false;
		}

		return true;
	}

	bool EnableMitigations()
	{
		// Apply policies before parsing files, accepting IPC, or handling other
		// untrusted input. These policies are intentionally treated as fail-closed.
		return EnableStrictControlFlowGuard()
			&& EnableBinarySignaturePolicy()
			&& ProhibitDynamicCode();
	}

	bool PrintAndValidateMitigations()
	{
		PROCESS_MITIGATION_CONTROL_FLOW_GUARD_POLICY cfg{};
		PROCESS_MITIGATION_BINARY_SIGNATURE_POLICY signature{};
		PROCESS_MITIGATION_DYNAMIC_CODE_POLICY dynamicCode{};
		const HANDLE process = GetCurrentProcess();

		if (!GetProcessMitigationPolicy(process, ProcessControlFlowGuardPolicy, &cfg, sizeof(cfg)))
		{
			PrintWin32Error(L"Reading the Control Flow Guard policy", GetLastError());
			return false;
		}

		if (!GetProcessMitigationPolicy(process, ProcessSignaturePolicy, &signature, sizeof(signature)))
		{
			PrintWin32Error(L"Reading the binary signature policy", GetLastError());
			return false;
		}

		if (!GetProcessMitigationPolicy(process, ProcessDynamicCodePolicy, &dynamicCode, sizeof(dynamicCode)))
		{
			PrintWin32Error(L"Reading the dynamic code policy", GetLastError());
			return false;
		}

		std::wprintf(
			L"CFG: enabled=%lu, strict=%lu\n"
			L"Signatures: Microsoft/Store/WHQL only=%lu\n"
			L"Dynamic code: prohibited=%lu, thread opt-out=%lu, remote downgrade=%lu\n",
			cfg.EnableControlFlowGuard,
			cfg.StrictMode,
			signature.MitigationOptIn,
			dynamicCode.ProhibitDynamicCode,
			dynamicCode.AllowThreadOptOut,
			dynamicCode.AllowRemoteDowngrade);

		if (!cfg.EnableControlFlowGuard || !cfg.StrictMode)
		{
			std::fwprintf(
				stderr,
				L"CFG is not fully enabled. Build both the compiler and linker with /guard:cf.\n");
			return false;
		}

		return signature.MitigationOptIn
			&& dynamicCode.ProhibitDynamicCode
			&& !dynamicCode.AllowThreadOptOut
			&& !dynamicCode.AllowRemoteDowngrade;
	}

	bool VerifyDynamicCodeIsBlocked()
	{
		constexpr SIZE_T allocationSize = 4096;

		void* executableMemory = VirtualAlloc(
			nullptr,
			allocationSize,
			MEM_RESERVE | MEM_COMMIT,
			PAGE_EXECUTE_READWRITE);

		if (executableMemory != nullptr)
		{
			std::fwprintf(stderr, L"Unexpectedly allocated writable executable memory.\n");
			VirtualFree(executableMemory, 0, MEM_RELEASE);
			return false;
		}

		std::wprintf(
			L"VirtualAlloc(PAGE_EXECUTE_READWRITE) was blocked as expected (error %lu).\n",
			GetLastError());

		void* writableMemory = VirtualAlloc(
			nullptr,
			allocationSize,
			MEM_RESERVE | MEM_COMMIT,
			PAGE_READWRITE);

		if (writableMemory == nullptr)
		{
			PrintWin32Error(L"Allocating writable test memory", GetLastError());
			return false;
		}

		DWORD oldProtection = 0;
		const BOOL madeExecutable = VirtualProtect(
			writableMemory,
			allocationSize,
			PAGE_EXECUTE_READ,
			&oldProtection);
		const DWORD protectionError = madeExecutable ? ERROR_SUCCESS : GetLastError();
		VirtualFree(writableMemory, 0, MEM_RELEASE);

		if (madeExecutable)
		{
			std::fwprintf(stderr, L"Unexpectedly changed writable memory to executable memory.\n");
			return false;
		}

		std::wprintf(
			L"VirtualProtect(PAGE_EXECUTE_READ) was blocked as expected (error %lu).\n",
			protectionError);
		return true;
	}

	bool VerifyMicrosoftDllCanLoad()
	{
		HMODULE module = LoadLibraryExW(
			L"version.dll",
			nullptr,
			LOAD_LIBRARY_SEARCH_SYSTEM32);

		if (module == nullptr)
		{
			PrintWin32Error(L"Loading System32\\version.dll", GetLastError());
			return false;
		}

		std::wprintf(L"A Microsoft-signed System32 DLL loaded successfully.\n");
		FreeLibrary(module);
		return true;
	}

	void TryLoadDll(const wchar_t* path)
	{
		if (PathIsRelativeW(path))
		{
			std::fwprintf(stderr, L"--try-load requires an absolute DLL path.\n");
			return;
		}

		// Restrict dependency resolution to the target DLL's directory and
		// System32 instead of using the legacy, current-directory-based search.
		HMODULE module = LoadLibraryExW(
			path,
			nullptr,
			LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);

		if (module == nullptr)
		{
			const DWORD error = GetLastError();
			std::wprintf(L"The DLL was blocked or could not be loaded.\n");
			PrintWin32Error(L"LoadLibraryExW", error);
			return;
		}

		std::wprintf(L"The DLL satisfied the active policies and was loaded.\n");
		FreeLibrary(module);
	}

	using Transform = auto(*)(int)->int;

	__declspec(noinline) int DoubleValue(const int value)
	{
		return value * 2;
	}

	__declspec(noinline) int IncrementValue(const int value)
	{
		return value + 1;
	}

	void ExerciseCfgProtectedCall()
	{
		// This is an indirect call. A /guard:cf build inserts a check that the
		// selected function is a valid CFG call target before transferring control.
		const Transform transform =
			(GetTickCount64() & 1) == 0 ? &DoubleValue : &IncrementValue;
		std::wprintf(L"CFG-protected indirect call result: %d\n", transform(21));
	}

	void PrintUsage(const wchar_t* executable)
	{
		std::wprintf(
			L"Usage:\n"
			L"  %ls\n"
			L"  %ls --try-load C:\\absolute\\path\\Plugin.dll\n",
			executable,
			executable);
	}
}

int wmain(const int argumentCount, wchar_t* arguments[])
{
	if (argumentCount != 1
		&& !(argumentCount == 3 && std::wcscmp(arguments[1], L"--try-load") == 0))
	{
		PrintUsage(arguments[0]);
		return 2;
	}

	if (!EnableMitigations()
		|| !PrintAndValidateMitigations()
		|| !VerifyDynamicCodeIsBlocked()
		|| !VerifyMicrosoftDllCanLoad())
	{
		return 1;
	}

	ExerciseCfgProtectedCall();

	if (argumentCount == 3)
	{
		TryLoadDll(arguments[2]);
	}

	return 0;
}
