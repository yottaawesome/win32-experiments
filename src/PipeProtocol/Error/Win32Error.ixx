export module PipeProtocol:Error.Win32Error;
import std;
import Win32;
import :Error.RuntimeError;
import :Error.Functions;

export namespace Error
{
	//
	// Win32 error. Includes the Win32 error code and source location information in the error message.
	class Win32Error : public RuntimeError
	{
	public:
		explicit Win32Error(Win32::DWORD code, PlainMessage message)
			: RuntimeError(message)
			, code(code)
		{}
		explicit Win32Error(
			Win32::DWORD code,
			const std::source_location& loc = std::source_location::current(),
			const std::stacktrace& st = std::stacktrace::current()
		)
			: RuntimeError(PlainMessage{ Format(code, loc, st) })
			, code(code)
		{}

		explicit Win32Error(
			Win32::DWORD code,
			std::string_view message,
			const std::source_location& loc = std::source_location::current(),
			const std::stacktrace& st = std::stacktrace::current()
		)
			: RuntimeError(PlainMessage{ Format(code, message, loc, st) })
			, code(code)
		{}

		[[nodiscard]]
		constexpr auto Code() const noexcept -> Win32::DWORD
		{
			return code;
		}

		[[nodiscard]]
		constexpr auto ToString() const -> std::string
		{
			return what();
		}

		[[nodiscard]]
		constexpr auto operator==(Win32::DWORD other) const noexcept -> bool
		{
			return code == other;
		}

	private:
		[[nodiscard]]
		static auto Format(Win32::DWORD code, const std::source_location& loc, const std::stacktrace& st) -> std::string
		{
			return std::format("Win32 error {} ({}) at {}:{}:{}\n{}", Win32CodeToString(code), code, loc.file_name(), loc.line(), loc.column(), st);
		}

		[[nodiscard]]
		static auto Format(Win32::DWORD code, std::string_view message, const std::source_location& loc, const std::stacktrace& st) -> std::string
		{
			return std::format("{} - Win32 error {} ({}) at {}:{}:{}\n{}", message, Win32CodeToString(code), code, loc.file_name(), loc.line(), loc.column(), st);
		}

	private:
		Win32::DWORD code = 0;
	};

	template<Win32::DWORD VCode>
	struct SpecificWin32Error : public Win32Error
	{
		static constexpr auto SpecificCode = VCode;

		explicit SpecificWin32Error(PlainMessage message) : Win32Error(VCode, message) {}
		
		explicit SpecificWin32Error(
			const std::source_location& loc = std::source_location::current(),
			const std::stacktrace& st = std::stacktrace::current()) : Win32Error(VCode, loc, st) {}

		explicit SpecificWin32Error(
			std::string_view message,
			const std::source_location& loc = std::source_location::current(),
			const std::stacktrace& st = std::stacktrace::current()) : Win32Error(VCode, message, loc, st) {}
	};
}
