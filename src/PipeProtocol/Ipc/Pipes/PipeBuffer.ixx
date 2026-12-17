export module PipeProtocol:Ipc.Pipes.PipeBuffer;
import std;
import :Error;
import :Concepts;

export namespace Ipc
{
	class PipeBuffer
	{
	public:
		PipeBuffer() = default;
		PipeBuffer(std::vector<std::byte> buffer)
			: m_dataBuffer(std::move(buffer))
		{}

		[[nodiscard]]
		constexpr auto GetBuffer(this auto&& self) noexcept -> decltype(auto)
		{
			return std::forward_like<decltype(self)>(self.m_dataBuffer);
		}

		[[nodiscard]]
		constexpr auto size() const noexcept -> std::size_t
		{
			return m_dataBuffer.size();
		}

		[[nodiscard]]
		constexpr auto empty() const noexcept -> bool
		{
			return m_dataBuffer.empty();
		}

		template<typename T>
		auto Add(const T& value)
		{
			auto bytes = std::as_bytes(std::span{ &value, 1 });
			m_dataBuffer.append_range(bytes);
		}

		template<>
		auto Add<std::string>(const std::string& value)
		{
			const auto dataBytes = std::as_bytes(std::span{ value });

			if (dataBytes.size() > std::numeric_limits<std::uint32_t>::max())
				throw Error::RuntimeError{ "String is too large to serialize" };

			const auto stringByteSize = static_cast<std::uint32_t>(dataBytes.size());
			const auto lengthBytes = std::as_bytes(std::span{ &stringByteSize, 1 });

			AppendRanges(lengthBytes, dataBytes);
		}

		auto AppendRanges(this auto&& self, auto&&...ranges) -> decltype(self)
		{
			auto newSize = self.m_dataBuffer.size() + (ranges.size() + ...);
			self.m_dataBuffer.resize(newSize);
			(self.m_dataBuffer.append_range(std::forward<decltype(ranges)>(ranges)), ...);
			return self;
		}

		template<>
		auto Add<std::wstring>(const std::wstring& value)
		{
			const auto dataBytes = std::as_bytes(std::span{ value });
			if (dataBytes.size() > std::numeric_limits<std::uint32_t>::max())
				throw Error::RuntimeError{ "String is too large to serialize" };

			const auto stringByteSize = static_cast<std::uint32_t>(dataBytes.size());
			const auto lengthBytes = std::as_bytes(std::span{ &stringByteSize, 1 });

			AppendRanges(lengthBytes, dataBytes);
		}

		template<typename T>
		auto Add(const std::vector<T>& value)
		{
			auto vectorByteSizeAsSizeT = value.size() * sizeof(T);
			if (vectorByteSizeAsSizeT > std::numeric_limits<std::uint32_t>::max())
				throw Error::RuntimeError{ "Vector is too large to serialize" };

			if constexpr (std::same_as<T, std::string> or std::same_as<T, std::wstring>)
			{
				auto totalAdditionalBytes = std::as_bytes(std::span{value});
				m_dataBuffer.resize(m_dataBuffer.size() + sizeof(std::uint32_t) + totalAdditionalBytes.size());
				for (const auto& str : value)
				{
					Add(str);
				}
			}
			else
			{
				const auto vectorByteSize = static_cast<std::uint32_t>(vectorByteSizeAsSizeT);
				auto bytes = std::as_bytes(std::span{ &vectorByteSize, 1 });
				m_dataBuffer.append_range(bytes);
				bytes = std::as_bytes(std::span{ value });
				m_dataBuffer.append_range(bytes);
			}
		}

		template<typename T>
		[[nodiscard]]
		auto Read() -> T
		{
			if (m_dataBuffer.size() < sizeof(T))
				throw Error::RuntimeError{ "Buffer is too small to deserialize field" };
			auto value = T{};
			std::memcpy(std::addressof(value), m_dataBuffer.data(), sizeof(T));
			m_dataBuffer.erase(m_dataBuffer.begin(), m_dataBuffer.begin() + sizeof(T));
			return value;
		}

		template<>
		[[nodiscard]]
		auto Read<std::string>()->std::string
		{
			if (m_dataBuffer.size() < sizeof(std::uint32_t))
				throw Error::RuntimeError{ "Buffer is too small to deserialize string length" };
			auto stringByteSize = std::uint32_t{};
			std::memcpy(&stringByteSize, m_dataBuffer.data(), sizeof(std::uint32_t));
			m_dataBuffer.erase(m_dataBuffer.begin(), m_dataBuffer.begin() + sizeof(std::uint32_t));
			if (m_dataBuffer.size() < stringByteSize)
				throw Error::RuntimeError{ "Buffer is too small to deserialize string data" };
			auto value = std::string(stringByteSize / sizeof(char), '\0');
			std::memcpy(value.data(), m_dataBuffer.data(), stringByteSize);
			m_dataBuffer.erase(m_dataBuffer.begin(), m_dataBuffer.begin() + stringByteSize);
			return value;
		}

		template<>
		[[nodiscard]]
		auto Read<std::wstring>()->std::wstring
		{
			// Read the string length as a 32-bit unsigned integer from the buffer
			if (m_dataBuffer.size() < sizeof(std::uint32_t))
				throw Error::RuntimeError{ "Buffer is too small to deserialize string length" };
			auto stringByteSize = std::uint32_t{};
			std::memcpy(&stringByteSize, m_dataBuffer.data(), sizeof(std::uint32_t));
			if (stringByteSize % sizeof(wchar_t) != 0)
				throw Error::RuntimeError{ "String data contains an incomplete wide character" };

			m_dataBuffer.erase(m_dataBuffer.begin(), m_dataBuffer.begin() + sizeof(std::uint32_t));
			if (m_dataBuffer.size() < stringByteSize)
				throw Error::RuntimeError{ "Buffer is too small to deserialize string data" };
			auto value = std::wstring(stringByteSize / sizeof(wchar_t), L'\0');
			std::memcpy(value.data(), m_dataBuffer.data(), stringByteSize);
			m_dataBuffer.erase(m_dataBuffer.begin(), m_dataBuffer.begin() + stringByteSize);
			return value;
		}

		template<typename T>
		[[nodiscard]]
		auto ReadArray() -> std::vector<T>
		{
			if (m_dataBuffer.size() < sizeof(std::uint32_t))
				throw Error::RuntimeError{ "Buffer is too small to deserialize vector length" };
			auto vectorByteSize = std::uint32_t{};
			std::memcpy(&vectorByteSize, m_dataBuffer.data(), sizeof(std::uint32_t));
			m_dataBuffer.erase(m_dataBuffer.begin(), m_dataBuffer.begin() + sizeof(std::uint32_t));
			if (vectorByteSize % sizeof(T) != 0)
				throw Error::RuntimeError{ "Vector data contains an incomplete element" };
			if (m_dataBuffer.size() < vectorByteSize)
				throw Error::RuntimeError{ "Buffer is too small to deserialize vector data" };

			auto totalElements = vectorByteSize / sizeof(T);
			auto value = std::vector<T>{};
			value.reserve(totalElements);
			auto offset = std::size_t{};
			for (auto i = std::uint32_t{}; i < totalElements; ++i)
			{
				auto element = T{};
				std::memcpy(std::addressof(element), m_dataBuffer.data() + offset, sizeof(T));
				value.push_back(element);
				offset += sizeof(T);
			}
			m_dataBuffer.erase(m_dataBuffer.begin(), m_dataBuffer.begin() + vectorByteSize);
			return value;
		}

	private:
		std::vector<std::byte> m_dataBuffer{};
	};
}
