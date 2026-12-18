export module PipeProtocol:Ipc.Pipes.PipeBuffer;
import std;
import :Error;
import :Concepts;

export namespace Ipc
{
	// TODO: consider using std::bit_cast for constexpr compatibility
	class PipeBuffer
	{
	public:
		constexpr PipeBuffer() = default;
		constexpr PipeBuffer(std::vector<std::byte> buffer)
			: m_dataBuffer(std::move(buffer))
		{}

		constexpr PipeBuffer(const PipeBuffer&) = default;
		constexpr auto operator=(const PipeBuffer&) -> PipeBuffer & = default;
		constexpr PipeBuffer(PipeBuffer&&) = default;
		constexpr auto operator=(PipeBuffer&&) -> PipeBuffer & = default;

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

		constexpr auto clear() noexcept -> void
		{
			m_dataBuffer.clear();
		}

		template<Concepts::Arithmetic T>
		constexpr auto Add(const T& value)
		{
			m_dataBuffer.append_range(std::as_bytes(std::span{ &value, 1 }));
		}

		template<Concepts::StdString TString>
		constexpr auto Add(const TString& value)
		{
			if (value.size() > std::numeric_limits<std::uint32_t>::max())
				throw Error::RuntimeError{ "String is too large to serialize" };

			Add(static_cast<std::uint32_t>(value.size()));
			AppendRanges(std::as_bytes(std::span{ value }));
		}

		template<Concepts::ArithmeticOrStdString T>
		constexpr auto Add(const std::vector<T>& value)
		{
			// Add the vector's element count so we know how big the vector is when deserializing
			if (value.size() > std::numeric_limits<std::uint32_t>::max())
				throw Error::RuntimeError{ "Vector is too large to serialize" };
			Add(static_cast<std::uint32_t>(value.size()));

			if constexpr (Concepts::StdString<T>)
			{
				for (const auto& str : value)
				{
					Add(str);
				}
			}
			else
			{
				AppendRanges(std::as_bytes(std::span{ value }));
			}
		}

		template<Concepts::Arithmetic T>
		[[nodiscard]]
		constexpr auto Read() -> T
		{
			if (m_dataBuffer.size() < sizeof(T))
				throw Error::RuntimeError{ "Buffer is too small to deserialize field" };
			auto value = T{};
			std::memcpy(std::addressof(value), m_dataBuffer.data(), sizeof(T));
			m_dataBuffer.erase(m_dataBuffer.begin(), m_dataBuffer.begin() + sizeof(T));
			return value;
		}

		template<Concepts::StdString TString>
		constexpr auto Read() -> TString
		{
			// Get the character count of the string from the buffer
			auto stringSizeChars = Read<std::uint32_t>();
			// Calculate the string bytes
			auto stringSizeBytes = stringSizeChars * sizeof(TString::value_type);
			if (m_dataBuffer.size() < stringSizeBytes)
				throw Error::RuntimeError{ "Buffer is too small to deserialize string data" };
			auto value = TString(stringSizeChars, '\0');
			std::memcpy(value.data(), m_dataBuffer.data(), stringSizeBytes);
			m_dataBuffer.erase(m_dataBuffer.begin(), m_dataBuffer.begin() + stringSizeBytes);
			return value;
		}

		template<Concepts::ArithmeticOrStdString T>
		[[nodiscard]]
		constexpr auto ReadArray() -> std::vector<T>
		{
			// Get the number of serialized elements
			// Reserve space for the number of serialized elements
			auto value = std::vector<T>{};
			auto vectorSize = Read<std::uint32_t>();
			value.reserve(vectorSize);

			// Deserialize each element and add it to the vector
			for (auto i = std::uint32_t{}; i < vectorSize; ++i)
			{
				value.push_back(Read<T>());
			}
			return value;
		}

	private:
		constexpr auto AppendRanges(this auto&& self, auto&&...ranges) -> decltype(self)
		{
			auto newSize = self.m_dataBuffer.size() + (ranges.size() + ...);
			// Don't use resize() here, the append_range() lines will append to the buffer instead of filling the resize()-d space.
			self.m_dataBuffer.reserve(newSize);
			(self.m_dataBuffer.append_range(std::forward<decltype(ranges)>(ranges)), ...);
			return self;
		}

		std::vector<std::byte> m_dataBuffer{};
	};
}

namespace
{
	static_assert(
		[] -> bool
		{
			auto pipeBuffer = Ipc::PipeBuffer{};
			if (not pipeBuffer.empty())
				throw "PipeBuffer should be empty upon initialization";
			return true;
		}()
	);
}
