export module PipeProtocol:Util.Math;
import std;

export namespace Math
{
	auto RoundUpToMultiple(std::integral auto value, std::integral auto multiple) -> decltype(value)
	{
		if (multiple == 0)
			return value;
		auto remainder = value % multiple;
		if (remainder == 0)
			return value;
		return value + multiple - remainder;
	}
}