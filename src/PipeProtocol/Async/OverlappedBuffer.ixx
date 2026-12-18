export module PipeProtocol:Async.OverlappedBuffer;
import std;
import Win32;
import :Error;
import :Async.OverlappedOperation;

export namespace Async
{
	template<typename T>
	concept BufferedFunction = requires(T t, std::vector<std::byte>&buffer)
	{
		{ std::invoke(t, buffer) } -> std::same_as<std::unique_ptr<OverlappedOperation>>;
	};

	class OverlappedBuffer
	{
	public:
		OverlappedBuffer() = default;
		OverlappedBuffer(const OverlappedBuffer&) = delete;
		auto operator=(const OverlappedBuffer&) -> OverlappedBuffer & = delete;
		OverlappedBuffer(OverlappedBuffer&&) = default;
		auto operator=(OverlappedBuffer&& other) noexcept -> OverlappedBuffer&
		{
			if (this != &other)
			{
				// Finish the old read before releasing its buffer.
				m_overlapped.reset();
				m_buffer = std::move(other.m_buffer);
				m_overlapped = std::move(other.m_overlapped);
			}
			return *this;
		}

		auto Success() const -> bool
		{
			if (not m_overlapped)
				throw Error::RuntimeError{ "Buffer has no overlapped operation" };
			return m_overlapped->Success();
		}
		
		OverlappedBuffer(size_t bufferSize, BufferedFunction auto&& invoke)
		{
			m_buffer.resize(bufferSize);
			m_overlapped = std::invoke(std::forward<decltype(invoke)>(invoke), m_buffer);
		}

		auto WaitForCompletion() const -> bool
		{
			if (not m_overlapped)
				throw Error::RuntimeError{ "Buffer has no overlapped operation" };
			return m_overlapped->WaitForCompletion(Win32::Infinite);
		}

		[[nodiscard]]
		auto WaitForCompletion(Win32::DWORD timeoutMilliseconds) const -> bool
		{
			if (not m_overlapped)
				throw Error::RuntimeError{ "Buffer has no overlapped operation" };
			return m_overlapped->WaitForCompletion(timeoutMilliseconds);
		}

		[[nodiscard]]
		auto GetBuffer(this auto&& self) noexcept -> decltype(auto)
		{
			return std::forward_like<decltype(self)>(self.m_buffer);
		}

		template<typename T>
		[[nodiscard]]
		auto BufferAs() const -> T
		{
			auto bytesRead = GetByteCount();
			return T{ m_buffer.begin(), m_buffer.begin() + bytesRead };
		}

		template<>
		[[nodiscard]]
		auto BufferAs<std::string>() const -> std::string
		{
			auto bytesRead = GetByteCount();
			if (bytesRead == 0)
				return {};
			return std::string{ reinterpret_cast<const char*>(m_buffer.data()), bytesRead };
		}

		template<>
		[[nodiscard]]
		auto BufferAs<std::wstring>() const -> std::wstring
		{
			auto bytesRead = GetByteCount();
			if (bytesRead % sizeof(wchar_t) != 0)
				throw Error::RuntimeError{ "Pipe buffer contains an incomplete wide character" };
			auto result = std::wstring(bytesRead / sizeof(wchar_t), L'\0');
			if (bytesRead != 0)
				std::memcpy(result.data(), m_buffer.data(), bytesRead);
			return result;
		}

	protected:
		std::vector<std::byte> m_buffer;
		std::unique_ptr<Async::OverlappedOperation> m_overlapped;

		auto GetByteCount() const -> std::size_t
		{
			if (not m_overlapped)
				throw Error::RuntimeError{ "Buffer has no overlapped operation" };
			auto bytesRead = m_overlapped->BytesReadOrWritten();
			if (bytesRead > m_buffer.size())
				throw Error::RuntimeError{ "Transferred byte count exceeds buffer size" };
			return bytesRead;
		}
	};
}
