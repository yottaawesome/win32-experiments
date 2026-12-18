export module PipeProtocol:Concepts;
import std;

namespace Concepts
{
	template<typename T>
	struct FalseType : std::false_type
	{
		constexpr operator bool() const noexcept { return false; }
	};

	template<typename T>
	concept Fundamental = std::is_fundamental_v<T>;

	template<typename T>
	concept StdString = std::same_as<std::remove_cvref_t<T>, std::string> or std::same_as<std::remove_cvref_t<T>, std::wstring>;

	// Beware: matches void and nullptr_t!
	template<typename T>
	concept FundamentalOrStdString = Fundamental<T> or StdString<T>;

	template <typename T>
	concept Arithmetic = std::is_arithmetic_v<T>;

	template<typename T>
	concept ArithmeticOrStdString = Arithmetic<T> or StdString<T>;

	template<typename T, typename...U>
	concept ConvertibleTo = (std::convertible_to<T, U> or ...);

	template<typename T, typename U>
	concept ExplicitConvertible = requires(T a) {
		{ static_cast<U>(a) } -> std::same_as<U>;
	};

	template<typename T, typename U>
	concept AnyConvertible = ConvertibleTo<T, U> or ExplicitConvertible<T, U>;

	template<typename T>
	concept Formattable = requires(T a) {
		{ a.ToString() } -> ConvertibleTo<std::string, std::wstring>;
	};

	template<class T>
	struct IsDuration : std::false_type {};

	template<class Rep, class Period>
	struct IsDuration<std::chrono::duration<Rep, Period>> : std::true_type {};

	template<typename T>
	constexpr bool IsDurationV = IsDuration<T>::value;

	template<typename T>
	concept Duration = IsDurationV<std::remove_cvref_t<T>>;

	template<typename T, typename...TArgs>
	concept OneOf = (std::same_as< std::remove_cvref_t<T>, std::remove_cvref_t<TArgs>> or ...);

	template<auto V, auto...VArgs>
	concept OneOfValue = ((V == VArgs) or ...);
}

export namespace std
{
	template<Concepts::Formattable TPrintable>
	struct formatter<TPrintable, char> : formatter<char, char>
	{
		template <class TContext>
		auto format(const TPrintable& n, TContext&& ctx) const
		{
			return format_to(ctx.out(), "{}", n.ToString());
		}
	};

	template<Concepts::Formattable TPrintable>
	struct formatter<TPrintable, wchar_t> : formatter<wchar_t, wchar_t>
	{
		template <class TContext>
		auto format(const TPrintable& n, TContext&& ctx) const
		{
			return format_to(ctx.out(), L"{}", n.ToString());
		}
	};
}
