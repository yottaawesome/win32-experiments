export module PipeProtocol:Ipc.Pipes.Fields;
import std;
import :Error;

export namespace Ipc
{
	template<typename T, typename TDummy = struct Dummy>
	struct Field
	{
		T Value{};

		// Adds the binary representation of the field to the end of the buffer.
		constexpr auto Serialize(std::vector<std::byte>& buffer)
		{
			buffer.resize(buffer.size() + sizeof(T));
			auto start = buffer.data() + buffer.size() - sizeof(T);
			std::memcpy(start, std::addressof(Value), sizeof(T));
		}

		// Extracts the binary representation of the field from the start of the buffer.
		constexpr auto Deserialize(std::vector<std::byte>& buffer)
		{
			if (buffer.size() < sizeof(T))
				throw Error::RuntimeError{ "Buffer is too small to deserialize field" };
			std::memcpy(std::addressof(Value), buffer.data(), sizeof(T));
			buffer.erase(buffer.begin(), buffer.begin() + sizeof(T));
		}
	};

	template<typename TDummy>
	struct Field<std::string, TDummy>
	{
		std::string Value{};

		constexpr auto Serialize(std::vector<std::byte>& buffer)
		{
			if (Value.size() > std::numeric_limits<std::uint32_t>::max())
				throw Error::RuntimeError{ "String is too large to serialize" };
			const auto stringByteSize = static_cast<std::uint32_t>(Value.size());

			// Append the string length as a 32-bit unsigned integer to the buffer
			buffer.resize(buffer.size() + sizeof(std::uint32_t));
			auto start = buffer.data() + buffer.size() - sizeof(std::uint32_t);
			std::memcpy(start, &stringByteSize, sizeof(std::uint32_t));

			// Append the string data to the buffer
			buffer.resize(buffer.size() + stringByteSize);
			start = buffer.data() + buffer.size() - stringByteSize;
			std::memcpy(start, Value.data(), stringByteSize);
		}

		constexpr auto Deserialize(std::vector<std::byte>& buffer)
		{
			// get the string length as a 32-bit unsigned integer from the buffer
			if (buffer.size() < sizeof(std::uint32_t))
				throw Error::RuntimeError{ "Buffer is too small to deserialize string length" };
			auto stringByteSize = std::uint32_t{};
			std::memcpy(&stringByteSize, buffer.data(), sizeof(std::uint32_t));
			buffer.erase(buffer.begin(), buffer.begin() + sizeof(std::uint32_t));

			if (buffer.size() < stringByteSize)
				throw Error::RuntimeError{ "Buffer is too small to deserialize string data" };
			Value = std::string(stringByteSize / sizeof(char), '\0');
			std::memcpy(Value.data(), buffer.data(), stringByteSize);
			buffer.erase(buffer.begin(), buffer.begin() + stringByteSize);
		}
	};

	template<typename TDummy>
	struct Field<std::wstring, TDummy>
	{
		std::wstring Value{};

		constexpr auto Serialize(std::vector<std::byte>& buffer)
		{
			if (Value.size() > std::numeric_limits<std::uint32_t>::max() / sizeof(wchar_t))
				throw Error::RuntimeError{ "Wide string is too large to serialize" };
			const auto stringByteSize = static_cast<std::uint32_t>(Value.size() * sizeof(wchar_t));

			// Append the string length as a 32-bit unsigned integer to the buffer
			buffer.resize(buffer.size() + sizeof(std::uint32_t));
			auto start = buffer.data() + buffer.size() - sizeof(std::uint32_t);
			std::memcpy(start, &stringByteSize, sizeof(std::uint32_t));

			// Append the string data to the buffer
			buffer.resize(buffer.size() + stringByteSize);
			start = buffer.data() + buffer.size() - stringByteSize;
			std::memcpy(start, Value.data(), stringByteSize);
		}

		constexpr auto Deserialize(std::vector<std::byte>& buffer)
		{
			// get the string length as a 32-bit unsigned integer from the buffer
			if (buffer.size() < sizeof(std::uint32_t))
				throw Error::RuntimeError{ "Buffer is too small to deserialize string length" };
			auto stringByteSize = std::uint32_t{};
			std::memcpy(&stringByteSize, buffer.data(), sizeof(std::uint32_t));
			buffer.erase(buffer.begin(), buffer.begin() + sizeof(std::uint32_t));

			if (buffer.size() < stringByteSize)
				throw Error::RuntimeError{ "Buffer is too small to deserialize string data" };
			if (stringByteSize % sizeof(wchar_t) != 0)
				throw Error::RuntimeError{ "String data contains an incomplete wide character" };
			Value = std::wstring(stringByteSize / sizeof(wchar_t), '\0');
			std::memcpy(Value.data(), buffer.data(), stringByteSize);
			buffer.erase(buffer.begin(), buffer.begin() + stringByteSize);
		}
	};

	template<typename T>
	struct Field<std::vector<T>, struct Dummy>
	{
		std::vector<T> Value{};
		constexpr auto Serialize(std::vector<std::byte>& buffer)
		{
			if (Value.size() > std::numeric_limits<std::uint32_t>::max())
				throw Error::RuntimeError{ "Vector is too large to serialize" };
			const auto vectorSize = static_cast<std::uint32_t>(Value.size());
			// Append the vector length as a 32-bit unsigned integer to the buffer
			buffer.resize(buffer.size() + sizeof(std::uint32_t));
			auto start = buffer.data() + buffer.size() - sizeof(std::uint32_t);
			std::memcpy(start, &vectorSize, sizeof(std::uint32_t));
			// Append each element of the vector to the buffer
			for (const auto& element : Value)
			{
				auto field = Field<T>{ element };
				field.Serialize(buffer);
			}
		}
		constexpr auto Deserialize(std::vector<std::byte>& buffer)
		{
			if (buffer.size() < sizeof(std::uint32_t))
				throw Error::RuntimeError{ "Buffer is too small to deserialize vector length" };
			auto vectorSize = std::uint32_t{};
			std::memcpy(&vectorSize, buffer.data(), sizeof(std::uint32_t));
			buffer.erase(buffer.begin(), buffer.begin() + sizeof(std::uint32_t));
			Value.clear();
			Value.reserve(vectorSize);
			for (std::uint32_t i = 0; i < vectorSize; ++i)
			{
				auto field = Field<T>{};
				field.Deserialize(buffer);
				Value.push_back(field.Value);
			}
		}
	};
}