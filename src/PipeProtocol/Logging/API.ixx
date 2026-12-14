export module PipeProtocol:Logging.API;
import std;
import :Logging.LoggerTypes;

// There's a compiler bug where if this is moved to the anonymous namespace, the compiler 
// will seemingly elide the function body leaving the linker to generate undefined function errors.
namespace Logging
{
	template<typename TLoggerType>
	class Logger
	{
	public:
		template<typename...TArgs>
		void Info(std::format_string<TArgs...> fmt, TArgs&&... args) const noexcept
		try { LogOut("INFO", std::format(fmt, std::forward<TArgs>(args)...)); }
		catch (...) {}

		template<typename...TArgs>
		void Warn(std::format_string<TArgs...> fmt, TArgs&&... args) const noexcept
		try { LogOut("WARN", std::format(fmt, std::forward<TArgs>(args)...)); }
		catch (...) {}

		template<typename...TArgs>
		void Error(std::format_string<TArgs...> fmt, TArgs&&... args) const noexcept
		try { LogOut("ERROR", std::format(fmt, std::forward<TArgs>(args)...)); }
		catch (...) {}

		void Error(const std::exception& ex) const noexcept
		try { LogOut("ERROR", ex.what()); }
		catch (...) {}

		void Error(std::string_view message, const std::exception& ex) const noexcept
		try { LogOut("ERROR", std::format("{}: {}", message, ex.what())); }
		catch (...) {}

		template<typename...TArgs>
		void Info(std::wformat_string<TArgs...> fmt, TArgs&&... args) const
		try { LogOut(L"INFO", std::format(fmt, std::forward<TArgs>(args)...)); }
		catch (...) {}

		template<typename...TArgs>
		void Warn(std::wformat_string<TArgs...> fmt, TArgs&&... args)  const
		try { LogOut(L"WARN", std::format(fmt, std::forward<TArgs>(args)...)); }
		catch (...) {}

		template<typename...TArgs>
		void Error(std::wformat_string<TArgs...> fmt, TArgs&&... args) const
		try { LogOut(L"ERROR", std::format(fmt, std::forward<TArgs>(args)...)); }
		catch (...) {}

	private:
		void LogOut(std::string_view level, std::string_view message) const
		{
			m_logger.LogOut(level, message);
		}

		void LogOut(std::wstring_view level, std::wstring_view message) const
		{
			m_logger.LogOut(level, message);
		}

		TLoggerType m_logger;
	};
}

export constexpr auto Log = 
	[] constexpr noexcept -> Logging::IsLogger auto
	{
		constexpr auto TypeOfLogger = Logging::LoggerType::FileLoggerType;

		if constexpr (TypeOfLogger == Logging::LoggerType::FileLoggerType)
		{
			return Logging::Logger<Logging::FileLoggerType>{};
		}
		else if constexpr (TypeOfLogger == Logging::LoggerType::ConsoleLoggerType)
		{
			return Logging::Logger<Logging::ConsoleLoggerType>{};
		}
		else
		{
			// TODO: Implement a logger that logs to both file and console
			return Logging::Logger<Logging::ConsoleLoggerType>{};
		}
	}();
