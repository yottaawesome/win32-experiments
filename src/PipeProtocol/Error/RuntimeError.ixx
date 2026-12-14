export module PipeProtocol:Error.RuntimeError;
import std;

export namespace Error
{
	struct PlainMessage
	{
		std::string Message;
	};

	//
	// Basic runtime error. Includes source location information in the error message.
	class RuntimeError : public std::runtime_error
	{
	public:
		explicit RuntimeError(PlainMessage message)
			: std::runtime_error(message.Message)
		{}
		explicit RuntimeError(
			std::string_view message,
			const std::source_location& loc = std::source_location::current(),
			const std::stacktrace& st = std::stacktrace::current()
		)
			: std::runtime_error(Format(message, loc, st))
		{}
	private:
		static auto Format(
			std::string_view message,
			const std::source_location& loc,
			const std::stacktrace& st
		) -> std::string
		{
			return std::format("{} at {}:{}:{}\n{}", message, loc.file_name(), loc.line(), loc.column(), st);
		}
	};
}
