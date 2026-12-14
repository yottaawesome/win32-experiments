import PipeProtocol;
import std;
import Win32;

auto wWinMain(Win32::HINSTANCE, Win32::HINSTANCE, Win32::LPWSTR, int) -> int
{
	auto app = MainApp::PipeProtocolApp{};
    return app.Run();
}
