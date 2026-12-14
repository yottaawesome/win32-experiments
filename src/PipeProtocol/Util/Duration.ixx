export module PipeProtocol:Util.Duration;
import std;
import :Concepts;
import :Error;

namespace Util::Detail
{
	template<Concepts::Duration TFrom, Concepts::Duration TTo>
	constexpr auto FloatingDurationCastCount(const TFrom& from)
		-> std::optional<std::common_type_t<typename TFrom::rep, typename TTo::rep, std::intmax_t>>
	{
		using Common = std::common_type_t<typename TFrom::rep, typename TTo::rep, std::intmax_t>;
		using Scale = std::ratio_divide<typename TFrom::period, typename TTo::period>;
		auto value = static_cast<Common>(from.count());
		if (not std::isfinite(value))
			return std::nullopt;

		// Preserve duration_cast's multiply-before-divide order, including intermediate overflow.
		if constexpr (Scale::num != 1)
		{
			auto numerator = static_cast<Common>(Scale::num);
			if (std::abs(value) > std::numeric_limits<Common>::max() / numerator)
				return std::nullopt;
			value *= numerator;
			if (not std::isfinite(value))
				return std::nullopt;
		}
		if constexpr (Scale::den != 1)
			value /= static_cast<Common>(Scale::den);
		return value;
	}
}

export namespace Util
{
	// Cast from the first duration to the second's type; the second's value is ignored.
	// Non-finite counts and floating-point underflow to zero also count as overflow.
	constexpr auto DurationCastWillOverflow(
		Concepts::Duration auto&& from,
		Concepts::Duration auto&& to
	) -> bool
	{
		using From = std::remove_cvref_t<decltype(from)>;
		using To = std::remove_cvref_t<decltype(to)>;
		using ToRep = typename To::rep;
		using Common = std::common_type_t<typename From::rep, ToRep, std::intmax_t>;
		using Scale = std::ratio_divide<typename From::period, typename To::period>;

		if constexpr (std::is_integral_v<Common>)
		{
			if constexpr (std::is_signed_v<typename From::rep> and not std::is_signed_v<Common>)
			{
				if (from.count() < 0)
					return true;
			}
			auto value = static_cast<Common>(from.count());
			if constexpr (Scale::num != 1)
			{
				constexpr auto numerator = static_cast<Common>(Scale::num);
				if (value < std::numeric_limits<Common>::lowest() / numerator
					or value > std::numeric_limits<Common>::max() / numerator)
					return true;
				value *= numerator;
			}
			if constexpr (Scale::den != 1)
				value /= static_cast<Common>(Scale::den);
			if constexpr (not std::is_signed_v<Common> and std::is_signed_v<ToRep>)
				return value > static_cast<Common>(std::numeric_limits<ToRep>::max());
			else
				return value < static_cast<Common>(std::numeric_limits<ToRep>::lowest())
					or value > static_cast<Common>(std::numeric_limits<ToRep>::max());
		}
		else
		{
			auto value = Detail::FloatingDurationCastCount<From, To>(from);
			if (not value)
				return true;
			if constexpr (std::is_integral_v<ToRep>)
			{
				// An integer maximum can round up in Common; use its exact exclusive bound.
				auto upper = std::ldexp(Common{ 1 }, std::numeric_limits<ToRep>::digits);
				auto lower = std::is_signed_v<ToRep> ? -upper : Common{ 0 };
				auto truncated = std::trunc(*value);
				return truncated < lower or truncated >= upper;
			}
			else
			{
				if (*value < static_cast<Common>(std::numeric_limits<ToRep>::lowest())
					or *value > static_cast<Common>(std::numeric_limits<ToRep>::max()))
					return true;
				return from.count() != 0 and static_cast<ToRep>(*value) == 0;
			}
		}
	}

	// Check only discarded fractional ticks, not range errors or floating-point rounding.
	constexpr auto DurationCastWillTruncate(
		Concepts::Duration auto&& from,
		Concepts::Duration auto&& to
	) -> bool
	{
		using From = std::remove_cvref_t<decltype(from)>;
		using To = std::remove_cvref_t<decltype(to)>;
		if constexpr (not std::is_integral_v<typename To::rep>)
			return false;
		else if constexpr (std::is_integral_v<typename From::rep>)
		{
			using Scale = std::ratio_divide<typename From::period, typename To::period>;
			return from.count() % Scale::den != 0;
		}
		else
		{
			auto value = Detail::FloatingDurationCastCount<From, To>(from);
			return value and (*value != std::trunc(*value) or (*value == 0 and from.count() != 0));
		}
	}

	constexpr auto DurationCastWillOverflowOrTruncate(
		Concepts::Duration auto&& from,
		Concepts::Duration auto&& to
	) -> bool
	{
		return DurationCastWillOverflow(from, to) or DurationCastWillTruncate(from, to);
	}

	struct DurationCount
	{
		std::uintmax_t Count = 0;
		bool HasFraction = false;
	};

	// Check the full duration against an inclusive maximum before truncating it to whole ticks.
	template<typename TPeriod>
	auto CheckedDurationCount(
		Concepts::Duration auto&& time,
		std::uintmax_t maximum,
		std::string_view name
	) -> DurationCount
	{
		auto reject = [name]
		{
			throw Error::RuntimeError{ std::format("{} must be finite, non-negative, and within the supported range", name) };
		};
		if (not (time.count() >= 0))
			reject();

		using Duration = std::remove_cvref_t<decltype(time)>;
		if constexpr (std::is_integral_v<typename Duration::rep>)
		{
			using Scale = std::ratio_divide<typename Duration::period, TPeriod>;
			constexpr auto numerator = static_cast<std::uintmax_t>(Scale::num);
			constexpr auto denominator = static_cast<std::uintmax_t>(Scale::den);
			auto value = static_cast<std::uintmax_t>(time.count());
			auto quotient = value / denominator;
			if (quotient > maximum / numerator)
				reject();
			auto count = quotient * numerator;
			auto remainder = value % denominator;
			auto fraction = std::uintmax_t{};
			auto residual = std::uintmax_t{};
			if (remainder <= std::numeric_limits<std::uintmax_t>::max() / numerator)
			{
				auto scaled = remainder * numerator;
				fraction = scaled / denominator;
				residual = scaled % denominator;
			}
			else
			{
				// Divide the fractional product a bit at a time so its intermediate value cannot overflow.
				for (auto bit = std::bit_width(numerator); bit > 0; --bit)
				{
					fraction *= 2;
					residual *= 2;
					if (residual >= denominator)
					{
						residual -= denominator;
						++fraction;
					}
					if ((numerator >> (bit - 1)) bitand 1)
					{
						residual += remainder;
						if (residual >= denominator)
						{
							residual -= denominator;
							++fraction;
						}
					}
				}
			}
			if (fraction > maximum - count)
				reject();
			count += fraction;
			if (count == maximum and residual != 0)
				reject();
			return { count, residual != 0 };
		}
		else
		{
			auto value = std::chrono::duration<long double, TPeriod>{ time }.count();
			// Check the representation's exclusive upper bound before converting a floating-point count to an integer.
			if (not std::isfinite(value) or value >= std::ldexp(1.0L, std::numeric_limits<std::uintmax_t>::digits))
				reject();
			auto count = static_cast<std::uintmax_t>(value);
			auto hasFraction = value != static_cast<long double>(count) or (value == 0 and time.count() != 0);
			if (count > maximum or (count == maximum and hasFraction))
				reject();
			return { count, hasFraction };
		}
	}
}
