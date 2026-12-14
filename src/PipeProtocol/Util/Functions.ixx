export module PipeProtocol:Util.Functions;
import std;
import Win32;
import :Error;

export namespace Util
{
	auto GetCurrentExecutablePath() -> std::wstring
	{
		auto path = std::wstring{ 512, '\0' };
		while (true)
		{
			auto size = Win32::GetModuleFileNameW(nullptr, path.data(), static_cast<Win32::DWORD>(path.size()));
			auto lastError = Win32::GetLastError();
			if (lastError == Win32::SystemCodes::NoError)
			{
				path.resize(size);
				return path;
			}
			else if (lastError == Win32::SystemCodes::InsufficientBuffer)
			{
				path.resize(path.size() * 2);
			}
			else
			{
				throw Error::Win32Error{ lastError, "Cannot get current executable path" };
			}
		}
	}
}
