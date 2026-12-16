export module PipeProtocol:Ipc.Pipes.Capabilities;
import std;
import Win32;
import :Error;
import :Async;
import :Raii;

// Capability mixins
export namespace Ipc
{
	struct AsyncOutboundPipe
	{
		void Flush(this auto&& self)
		{
			auto handle = self.GetPipe();
			if (handle and not Win32::FlushFileBuffers(handle))
				throw Error::Win32Error{ Win32::GetLastError(), "Failed to flush pipe buffers" };
		}

		[[nodiscard]]
		auto WriteAsync(this auto&& self, std::ranges::sized_range auto&& buffer) -> std::unique_ptr<Async::OverlappedOperation>
		{
			auto handle = self.GetPipe();
			if (not handle)
				throw Error::RuntimeError{ "Pipe handle is not valid" };

			return std::make_unique<Async::OverlappedOperation>(
				handle,
				[&](Win32::HANDLE h, Win32::OVERLAPPED* o) -> bool
				{
					auto bytesWritten = Win32::DWORD{};
					auto succeeded = Win32::WriteFile(
						h,
						std::ranges::data(buffer),
						static_cast<Win32::DWORD>(std::ranges::size(buffer)),
						std::addressof(bytesWritten),
						o
					);
					if (succeeded)
						return true;
					// in progress
					if (auto lastError = Win32::GetLastError(); lastError != Win32::SystemCodes::IoPending)
						throw Error::Win32Error{ lastError, "Failed to write to pipe" };
					return false;
				}
			);
		}
	};

	struct AsyncInboundPipe
	{
		[[nodiscard]]
		auto ReadAsync(this auto&& self, std::ranges::sized_range auto&& buffer) -> std::unique_ptr<Async::OverlappedOperation>
		{
			auto handle = self.GetPipe();
			if (not handle)
				throw Error::RuntimeError{ "Pipe handle is not valid" };

			return std::make_unique<Async::OverlappedOperation>(
				handle,
				[&](Win32::HANDLE h, Win32::OVERLAPPED* o) -> bool
				{
					auto bytesRead = Win32::DWORD{};
					auto succeeded = Win32::ReadFile(
						h,
						std::ranges::data(buffer),
						static_cast<Win32::DWORD>(std::ranges::size(buffer)),
						std::addressof(bytesRead),
						o
					);
					if (succeeded)
						return true;
					// in progress
					if (auto lastError = Win32::GetLastError(); lastError != Win32::SystemCodes::IoPending)
						throw Error::Win32Error{ lastError, "Failed to read from pipe" };
					return false;
				}
			);
		}

		[[nodiscard]]
		auto ReadAsync(this auto&& self, Win32::DWORD inBufferSize) -> Async::BufferAndOverlapped
		{
			auto handle = self.GetPipe();
			if (not handle)
				throw Error::RuntimeError{ "Pipe handle is not valid" };
			auto overlappedBuffer = Async::BufferAndOverlapped{};
			overlappedBuffer.Buffer.resize(inBufferSize);
			overlappedBuffer.Overlapped = std::make_unique<Async::OverlappedOperation>(
				handle,
				[&](Win32::HANDLE h, Win32::OVERLAPPED* o) -> bool
				{
					auto bytesRead = Win32::DWORD{};
					auto succeeded = Win32::ReadFile(
						h,
						overlappedBuffer.Buffer.data(),
						static_cast<Win32::DWORD>(overlappedBuffer.Buffer.size()),
						std::addressof(bytesRead),
						o
					);
					if (succeeded)
						return true;
					// in progress
					if (auto lastError = Win32::GetLastError(); lastError != Win32::SystemCodes::IoPending)
						throw Error::Win32Error{ lastError, "Failed to read from pipe" };
					return false;
				}
			);

			return overlappedBuffer;
		}
	};

	struct AsyncPipeServer
	{
		[[nodiscard]]
		constexpr auto IsServerPipe(this auto&&) noexcept -> bool
		{
			return true;
		}

		void Disconnect(this auto&& self)
		{
			auto handle = self.GetPipe();
			if (handle and not Win32::DisconnectNamedPipe(handle))
				throw Error::Win32Error{ Win32::GetLastError(), "Failed to disconnect named pipe" };
		}

		auto TryDisconnect(this auto&& self) noexcept -> bool
		{
			auto handle = self.GetPipe();
			if (not handle)
				return false;
			return Win32::DisconnectNamedPipe(handle) != 0;
		}

		[[nodiscard]]
		auto ConnectAsync(this auto&& self) -> std::unique_ptr<Async::OverlappedOperation>
		{
			auto handle = self.GetPipe();
			if (not handle)
				throw Error::RuntimeError{ "Pipe handle is not valid" };

			return std::make_unique<Async::OverlappedOperation>(
				handle,
				[&](Win32::HANDLE h, Win32::OVERLAPPED* o) -> bool
				{
					if (auto succeeded = Win32::ConnectNamedPipe(h, o); succeeded)
						return true;

					switch (auto lastError = Win32::GetLastError(); lastError)
					{
						case Win32::SystemCodes::IoPending:
							return false;
						case Win32::SystemCodes::PipeConnected:
							return true;
						default:
							throw Error::Win32Error{ lastError, "Failed to connect named pipe" };
					};
				}
			);
		}
	};
}