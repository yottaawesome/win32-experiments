export module PipeProtocol:Ipc.Pipes.PipeBuffer;
import std;
import :Error;
import :Concepts;

export namespace Ipc
{
	class PipeBuffer
	{
	public:
		static constexpr auto MaxArrayElements = std::uint32_t{ 1'048'576 };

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
		auto Write(const T& value)
		{
			if constexpr (std::same_as<std::remove_cv_t<T>, bool>)
				Write(static_cast<std::uint8_t>(value));
			else
				m_dataBuffer.append_range(std::as_bytes(std::span{ &value, 1 }));
		}

		template<Concepts::StdString TString>
		auto Write(const TString& value)
		{
			if (value.size() > std::numeric_limits<std::uint32_t>::max())
				throw Error::RuntimeError{ "String is too large to serialize" };

			Write(static_cast<std::uint32_t>(value.size()));
			AppendRanges(std::as_bytes(std::span{ value }));
		}

		template<Concepts::ArithmeticOrStdString T>
		auto Write(const std::vector<T>& value)
		{
			if (value.size() > MaxArrayElements)
				throw Error::RuntimeError{ "Vector is too large to serialize" };
			Write(static_cast<std::uint32_t>(value.size()));

			if constexpr (Concepts::StdString<T> or std::same_as<T, bool>)
			{
				for (const auto& element : value)
					Write(element);
			}
			else
			{
				AppendRanges(std::as_bytes(std::span{ value }));
			}
		}

		template<Concepts::ArithmeticOrStdString T>
		[[nodiscard]]
		auto Read() -> T
		{
			auto remaining = std::span<const std::byte>{ m_dataBuffer };
			auto value = ReadValue<T>(remaining);
			CommitRead(remaining);
			return value;
		}

		template<Concepts::ArithmeticOrStdString T>
		[[nodiscard]]
		auto ReadArray() -> std::vector<T>
		{
			auto remaining = std::span<const std::byte>{ m_dataBuffer };
			auto vectorSize = ReadValue<std::uint32_t>(remaining);
			if (vectorSize > MaxArrayElements)
				throw Error::RuntimeError{ "Vector is too large to deserialize" };
			if (vectorSize > remaining.size() / MinimumFieldSize<T>())
				throw Error::RuntimeError{ "Buffer is too small to deserialize vector data" };

			auto value = std::vector<T>{};
			value.reserve(vectorSize);
			for (auto i = std::uint32_t{}; i < vectorSize; ++i)
				value.push_back(ReadValue<T>(remaining));

			CommitRead(remaining);
			return value;
		}

	private:
		template<Concepts::ArithmeticOrStdString T>
		static constexpr auto MinimumFieldSize() -> std::size_t
		{
			if constexpr (Concepts::StdString<T>)
				return sizeof(std::uint32_t);
			else if constexpr (std::same_as<T, bool>)
				return sizeof(std::uint8_t);
			else
				return sizeof(T);
		}

		template<Concepts::Arithmetic T>
		static auto ReadValue(std::span<const std::byte>& remaining) -> T
		{
			if constexpr (std::same_as<std::remove_cv_t<T>, bool>)
			{
				auto byte = ReadValue<std::uint8_t>(remaining);
				if (byte > 1)
					throw Error::RuntimeError{ "Invalid serialized Boolean value" };
				return byte != 0;
			}
			else
			{
				if (remaining.size() < sizeof(T))
					throw Error::RuntimeError{ "Buffer is too small to deserialize field" };
				auto value = T{};
				std::memcpy(std::addressof(value), remaining.data(), sizeof(T));
				remaining = remaining.subspan(sizeof(T));
				return value;
			}
		}

		template<Concepts::StdString TString>
		static auto ReadValue(std::span<const std::byte>& remaining) -> TString
		{
			auto stringSizeChars = ReadValue<std::uint32_t>(remaining);
			auto stringSizeBytes = stringSizeChars * sizeof(TString::value_type);
			if (remaining.size() < stringSizeBytes)
				throw Error::RuntimeError{ "Buffer is too small to deserialize string data" };
			auto value = TString(stringSizeChars, '\0');
			std::memcpy(value.data(), remaining.data(), stringSizeBytes);
			remaining = remaining.subspan(stringSizeBytes);
			return value;
		}

		auto CommitRead(std::span<const std::byte> remaining) noexcept -> void
		{
			m_dataBuffer.erase(m_dataBuffer.begin(), m_dataBuffer.begin() + (std::ssize(m_dataBuffer) - std::ssize(remaining)));
		}

		auto AppendRanges(this auto&& self, auto&&...ranges) -> decltype(self)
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
