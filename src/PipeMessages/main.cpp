import std;
import win32;

struct HandleDeleter
{
    static void operator()(Win32::HANDLE h) noexcept
    {
        if (h and h != Win32::InvalidHandleValue)
            Win32::CloseHandle(h);
    }
};
using UniqueHandle = std::unique_ptr<std::remove_pointer_t<Win32::HANDLE>, HandleDeleter>;

[[nodiscard]]
auto TranslateErrorCode(Win32::DWORD errorCode) -> std::string
{
    constexpr Win32::DWORD flags =
        Win32::FormatMessageFlags::AllocateBuffer
        | Win32::FormatMessageFlags::FromSystem
        | Win32::FormatMessageFlags::IgnoreInserts;

    auto messageBuffer = static_cast<void*>(nullptr);
    Win32::FormatMessageA(
        flags,
        nullptr,
        errorCode,
        0,
        reinterpret_cast<char*>(&messageBuffer),
        0,
        nullptr
    );
    if (not messageBuffer)
    {
        const auto lastError = Win32::GetLastError();
        return std::format("FormatMessageA() failed on code {} with error {}", errorCode, lastError);
    }

    auto msg = std::string(static_cast<char*>(messageBuffer));
    // This should never happen
    // See also https://learn.microsoft.com/en-us/windows/win32/api/errhandlingapi/nf-errhandlingapi-raisefailfastexception
    if (Win32::LocalFree(messageBuffer))
        std::abort();

	while (not msg.empty() and (msg.back() == '\n' or msg.back() == '\r'))
		msg.pop_back();
    return msg;
}

struct Win32Error final : std::runtime_error
{
    Win32Error(Win32::DWORD errorCode, std::string_view msg, std::source_location loc = std::source_location::current())
        : std::runtime_error{Format(errorCode, msg, loc)}
    { }

    [[nodiscard]]
    static auto Format(Win32::DWORD errorCode, std::string_view msg, std::source_location loc) -> std::string
    {
        return std::format(
            "{}: {} ({}) -> {}:{}:{}",
            msg,
            TranslateErrorCode(errorCode),
            errorCode,
            loc.function_name(),
            loc.file_name(),
            loc.line()
        );
    }
};

struct Overlapped : Win32::OVERLAPPED
{
    Overlapped()
    {
        hEvent = Win32::CreateEventW(nullptr, true, false, nullptr);
        if (not hEvent)
            throw Win32Error(Win32::GetLastError(), "CreateEventW() failed");
        ServerConnected = UniqueHandle(hEvent);
    }

    [[nodiscard]]
    auto Wait(Win32::DWORD millis) const -> bool
    {
        auto waitStatus = Win32::WaitForSingleObject(ServerConnected.get(), millis);
        return waitStatus == Win32::WaitObject0;
    }

    UniqueHandle ServerConnected{};
};

namespace PipeOperations
{
    constexpr auto BufferSize = 1024;
    constexpr auto PipeSize = BufferSize;
    constexpr std::wstring_view pipeName = LR"(\\.\pipe\thynamedpipe)";
    
    [[nodiscard]]
    auto OpenServerPipe() -> UniqueHandle
    {
        auto serverPipe = Win32::CreateNamedPipeW(
            pipeName.data(),             // pipe name 
            Win32::Pipes::OpenMode::Mode::Duplex | Win32::Pipes::OpenMode::Flags::Overlapped,       // read/write access 
            Win32::Pipes::PipeMode::Type::Message | Win32::Pipes::PipeMode::Read::Message,      // message type pipe 
            Win32::Pipes::UnlimitedInstances, // max. instances  
            PipeSize,                  // output buffer size 
            PipeSize,                  // input buffer size 
            0,                        // client time-out 
            nullptr
        );
        if (not serverPipe or serverPipe == Win32::InvalidHandleValue)
            throw Win32Error{Win32::GetLastError(), "CreateNamedPipeW() failed"};
        return UniqueHandle{serverPipe};
    }

