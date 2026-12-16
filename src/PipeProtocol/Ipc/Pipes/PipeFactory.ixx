export module PipeProtocol:Ipc.Pipes.PipeFactory;
import std;
import Win32;
import :Raii;
import :Error;

export namespace Ipc
{
	struct ValidateResult
	{
		bool IsValid = false;
		std::optional<std::string> Reason;
		constexpr operator bool() const noexcept { return IsValid; }
	};

	struct PipeServerDescription
	{
		std::wstring Name;
		Win32::DWORD OpenMode = 0; // e.g. Win32::PipeAccess::Duplex | Win32::FileFlags::Overlapped | Win32::FileFlags::FirstPipeInstance
		Win32::DWORD PipeMode = 0; // e.g. Win32::PipeType::Message | Win32::Pipe::RejectRemoteClients
		Win32::DWORD MaxInstances = 0;
		Win32::DWORD OutBufferSize = 0;
		Win32::DWORD InBufferSize = 0;
		Win32::DWORD DefaultTimeout = 0;
		std::optional<Win32::SECURITY_ATTRIBUTES> SecurityAttributes;

		void Validate() const
		{
			if (auto isValid = IsValid(); not isValid)
				throw Error::RuntimeError{ isValid.Reason.value_or("PipeServerDescription is invalid") };
		}

		auto IsValid() const noexcept -> ValidateResult
		{
			if (Name.empty())
				return { .Reason = "Pipe name cannot be empty" };
			if (OpenMode == 0)
				return { .Reason = "Pipe open mode cannot be zero" };
			if (MaxInstances == 0 or MaxInstances > Win32::UnlimitedPipeInstances)
				return { .Reason = std::format("Pipe max instances must be between 1 and {}", Win32::UnlimitedPipeInstances) };
			if (OutBufferSize == 0)
				return { .Reason = "Pipe output buffer size cannot be zero" };
			if (InBufferSize == 0)
				return { .Reason = "Pipe input buffer size cannot be zero" };

			return { .IsValid = true };
		}
	};

	struct PipeClientDescription
	{
		std::wstring Name;
		Win32::DWORD DesiredAccess = 0;
		std::optional<Win32::SECURITY_ATTRIBUTES> SecurityAttributes;
		Win32::DWORD FlagsAndAttributes = 0;
		Win32::DWORD ConnectTimeout = 0;
		bool MessageMode = false;

		void Validate() const
		{
			if (auto isValid = IsValid(); not isValid)
				throw Error::RuntimeError{ isValid.Reason.value_or("PipeClientDescription is invalid") };
		}

		auto IsValid() const noexcept -> ValidateResult
		{
			if (Name.empty())
				return { .Reason = "Pipe name cannot be empty" };
			if (DesiredAccess == 0)
				return { .Reason = "Pipe desired access cannot be zero" };
			return { .IsValid = true };
		}
	};

	[[nodiscard]]
	auto CreatePipeServer(const PipeServerDescription& desc) -> Raii::Win32Handle
	{
		desc.Validate();
		auto sa = desc.SecurityAttributes
			? const_cast<Win32::SECURITY_ATTRIBUTES*>(std::addressof(*desc.SecurityAttributes))
			: static_cast<Win32::SECURITY_ATTRIBUTES*>(nullptr);
		auto pipeHandle =
			Win32::CreateNamedPipeW(
				desc.Name.c_str(), // name
				desc.OpenMode, // open mode
				desc.PipeMode, // pipe mode
				desc.MaxInstances, // max instances
				desc.OutBufferSize, // out buffer size
				desc.InBufferSize, // in buffer size
				desc.DefaultTimeout, // default timeout, a value of zero will result in a default time-out of 50 milliseconds.
				sa // security attributes
			);
		if (pipeHandle == Win32::InvalidHandleValue)
			throw Error::Win32Error{ Win32::GetLastError() };
		return Raii::Win32Handle{ pipeHandle };
	}

	[[nodiscard]]
	auto CreatePipeClient(const PipeClientDescription& desc) -> Raii::Win32Handle
	{
		desc.Validate();
		// https://docs.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-createfilew

		auto handle = Win32::HANDLE{ Win32::InvalidHandleValue };
		while (handle == Win32::InvalidHandleValue)
		{
			handle = Win32::CreateFileW(
				desc.Name.c_str(),
				desc.DesiredAccess,
				0, // share mode, not relevant for named pipes
				desc.SecurityAttributes
					? const_cast<Win32::SECURITY_ATTRIBUTES*>(std::addressof(*desc.SecurityAttributes))
					: nullptr,
				static_cast<Win32::DWORD>(Win32::OpenExisting), // creation disposition, only open existing pipes is valid
				desc.FlagsAndAttributes,
				nullptr // template file, not relevant for named pipes
			);
			if (handle == Win32::InvalidHandleValue)
			{
				if (auto lastError = Win32::GetLastError(); lastError != Win32::SystemCodes::PipeBusy or desc.ConnectTimeout == 0)
					throw Error::Win32Error{ lastError, "Failed to connect client pipe" };
				if (not Win32::WaitNamedPipeW(desc.Name.c_str(), desc.ConnectTimeout))
					throw Error::Win32Error{ Win32::GetLastError(), "Timed out trying to connect client pipe" };
			}
		}

		auto result = Raii::Win32Handle{ handle };
		if (desc.MessageMode)
		{
			auto mode = Win32::DWORD{Win32::ReadMode::Message};
			if (not Win32::SetNamedPipeHandleState(result.get(), &mode, nullptr, nullptr))
				throw Error::Win32Error{ Win32::GetLastError(), "Failed to set client pipe to message mode" };
		}
		return result;
	}
}
