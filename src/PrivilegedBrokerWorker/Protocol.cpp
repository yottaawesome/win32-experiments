module;

#include <array>
#include <cstdint>
#include <type_traits>

module PrivilegedBrokerWorker:Protocol;

import :Error;
import :Pipe;
import :Win32;

namespace PrivilegedBrokerWorker
{
	constexpr std::uint32_t ProtocolVersion = 1;

	enum class RequestKind : std::uint32_t
	{
		DirectAccessResult = 1,
		ReadGreeting = 2,
		Complete = 3
	};

	struct Request
	{
		std::uint32_t Version = ProtocolVersion;
		RequestKind Kind{};
		std::uint32_t Value = 0;
		std::uint32_t Detail = 0;
	};

	struct Response
	{
		std::uint32_t Version = ProtocolVersion;
		std::uint32_t Status = Win32::ErrorSuccess;
		std::uint32_t Size = 0;
		std::uint32_t Reserved = 0;
		std::array<char, 256> Data{};
	};

	static_assert(std::is_trivially_copyable_v<Request>);
	static_assert(std::is_trivially_copyable_v<Response>);

	void WriteRequest(const Win32::HANDLE pipe, const Request& request)
	{
		WriteAll(pipe, &request, sizeof(request));
	}

	auto ReadRequest(const Win32::HANDLE pipe, const RequestKind expectedKind)
		-> Request
	{
		Request request{};
		ReadAll(pipe, &request, sizeof(request));

		if (request.Version != ProtocolVersion)
		{
			throw Failure{ L"The worker used an unsupported protocol version." };
		}

		if (request.Kind != expectedKind)
		{
			throw Failure{ L"The worker sent a request out of sequence." };
		}

		return request;
	}
}
