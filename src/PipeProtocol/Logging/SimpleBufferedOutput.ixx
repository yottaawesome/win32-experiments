export module PipeProtocol:Logging.SimpleBufferedOutput;
import std;

namespace Logging
{
	// A simple implementation of a thread-unsafe buffered output stream that writes to a file.
	template<typename TFileStream, typename TChar>
	struct SimpleBufferedOutput
	{
		using View = std::basic_string_view<TChar>;
		using String = std::basic_string<TChar>;

		~SimpleBufferedOutput()
		{
			Flush();
		}

		SimpleBufferedOutput(View fileName, std::size_t bufferSize)
			: m_file{ fileName.data(), std::ios::app }
			, m_bufferSize{ bufferSize }
		{
			if (m_file.fail())
				throw std::runtime_error{ "Failed to open log file" };
			m_buffer.reserve(bufferSize);
		}

		void Write(View message)
		{
			if (m_buffer.size() + message.size() > m_bufferSize)
			{
				m_file << m_buffer;
				m_buffer.clear();
			}
			m_buffer += message;
		}

		void Flush()
		{
			m_file << m_buffer;
			m_buffer.clear();
		}

		TFileStream m_file;
		std::size_t m_bufferSize;
		String m_buffer;
	};
	constexpr auto BufferSize = 1024;
}