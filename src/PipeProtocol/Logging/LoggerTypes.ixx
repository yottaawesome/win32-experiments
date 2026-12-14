export module PipeProtocol:Logging.LoggerTypes;
import std;
import :Logging.SimpleBufferedOutput;

namespace Logging
{
	enum class LoggerType
	{
		FileLoggerType = 0,
		ConsoleLoggerType = 1,
		FileAndLoggerType = 2
	};

	struct ConsoleLoggerType
	{
		void LogOut(std::string_view level, std::string_view message) const noexcept
		{}

		void LogOut(std::wstring_view level, std::wstring_view message) const noexcept
		{}
	};

	struct FileLoggerType
	{
		void LogOut(std::string_view level, std::string_view message) const noexcept
		{
			auto lock = std::scoped_lock{ fileMutex };

			static auto bufferedOutput =
				SimpleBufferedOutput<std::ofstream, char>{ "DataDryverService.log", BufferSize };
			bufferedOutput.Write(
				std::format(
					"[{}] [{}] {}\r\n",
					std::chrono::zoned_time{ std::chrono::current_zone(), std::chrono::system_clock::now() },
					level,
					message
				));
		}

		void LogOut(std::wstring_view level, std::wstring_view message) const noexcept
		{
			auto lock = std::scoped_lock{ fileMutex };

			static auto bufferedOutput =
				SimpleBufferedOutput<std::wofstream, wchar_t>{ L"DataDryverService.log", BufferSize };
			bufferedOutput.Write(
				std::format(
					L"[{}] [{}] {}\r\n",
					std::chrono::zoned_time{ std::chrono::current_zone(), std::chrono::system_clock::now() },
					level,
					message
				));
		}

		mutable std::mutex fileMutex = std::mutex{};
	};

	template<typename TLogger>
	concept IsLogger = requires(
		TLogger logger,
		std::string_view level1, std::string_view message1,
		std::wstring_view level2, std::wstring_view message2)
	{
		logger.Info("a {}", 1);
		logger.Info("a");
		logger.Warn("a {}", 1);
		logger.Error("a {}", 1);
		logger.Info(L"a {}", 1);
		logger.Info(L"a");
		logger.Warn(L"a {}", 1);
		logger.Error(L"a {}", 1);
	};
}