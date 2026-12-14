export module PipeProtocol:Util.SaturatingArithmetic;
import std;
import :Concepts;

namespace Util::Detail
{
	template<typename T>
	concept SaturatingInteger = std::integral<T>
		and not Concepts::OneOf<T, bool, char, wchar_t, char8_t, char16_t, char32_t>;
}

export namespace Util
{
	template<Detail::SaturatingInteger T>
	constexpr auto SaturatingAdd(T x, T y) noexcept -> T
	{
		constexpr auto minimum = std::numeric_limits<T>::min();
		constexpr auto maximum = std::numeric_limits<T>::max();
		if constexpr (std::is_unsigned_v<T>)
		{
			if (x > maximum - y)
				return maximum;
		}
		else
		{
			if (y > 0 and x > maximum - y)
				return maximum;
			if (y < 0 and x < minimum - y)
				return minimum;
		}
		return static_cast<T>(x + y);
	}

	template<Detail::SaturatingInteger T>
	constexpr auto SaturatingSubtract(T x, T y) noexcept -> T
	{
		constexpr auto minimum = std::numeric_limits<T>::min();
		constexpr auto maximum = std::numeric_limits<T>::max();
		if constexpr (std::is_unsigned_v<T>)
		{
			if (x < y)
				return minimum;
		}
		else
		{
			if (y > 0 and x < minimum + y)
				return minimum;
			if (y < 0 and x > maximum + y)
				return maximum;
		}
		return static_cast<T>(x - y);
	}

	template<Detail::SaturatingInteger T>
	constexpr auto SaturatingMultiply(T x, T y) noexcept -> T
	{
		constexpr auto minimum = std::numeric_limits<T>::min();
		constexpr auto maximum = std::numeric_limits<T>::max();
		if constexpr (std::is_unsigned_v<T>)
		{
			if (y != 0 and x > maximum / y)
				return maximum;
		}
		else
		{
			if (x > 0)
			{
				if (y > 0 and x > maximum / y)
					return maximum;
				if (y < 0 and y < minimum / x)
					return minimum;
			}
			else if (x < 0)
			{
				if (y > 0 and x < minimum / y)
					return minimum;
				if (y < 0 and x < maximum / y)
					return maximum;
			}
		}
		return static_cast<T>(x * y);
	}

	// As in C++26, the divisor must be nonzero.
	template<Detail::SaturatingInteger T>
	constexpr auto SaturatingDivide(T x, T y) noexcept -> T
	{
		if constexpr (std::is_signed_v<T>)
		{
			if (x == std::numeric_limits<T>::min() and y == -1)
				return std::numeric_limits<T>::max();
		}
		return static_cast<T>(x / y);
	}

	template<Detail::SaturatingInteger R, Detail::SaturatingInteger T>
	constexpr auto SaturatingCast(T value) noexcept -> R
	{
		constexpr auto minimum = std::numeric_limits<R>::min();
		constexpr auto maximum = std::numeric_limits<R>::max();
		if (std::cmp_less(value, minimum))
			return minimum;
		if (std::cmp_greater(value, maximum))
			return maximum;
		return static_cast<R>(value);
	}
}
