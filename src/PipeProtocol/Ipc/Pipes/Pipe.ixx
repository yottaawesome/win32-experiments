export module PipeProtocol:Ipc.Pipe;
import std;
import Win32;
import :Error;
import :Async;
import :Raii;
import :Ipc.Pipes.Capabilities;

export namespace Ipc
{
	template<typename...TCapabilities>
	class Pipe : public TCapabilities...
	{
	public:
		~Pipe()
		{
			Close();
		}

		auto Close(this auto&& self)
		{
			if constexpr (requires { requires self.IsServerPipe(); })
			{
				self.Disconnect();
			}
		}

		constexpr Pipe(Raii::Win32Handle pipe)
			: m_pipe(std::move(pipe))
		{ 
			if (not m_pipe.IsValid())
				throw Error::RuntimeError{ "Pipe handle is not valid" };
		}

		constexpr Pipe(Raii::Win32Handle pipe, TCapabilities&&...)
			: m_pipe(std::move(pipe))
		{
			if (not m_pipe.IsValid())
				throw Error::RuntimeError{ "Pipe handle is not valid" };
		}

		[[nodiscard]]
		constexpr auto GetPipe(this auto&& self) noexcept -> Win32::HANDLE
		{
			return self.m_pipe.GetHandle();
		}

	protected:
		Raii::Win32Handle m_pipe;
	};

	using DuplexServerPipe = Pipe<AsyncInboundPipe, AsyncOutboundPipe, AsyncPipeServer>;
	using DuplexClientPipe = Pipe<AsyncInboundPipe, AsyncOutboundPipe>;
}