    [[nodiscard]]
    auto OpenClientPipe() -> UniqueHandle
    {
        auto clientPipe = Win32::CreateFileW(
            pipeName.data(),   // pipe name 
            Win32::AccessRights::GenericRead | Win32::AccessRights::GenericWrite,
            0,              // no sharing 
            nullptr,           // default security attributes
            Win32::OpenExisting,  // opens existing pipe 
            0,              // default attributes 
            nullptr
        );
        if (not clientPipe or clientPipe == Win32::InvalidHandleValue)
            throw Win32Error{Win32::GetLastError(), "CreateFile() failed"};

        auto dwMode = Win32::DWORD{Win32::Pipes::PipeMode::Read::Message};
        auto success = Win32::SetNamedPipeHandleState(
            clientPipe,    // pipe handle 
            &dwMode,  // new pipe mode 
            nullptr,     // don't set maximum bytes 
            nullptr
        );
        if (not success)
            throw Win32Error{Win32::GetLastError(), "SetNamedPipeHandleState() failed"};

        return UniqueHandle{clientPipe};
    }

    enum class MessageType
    {
        Unset,
        TypeA,
        TypeB,
    };
    enum class Subtype
    {
        Unset,
        TypeA,
        TypeB,
    };
    struct Header
    {
        MessageType Type = MessageType::Unset;
        Subtype Subtype = Subtype::Unset;
    };

    [[nodiscard]]
    auto ReadPipe(Win32::HANDLE pipe) -> std::vector<std::byte>
    {
        auto returnBuffer = std::vector<std::byte>{ BufferSize };
        auto totalBytesRead = Win32::DWORD{};
        while (true)
        {
            auto bytesRead = Win32::DWORD{};
            auto success = Win32::ReadFile(
                pipe,    // pipe handle 
                returnBuffer.data() + totalBytesRead,    // buffer to receive reply 
                BufferSize,  // size of buffer 
                &bytesRead,  // number of bytes read 
                nullptr// not overlapped 
            );
            totalBytesRead += bytesRead;
            if (success)
            {
                returnBuffer.resize(totalBytesRead);
                return returnBuffer;
            }
            if (auto lastError = Win32::GetLastError(); lastError != Win32::ErrorCodes::MoreData)
                throw Win32Error{lastError, "ReadFile() failed."};
            returnBuffer.resize(returnBuffer.size() + BufferSize);
        }
    }

    [[nodiscard]]
    auto ReadWithHeader(Win32::HANDLE pipe) -> std::pair<Header, std::vector<std::byte>>
    {
        auto data = ReadPipe(pipe);
        if (data.size() < sizeof(Header))
            return {};
        return { *reinterpret_cast<Header*>(data.data()), { data.begin() + sizeof(Header), data.end()} };
    }

    auto WritePipe(Win32::HANDLE pipe, const std::vector<std::byte>& data) -> void
    {
        auto bytesWritten = Win32::DWORD{};
        auto success = Win32::WriteFile(
            pipe,                  // pipe handle 
            data.data(),             // message 
            static_cast<Win32::DWORD>(data.size()),              // message length 
            &bytesWritten,             // bytes written 
            nullptr                 // not overlapped 
        );                  
        if (not success)
            throw Win32Error{Win32::GetLastError(), "WriteFile() failed."};
    }

    auto WriteWithHeader(Win32::HANDLE pipe, const std::vector<std::byte>& data) -> void
    {
        auto dataWithHeader = std::vector<std::byte>(sizeof(Header) + data.size());
        auto header = new (dataWithHeader.data()) Header{ .Type = MessageType::TypeB, .Subtype = Subtype::TypeA };
        dataWithHeader.insert(dataWithHeader.begin() + sizeof(Header), data.begin(), data.end());
        WritePipe(pipe, dataWithHeader);
    }

