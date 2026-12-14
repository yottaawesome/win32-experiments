module;

#include <cstdio>
#include <cwchar>
#include <memory>
#include <string>
#include <utility>

module PrivilegedBrokerWorker:AppContainerProfile;

import :Error;
import :Win32;

namespace PrivilegedBrokerWorker
{
	class AppContainerProfile
	{
	public:
		explicit AppContainerProfile(std::wstring name)
			: Name(std::move(name))
		{
			Win32::PSID sid = nullptr;
			const Win32::HRESULT result = Win32::CreateAppContainerProfile(
				Name.c_str(),
				L"Privileged broker worker demonstration",
				L"Temporary no-capability AppContainer used by the Win32 experiment",
				nullptr,
				0,
				&sid);

			if (Win32::Failed(result))
			{
				ThrowHresult(L"CreateAppContainerProfile", result);
			}

			Sid.reset(sid);
		}

		~AppContainerProfile()
		{
			Cleanup();
		}

		AppContainerProfile(const AppContainerProfile&) = delete;
		auto operator=(const AppContainerProfile&) -> AppContainerProfile& = delete;

		[[nodiscard]] auto GetSid() const noexcept -> Win32::PSID
		{
			return Sid.get();
		}

		[[nodiscard]] auto GetFolderPath() const -> std::wstring
		{
			wchar_t* sidText = nullptr;
			if (not Win32::ConvertSidToStringSidW(GetSid(), &sidText))
			{
				ThrowWin32(L"ConvertSidToStringSidW");
			}

			const std::unique_ptr<wchar_t, LocalMemoryDeleter> ownedSidText(sidText);

			wchar_t* folderPath = nullptr;
			const Win32::HRESULT result = Win32::GetAppContainerFolderPath(
				ownedSidText.get(),
				&folderPath);

			if (Win32::Failed(result))
			{
				ThrowHresult(L"GetAppContainerFolderPath", result);
			}

			const std::unique_ptr<wchar_t, CoTaskMemoryDeleter> ownedFolderPath(folderPath);
			return ownedFolderPath.get();
		}

		void Cleanup() noexcept
		{
			if (not Active)
			{
				return;
			}

			const Win32::HRESULT result = Win32::DeleteAppContainerProfile(Name.c_str());
			if (Win32::Failed(result))
			{
				std::fwprintf(
					stderr,
					L"Warning: DeleteAppContainerProfile failed with HRESULT 0x%08lX.\n",
					static_cast<unsigned long>(result));
			}

			Active = false;
		}

	private:
		struct SidDeleter
		{
			void operator()(void* sid) const noexcept
			{
				if (sid != nullptr)
				{
					Win32::FreeSid(sid);
				}
			}
		};

		struct LocalMemoryDeleter
		{
			void operator()(wchar_t* memory) const noexcept
			{
				if (memory != nullptr)
				{
					Win32::LocalFree(memory);
				}
			}
		};

		struct CoTaskMemoryDeleter
		{
			void operator()(wchar_t* memory) const noexcept
			{
				Win32::CoTaskMemFree(memory);
			}
		};

		std::wstring Name;
		std::unique_ptr<void, SidDeleter> Sid;
		bool Active = true;
	};

	auto CreateProfileName() -> std::wstring
	{
		return L"Win32Experiments.BrokerWorker."
			+ std::to_wstring(Win32::GetCurrentProcessId())
			+ L"."
			+ std::to_wstring(Win32::GetTickCount64());
	}
}
