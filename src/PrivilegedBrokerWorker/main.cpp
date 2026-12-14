import PrivilegedBrokerWorker;

auto wmain(const int argumentCount, wchar_t* arguments[]) -> int
{
	return PrivilegedBrokerWorker::RunApplication(argumentCount, arguments);
}
