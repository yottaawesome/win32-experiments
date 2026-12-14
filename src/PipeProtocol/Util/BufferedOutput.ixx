export module PipeProtocol:Util.BufferedOutput;
import std;

export namespace Util
{
	template<typename T>
	concept Flushable = requires(T t, std::string s) { t.Flush(s); };

	// Type that accepts a Flushable interface can be used with BufferedString 
	// to flush the buffer when it reaches a certain size.
	template<std::ranges::sized_range TBuffer, std::ranges::sized_range TToAppend, typename TFlusher>
	struct BufferedCollection
	{
		constexpr ~BufferedCollection()
		{
			Flush();
		}

		constexpr BufferedCollection(std::size_t bufferSize)
			: m_bufferSize{ bufferSize }
		{
			m_buffer.reserve(bufferSize);
		}

		constexpr BufferedCollection(std::size_t bufferSize, Flushable auto f)
			: m_bufferSize{ bufferSize }
			, m_flusher{ f }
		{
			m_buffer.reserve(bufferSize);
		}

		constexpr void Write(const TToAppend& toAppend)
		{
			if (m_buffer.size() + toAppend.size() > m_bufferSize)
				Flush();
			m_buffer.insert(m_buffer.end(), toAppend.begin(), toAppend.end());
		}

		constexpr void Flush()
		{
			m_flusher.Flush(m_buffer);
			m_buffer.clear();
		}

		constexpr auto size() const noexcept -> std::size_t
		{
			return m_buffer.size();
		}

		constexpr auto GetFlusher() const noexcept -> const TFlusher&
		{
			return m_flusher;
		}

		TFlusher m_flusher;
		std::size_t m_bufferSize;
		TBuffer m_buffer;
	};
}

namespace
{
	struct TestFlusher
	{
		bool WasFlushed = false;
		constexpr void Flush(std::string_view s)
		{
			WasFlushed = true;
		}
	};

	using TestCollection = Util::BufferedCollection<std::string, std::string, TestFlusher>;

	static_assert(
		[] -> bool
		{
			auto bufferedCollection = TestCollection{ 10 };
			if (bufferedCollection.size() != 0)
				return "Size was not 0";
			bufferedCollection.Write("Hello");
			if (bufferedCollection.size() != 5)
				throw "Size was not 5";
			if (bufferedCollection.GetFlusher().WasFlushed)
				throw "Flusher was flushed too early";
			bufferedCollection.Write(" World!");
			if (bufferedCollection.size() != 7)
				throw "Size was not 7 after flush";
			if (not bufferedCollection.GetFlusher().WasFlushed)
				throw "Flusher was not flushed";
			bufferedCollection.Flush();
			if (bufferedCollection.size() != 0)
				throw "Expected size to be 0 after flush";

			return true;
		}(), 
		"Static BufferedCollection tests failed"
	);
}