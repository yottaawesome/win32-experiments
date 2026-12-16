export module PipeProtocol:Ipc.Pipes.Pipe;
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

		constexpr Pipe(const Pipe&) = delete;
		auto operator=(const Pipe&) -> Pipe & = delete;
		constexpr Pipe(Pipe&&) = default;
		auto operator=(Pipe&&) -> Pipe & = default;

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

	public:
		auto Close(this auto&& self)
		{
			if constexpr (requires { requires self.IsServerPipe(); })
			{
				self.TryDisconnect();
			}
			self.m_pipe.reset();
		}

		[[nodiscard]]
		constexpr auto GetPipe(this auto&& self) noexcept -> Win32::HANDLE
		{
			return self.m_pipe.get();
		}

	protected:
		Raii::Win32Handle m_pipe;
	};

	using DuplexAsyncServerPipe = Pipe<AsyncInboundPipe, AsyncOutboundPipe, AsyncPipeServer>;
	using DuplexAsyncClientPipe = Pipe<AsyncInboundPipe, AsyncOutboundPipe>;
}