    template<bool VUseK32>
    void PrintProcessPath(Win32::HANDLE hProcess)
    {
        auto stringBuffer = std::string(2048, '\0');
        if constexpr (VUseK32)
        {
            if (not Win32::K32GetProcessImageFileNameA(hProcess, stringBuffer.data(), static_cast<Win32::DWORD>(stringBuffer.size())))
            {
                std::println("K32GetProcessImageFileNameA() failed {}", Win32::GetLastError());
                return;
            }
            stringBuffer = stringBuffer.c_str();
        }
        else
        {
            auto size = static_cast<Win32::DWORD>(stringBuffer.size());
            if (not Win32::QueryFullProcessImageNameA(hProcess, 0, stringBuffer.data(), &size))
            {
                std::println("QueryFullProcessImageNameA() failed {}", Win32::GetLastError());
                return;
            }
            stringBuffer.resize(size);
        }
        std::println("Client path is {}", stringBuffer);
        auto p = std::filesystem::path(stringBuffer);
        std::println("Does this path exist: {}", std::filesystem::exists(p));
    }

    void PrintClientId(Win32::HANDLE serverPipe)
    {
        auto clientProcessId = unsigned long{};
        if (not Win32::GetNamedPipeClientProcessId(serverPipe, &clientProcessId))
        {
            std::println("GetNamedPipeClientProcessId() failed: {}", Win32::GetLastError());
            return;
        }
        std::println("Connecting client process ID is {}", clientProcessId);

        auto hProcess = UniqueHandle{Win32::OpenProcess(Win32::ProcessQueryLimitedInformation, false, clientProcessId)};
        if (not hProcess)
        {
            std::println("OpenProcess() failed: {}", Win32::GetLastError());
            return;
        }

        PrintProcessPath<true>(hProcess.get());
        PrintProcessPath<false>(hProcess.get());
        PrintProcessPath<false>(Win32::GetCurrentProcess());
    }
}

auto main() -> int
try
{
    auto serverPipe = PipeOperations::OpenServerPipe();

    auto clientPipe = 
        [&serverPipe] -> UniqueHandle
        {
            auto serverConnected = Overlapped{};
            auto connStatus = Win32::ConnectNamedPipe(serverPipe.get(), &serverConnected);
            if (auto lastError = GetLastError(); lastError != Win32::ErrorCodes::IoPending)
                throw Win32Error{ lastError, "ConnectNamedPipe() failed" };

            auto clientPipe = PipeOperations::OpenClientPipe();
            if (serverConnected.Wait(Win32::Infinite))
                std::println("Connection wait was successful.");
		    return clientPipe;
        }();
    
    PipeOperations::PrintClientId(serverPipe.get());

    auto msg = std::string{"Hello, world!"};
    auto data = msg
        | std::ranges::views::transform([](char c) { return static_cast<std::byte>(c); })
        | std::ranges::to<std::vector<std::byte>>();
    if constexpr (false)
    {
        PipeOperations::WritePipe(serverPipe.get(), data);
        auto readData = PipeOperations::ReadPipe(clientPipe.get());
        auto readString = std::string{ reinterpret_cast<char*>(readData.data()), readData.size() };
        std::println("Read back {}", readString);
    }
    else
    {
        PipeOperations::WriteWithHeader(serverPipe.get(), data);
        auto readOperation = PipeOperations::ReadWithHeader(clientPipe.get());
        auto readString = std::string{ reinterpret_cast<char*>(readOperation.second.data()), readOperation.second.size() };
        std::println(
R"(Read message:
 -> Header type {}
 -> subtype {}
 -> data: {})", 
            static_cast<int>(readOperation.first.Type), 
            static_cast<int>(readOperation.first.Subtype), 
            readString
        );
    }

    return 0;
}
catch (const std::exception& ex)
{
    std::println("{}", ex.what());
    return 1;
}
