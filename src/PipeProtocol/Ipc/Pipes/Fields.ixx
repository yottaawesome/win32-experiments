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

			// Append a single byte to indicate narrow or wide string. For now, we only support narrow strings.
			buffer.push_back(static_cast<std::byte>(0)); // 0 for narrow string, 1 for wide string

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
			if (buffer.empty())
				throw Error::RuntimeError{ "Buffer is too small to deserialize string type" };
			// ignore the first byte, which indicates narrow or wide string. For now, we only support narrow strings.
			buffer.erase(buffer.begin(), buffer.begin() + 1);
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

			// Append a single byte to indicate narrow or wide string.
			buffer.push_back(static_cast<std::byte>(1)); // 0 for narrow string, 1 for wide string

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
			if (buffer.empty())
				throw Error::RuntimeError{ "Buffer is too small to deserialize string type" };
			// ignore the first byte, which indicates narrow or wide string.
			buffer.erase(buffer.begin(), buffer.begin() + 1);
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
}