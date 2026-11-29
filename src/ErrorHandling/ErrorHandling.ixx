export module ErrorHandling;
import std;
import Win32;

export namespace Common
{
	// https://learn.microsoft.com/en-us/windows/win32/api/errhandlingapi/nf-errhandlingapi-setunhandledexceptionfilter
	// https://stackoverflow.com/questions/3523716/is-there-a-function-to-convert-exception-pointers-struct-to-a-string
	// https://learn.microsoft.com/en-us/windows/win32/api/winnt/ns-winnt-exception_pointers
	auto TranslateErrorCode(
		Win32::DWORD errorCode,
		std::wstring_view moduleName
	) -> std::string
	{
		auto moduleToSearch =
			moduleName.empty() ? Win32::HMODULE{ nullptr } : Win32::GetModuleHandleW(moduleName.data());

		const auto flags =
			Win32::FormatOptions::AllocateBuffer
			| Win32::FormatOptions::FromSystem
			| Win32::FormatOptions::IgnoreInserts
			| (moduleToSearch ? Win32::FormatOptions::FromHModule : 0);

		auto messageBuffer = static_cast<void*>(nullptr);
		Win32::FormatMessageA(
			flags,
			moduleToSearch,
			errorCode,
			0,
			reinterpret_cast<char*>(&messageBuffer),
			0,
			nullptr
		);
		if (not messageBuffer)
		{
			const auto lastError = Win32::GetLastError();
			return std::format("FormatMessageA() failed on code {} with error {}", errorCode, lastError);
		}

		auto msg = std::string{ static_cast<char*>(messageBuffer) };
		// This should never happen
		// See also https://learn.microsoft.com/en-us/windows/win32/api/errhandlingapi/nf-errhandlingapi-raisefailfastexception
		if (Win32::LocalFree(messageBuffer))
			std::abort();

		while (not msg.empty() and (msg.back() == '\n' or msg.back() == '\r'))
			msg.pop_back();
		return msg;
	}
}

export namespace VectoredExceptionHandling
{
	enum Order : unsigned long long
	{
		CallLast = 0,
		CallFirst = 1
	};

	long Handler(Win32::_EXCEPTION_POINTERS* info)
	{
		Win32::HMODULE hm = nullptr;
		Win32::GetModuleHandleExW(Win32::FlagFromAddress, static_cast<Win32::LPCTSTR>(info->ExceptionRecord->ExceptionAddress), &hm);
		std::string modulePath(500, '\0');
		Win32::K32GetModuleFileNameExA(Win32::GetCurrentProcess(), hm, modulePath.data(), static_cast<Win32::DWORD>(modulePath.size()));
		modulePath = modulePath.c_str();

		constexpr std::string_view fmt =
R"(hello from the exception handler!
	msg: {}
	code: {:#x}
	address: {:#x}
	module: {}
)";
		std::println(
			fmt,
			Common::TranslateErrorCode(info->ExceptionRecord->ExceptionCode, L"ntdll.dll"),
			info->ExceptionRecord->ExceptionCode,
			reinterpret_cast<unsigned long long>(info->ExceptionRecord->ExceptionAddress),
			modulePath
		);

		return Win32::Continue;
	}

	void Run()
	{
		Win32::AddVectoredExceptionHandler(Order::CallFirst, &Handler);
		int* x = nullptr;
		int y = *x;
	}
}

export namespace StronglyTypedExceptionHandling
{
	class Win32Exception : public std::runtime_error
	{
	public:
		Win32Exception(Win32::DWORD errorCode, std::string_view msg, std::source_location loc = std::source_location::current())
			: runtime_error{ Format(errorCode, msg, loc) }
			, m_errorCode{ errorCode }
		{}

	public:
		[[nodiscard]]
		auto GetErrorCode() const noexcept -> Win32::DWORD { return m_errorCode; }

	protected:
		[[nodiscard]]
		static auto Format(Win32::DWORD errorCode, std::string_view msg, std::source_location loc) noexcept -> std::string
		{
			return std::format(
				"{} (code: {}, file: {}, line: {}, function: {})",
				msg,
				errorCode,
				loc.file_name(),
				loc.line(),
				loc.function_name()
			);
		}

	protected:
		Win32::DWORD m_errorCode = 0;
		std::string m_msg;
	};

	template<Win32::DWORD VErrorCode>
	class TypedWin32Exception : public Win32Exception
	{
	public:
		TypedWin32Exception(std::string_view msg, std::source_location loc = std::source_location::current())
			: Win32Exception{ VErrorCode, msg, loc }
		{}
	};

	constexpr auto KnownErrorCodes = std::array{ 
		Win32::SystemCodes::FileNotFound, 
		Win32::SystemCodes::AccessDenied, 
		Win32::SystemCodes::InvalidParameter 
	};

	// We use an object instead of a function to allow brace initialisation, which in turn gurantees 
	// left-to-right evaluation of the parameters, which is important for developer ergonomics and
	// to prevent surprises with GetLastError() getting wiped during argument evaluation.
	struct Win32Check
	{
		constexpr Win32Check(Win32::DWORD errorCode, std::string_view msg, std::source_location loc = std::source_location::current())
		{
			if (errorCode == 0)
				return;
			[&]<size_t...Ix>(std::index_sequence<Ix...>)
			{
				((KnownErrorCodes[Ix] == errorCode ? throw TypedWin32Exception<KnownErrorCodes[Ix]>{ msg, loc } : void()), ...);
			}(std::make_index_sequence<KnownErrorCodes.size()>{});
			throw Win32Exception{ errorCode, msg, loc };
		}
	};

	auto Run() -> int
	{
		try
		{
			Win32Check{ Win32::SystemCodes::FileNotFound, "This is a test error" };
		}
		catch (const TypedWin32Exception<Win32::SystemCodes::FileNotFound>& e)
		{
			std::println("Caught a TypedWin32Exception for FileNotFound: {}", e.what());
		}
		catch (const Win32Exception& e)
		{
			std::println("Caught a Win32Exception: {}", e.what());
		}
		return 0;
	}
}