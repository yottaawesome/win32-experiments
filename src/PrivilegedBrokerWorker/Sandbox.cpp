module;

#include <cstddef>
#include <vector>

module PrivilegedBrokerWorker:Sandbox;

import :Error;
import :UniqueHandle;
import :Win32;

namespace PrivilegedBrokerWorker
{
	struct SandboxState
	{
		Win32::DWORD IntegrityRid = 0;
		Win32::DWORD CapabilityCount = 0;
	};

	auto QuerySandboxState(const Win32::HANDLE process) -> SandboxState
	{
		Win32::HANDLE rawToken = nullptr;
		if (not Win32::OpenProcessToken(process, Win32::TokenQuery, &rawToken))
		{
			ThrowWin32(L"OpenProcessToken");
		}
		const UniqueHandle token(rawToken);

		Win32::DWORD isAppContainer = 0;
		Win32::DWORD bytes = 0;
		if (not Win32::GetTokenInformation(
			token.Get(),
			Win32::TokenIsAppContainer,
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
		Win32::GetTokenInformation(
			token.Get(),
			Win32::TokenIntegrityLevel,
			nullptr,
			0,
			&bytes);

		if (Win32::GetLastError() != Win32::ErrorInsufficientBuffer)
		{
			ThrowWin32(L"GetTokenInformation(TokenIntegrityLevel) sizing");
		}

		auto integrityStorage = std::vector<std::byte>(bytes);
		if (not Win32::GetTokenInformation(
			token.Get(),
			Win32::TokenIntegrityLevel,
			integrityStorage.data(),
			bytes,
			&bytes))
		{
			ThrowWin32(L"GetTokenInformation(TokenIntegrityLevel)");
		}

		const auto label = reinterpret_cast<Win32::TOKEN_MANDATORY_LABEL*>(
			integrityStorage.data());
		const auto subAuthorityCount = *Win32::GetSidSubAuthorityCount(
			label->Label.Sid);
		const Win32::DWORD integrityRid = *Win32::GetSidSubAuthority(
			label->Label.Sid,
			subAuthorityCount - 1);

		bytes = 0;
		Win32::GetTokenInformation(
			token.Get(),
			Win32::TokenCapabilities,
			nullptr,
			0,
			&bytes);

		if (Win32::GetLastError() != Win32::ErrorInsufficientBuffer)
		{
			ThrowWin32(L"GetTokenInformation(TokenCapabilities) sizing");
		}

		auto capabilityStorage = std::vector<std::byte>(bytes);
		if (not Win32::GetTokenInformation(
			token.Get(),
			Win32::TokenCapabilities,
			capabilityStorage.data(),
			bytes,
			&bytes))
		{
			ThrowWin32(L"GetTokenInformation(TokenCapabilities)");
		}

		const auto capabilities = reinterpret_cast<Win32::TOKEN_GROUPS*>(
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
}
