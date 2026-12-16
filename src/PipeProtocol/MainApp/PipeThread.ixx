export module PipeProtocol:MainApp.PipeThread;
import std;
import Win32;
import :Error;
import :Async;
import :Ipc;

export namespace MainApp
{
	class PipeThread : public Async::BasicThread
	{
		friend class Async::BasicThread;
	public:
		PipeThread() = default;

	protected:
		auto Run(this auto&& self) -> void
		{
			auto pipename = std::format(L"\\\\.\\pipe\\pipeprotocol-{}", std::this_thread::get_id());

			auto pipeServer = 
				[pipename] -> Ipc::DuplexAsyncServerPipe
				{
					auto serverPipeHandle = Ipc::CreatePipeServer(
						Ipc::PipeServerDescription{
							.Name = pipename,
							.OpenMode = Win32::PipeAccess::Duplex | Win32::FileFlags::Overlapped | Win32::FileFlags::FirstPipeInstance,
							.PipeMode = Win32::PipeType::Message | Win32::Pipe::RejectRemoteClients | Win32::ReadMode::Message,
							.MaxInstances = 1,
							.OutBufferSize = 4096,
							.InBufferSize = 4096,
							.DefaultTimeout = 0,
							.SecurityAttributes =
								Win32::SECURITY_ATTRIBUTES{
									.nLength = sizeof(Win32::SECURITY_ATTRIBUTES),
									.bInheritHandle = false,
								}
						});
					auto pipeServer = Ipc::DuplexAsyncServerPipe(std::move(serverPipeHandle));
					return pipeServer;
				}();

			auto connectOp = pipeServer.ConnectAsync();

			auto pipeClient =
				[pipename] -> Ipc::DuplexAsyncClientPipe
				{
					return Ipc::CreatePipeClient(
						Ipc::PipeClientDescription{
							.Name = pipename,
							.DesiredAccess = Win32::AccessRights::GenericRead | Win32::AccessRights::GenericWrite,
							.FlagsAndAttributes = Win32::FileFlags::Overlapped | Win32::Security::Identification,
							.ConnectTimeout = 5000,
							.MessageMode = true
						});
				}();

			connectOp->WaitForCompletion();
			if (not connectOp->Success())
				throw Error::RuntimeError{ "Failed to connect pipe" };

			auto writeOperation = pipeServer.WriteAsync("Lol");
			auto readOperation = pipeClient.ReadAsync(4096);

			writeOperation->WaitForCompletion();
			readOperation.WaitForCompletion();

			auto readString = readOperation.BufferAs<std::string>();
			bool isExpected = readString == "Lol";
		}

	protected:
		std::optional<Ipc::DuplexAsyncServerPipe> m_serverPipe;
		std::optional<Ipc::DuplexAsyncClientPipe> m_clientPipe;
	};
}
