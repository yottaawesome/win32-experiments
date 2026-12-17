import PipeProtocol;
import std;
import Win32;

auto wWinMain(Win32::HINSTANCE, Win32::HINSTANCE, Win32::LPWSTR, int) -> int
try
{
	return MainApp::PipeProtocolApp{}.Run();
}
catch (const std::exception& e)
{
	return -1;
}