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

			//TestA();
			//TestB();
			TestC();
		}

	protected:
		// Pipes serialization and deserialization tests
		static auto TestA() -> void
		{
			{
				auto buffer = std::vector<std::byte>{};
				auto field = Ipc::Field<int>{ 42 };
				field.Serialize(buffer);
				auto field2 = Ipc::Field<int>{};
				field2.Deserialize(buffer);
				bool isFieldCorrect = field2.Value == 42;
			}

			{
				auto buffer = std::vector<std::byte>{};
				auto field = Ipc::Field<std::string>{ "Hello, world!" };
				field.Serialize(buffer);
				auto field2 = Ipc::Field<std::string>{};
				field2.Deserialize(buffer);
				bool isFieldCorrect = field2.Value == "Hello, world!";
			}

			{
				auto buffer = std::vector<std::byte>{};
				auto field = Ipc::Field<std::wstring>{ L"Hello, wide world!" };
				field.Serialize(buffer);
				auto field2 = Ipc::Field<std::wstring>{};
				field2.Deserialize(buffer);
				bool isFieldCorrect = field2.Value == L"Hello, wide world!";
			}

			{
				auto buffer = std::vector<std::byte>{};
				auto field1 = Ipc::Field<int>{ 42 };
				auto field2 = Ipc::Field<std::string>{ "Hello, world!" };

				field1.Serialize(buffer);
				field2.Serialize(buffer);

				auto dField = Ipc::Field<int>{};
				auto dField2 = Ipc::Field<std::string>{};
				dField.Deserialize(buffer);
				dField2.Deserialize(buffer);

				bool isField1Correct = dField.Value == 42;
				bool isField2Correct = dField2.Value == "Hello, world!";
			}
		}

		static auto TestB() -> void
		{
			auto buffer = Ipc::PipeBuffer{};
			buffer.Write(42);
			buffer.Write(std::string{ "Hello, world!" });
			buffer.Write(std::wstring{ L"Hello, wide world!" });
			auto intValue = buffer.Read<int>();
			auto stringValue = buffer.Read<std::string>();
			auto wstringValue = buffer.Read<std::wstring>();
			bool isIntCorrect = intValue == 42;
			bool isStringCorrect = stringValue == "Hello, world!";
			bool isWStringCorrect = wstringValue == L"Hello, wide world!";
		}

		static auto TestC() -> void
		{
			{
				auto buffer = Ipc::PipeBuffer{};
				auto vectorValue = std::vector<int>{ 1, 2, 3, 4, 5 };
				buffer.Write(vectorValue);
				auto readVector = buffer.ReadArray<int>();
				if (readVector != vectorValue)
					throw Error::RuntimeError{ "Integer array fields did not round trip" };
			}

			{
				auto buffer = Ipc::PipeBuffer{};
				auto vectorValue = std::vector<std::string>{ "A", "B", "C", "D", "E" };
				buffer.Write(vectorValue);
				auto readVector = buffer.ReadArray<std::string>();
				if (readVector != vectorValue)
					throw Error::RuntimeError{ "String array fields did not round trip" };
			}

			{
				auto buffer = Ipc::PipeBuffer{};
				auto vectorValue = std::vector<std::wstring>{ L"A", L"B", L"C", L"D", L"E" };
				buffer.Write(vectorValue);
				auto readVector = buffer.ReadArray<std::wstring>();
				if (readVector != vectorValue)
					throw Error::RuntimeError{ "String array fields did not round trip" };
			}

			{
				auto buffer = Ipc::PipeBuffer{};
				auto vectorValue = std::vector<float>{ 1.1f, 2.2f, 2.5f, 3.8f, 4.2f };
				buffer.Write(vectorValue);
				auto readVector = buffer.ReadArray<float>();
				if (readVector != vectorValue)
					throw  Error::RuntimeError{ "Float array fields did not round trip" };
			}

			{
				auto buffer = Ipc::PipeBuffer{};
				auto vectorValue = std::vector<bool>{ true, false, true };
				buffer.Write(true);
				buffer.Write(vectorValue);
				buffer.Write(42);
				if (not buffer.Read<bool>() or buffer.ReadArray<bool>() != vectorValue or
					buffer.Read<int>() != 42 or not buffer.empty())
					throw Error::RuntimeError{ "Boolean fields did not round trip" };
			}

			auto expectReadFailure = [](Ipc::PipeBuffer& buffer, auto read) -> void
			{
				const auto original = buffer.GetBuffer();
				try
				{
					read();
				}
				catch (const Error::RuntimeError&)
				{
					if (buffer.GetBuffer() != original)
						throw Error::RuntimeError{ "Failed read consumed bytes" };
					return;
				}
				throw Error::RuntimeError{ "Invalid buffer was accepted" };
			};

			{
				auto buffer = Ipc::PipeBuffer{};
				buffer.Write(std::uint8_t{ 2 });
				expectReadFailure(buffer, [&] { (void)buffer.Read<bool>(); });
			}

			{
				auto buffer = Ipc::PipeBuffer{};
				buffer.Write(std::uint32_t{ 2 });
				buffer.Write(42);
				expectReadFailure(buffer, [&] { (void)buffer.ReadArray<int>(); });
			}

			{
				auto buffer = Ipc::PipeBuffer{};
				buffer.Write(std::vector<std::string>{ "first", "second" });
				buffer.GetBuffer().pop_back();
				expectReadFailure(buffer, [&] { (void)buffer.ReadArray<std::string>(); });
			}
		}
	protected:
		std::optional<Ipc::DuplexAsyncServerPipe> m_serverPipe;
		std::optional<Ipc::DuplexAsyncClientPipe> m_clientPipe;
	};
}
