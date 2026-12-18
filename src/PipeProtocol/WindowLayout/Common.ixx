export module PipeProtocol:WindowLayout.Common;
import std;
import Win32;
import :Dpi;
import :Error;

export namespace WindowLayout
{
	enum class HorizontalAlignment
	{
		Stretch,
		Left,
		Center,
		Right
	};

	struct Margins
	{
		std::int32_t Left = 0;
		std::int32_t Top = 0;
		std::int32_t Right = 0;
		std::int32_t Bottom = 0;
	};

	enum class LayoutLengthUnit
	{
		Pixel,
		Dip,
		Percent
	};

	struct LayoutLength
	{
		[[nodiscard]]
		static constexpr auto Pixel(std::int32_t value) noexcept -> LayoutLength
		{
			return { .Unit = LayoutLengthUnit::Pixel, .Value = value };
		}

		[[nodiscard]]
		static constexpr auto Dip(std::int32_t value) noexcept -> LayoutLength
		{
			return { .Unit = LayoutLengthUnit::Dip, .Value = value };
		}

		[[nodiscard]]
		static constexpr auto Percent(std::int32_t value) noexcept -> LayoutLength
		{
			return { .Unit = LayoutLengthUnit::Percent, .Value = value };
		}

		LayoutLengthUnit Unit = LayoutLengthUnit::Pixel;
		std::int32_t Value = 0;
	};

	struct LayoutRegion
	{
		LayoutLength X = LayoutLength::Pixel(0);
		LayoutLength Y = LayoutLength::Pixel(0);
		LayoutLength Width = LayoutLength::Percent(100);
		LayoutLength Height = LayoutLength::Percent(100);
	};

	namespace Bounds
	{
		struct ClientType {};
		struct OuterType {};

		constexpr auto Client = ClientType{};
		constexpr auto Outer = OuterType{};

		template<typename T>
		concept IsBounds = 
			[]<typename TType = std::remove_cvref_t<T>> consteval -> bool
			{
				static_assert(std::same_as<TType, ClientType> or std::same_as<TType, OuterType>, "Unknown layout bounds");
				return true;
			}();
	}

	[[nodiscard]]
	auto MapBounds(Win32::RECT rect, Win32::HWND from, Win32::HWND to) -> Win32::RECT
	{
		// MapWindowPoints can return zero on success when no translation is needed, so clear
		// the thread's last-error value first. Do not remove this SetLastError call.
		Win32::SetLastError(0);
		if (Win32::MapWindowPoints(from, to, reinterpret_cast<Win32::POINT*>(&rect), 2) == 0)
			if (auto lastError = Win32::GetLastError(); lastError != 0)
				throw Error::Win32Error{ lastError, "Failed to map layout bounds" };
		return rect;
	}

	[[nodiscard]]
	auto GetBounds(Win32::HWND window, Bounds::IsBounds auto bounds, Win32::HWND parent) -> Win32::RECT
	{
		auto rect = Win32::RECT{};
		auto coordinateWindow = Win32::HWND{};

		if constexpr (std::same_as<decltype(bounds), Bounds::ClientType>)
		{
			if (not Win32::GetClientRect(window, &rect))
				throw Error::Win32Error{ Win32::GetLastError(), "Failed to retrieve layout client bounds" };
			coordinateWindow = window;
		}
		else
		{
			if (not Win32::GetWindowRect(window, &rect))
				throw Error::Win32Error{ Win32::GetLastError(), "Failed to retrieve layout window bounds" };
			coordinateWindow = Win32::GetParent(window);
		}

		return MapBounds(rect, coordinateWindow, parent);
	}

	[[nodiscard]]
	auto ClampSize(std::int64_t value) noexcept -> std::int64_t
	{
		return std::clamp<std::int64_t>(value, 0, std::numeric_limits<int>::max());
	}

	[[nodiscard]]
	auto ClampPosition(std::int64_t value) noexcept -> int
	{
		return static_cast<int>(std::clamp<std::int64_t>(
			value, std::numeric_limits<int>::min(), std::numeric_limits<int>::max()));
	}

	[[nodiscard]]
	constexpr auto UsesDip(LayoutRegion region) noexcept -> bool
	{
		return region.X.Unit == LayoutLengthUnit::Dip
			or region.Y.Unit == LayoutLengthUnit::Dip
			or region.Width.Unit == LayoutLengthUnit::Dip
			or region.Height.Unit == LayoutLengthUnit::Dip;
	}

	constexpr void ValidateLayoutRegion(LayoutRegion region)
	{
		auto validateLength = [](LayoutLength length)
			{
				if (length.Unit < LayoutLengthUnit::Pixel or length.Unit > LayoutLengthUnit::Percent)
					throw Error::RuntimeError{ "Invalid layout region length unit" };
				if (length.Value < 0)
					throw Error::RuntimeError{ "Layout region lengths must be non-negative" };
				if (length.Unit == LayoutLengthUnit::Percent and length.Value > 100)
					throw Error::RuntimeError{ "Layout region percentages must not exceed 100" };
			};
		validateLength(region.X);
		validateLength(region.Y);
		validateLength(region.Width);
		validateLength(region.Height);

		if (region.X.Unit == LayoutLengthUnit::Percent
			and region.Width.Unit == LayoutLengthUnit::Percent
			and region.X.Value > 100 - region.Width.Value)
			throw Error::RuntimeError{ "Layout region horizontal percentages exceed the reference bounds" };
		if (region.Y.Unit == LayoutLengthUnit::Percent
			and region.Height.Unit == LayoutLengthUnit::Percent
			and region.Y.Value > 100 - region.Height.Value)
			throw Error::RuntimeError{ "Layout region vertical percentages exceed the reference bounds" };
	}

	[[nodiscard]]
	auto ResolveRegion(Win32::RECT referenceRect, LayoutRegion region, unsigned dpi = 96) -> Win32::RECT
	{
		ValidateLayoutRegion(region);

		auto resolveLength = [dpi](LayoutLength length, std::int64_t extent)
			{
				switch (length.Unit)
				{
					case LayoutLengthUnit::Pixel:
						return static_cast<std::int64_t>(length.Value);
					case LayoutLengthUnit::Dip:
						return static_cast<std::int64_t>(Dpi::ToPixels(length.Value, dpi));
					case LayoutLengthUnit::Percent:
						return extent * length.Value / 100;
				}
				std::unreachable();
			};
		auto resolveAxis =
			[&](std::int64_t extent, LayoutLength start, LayoutLength size)
			{
				auto startOffset = resolveLength(start, extent);
				auto endOffset =
					start.Unit == LayoutLengthUnit::Percent and size.Unit == LayoutLengthUnit::Percent
					? extent * (start.Value + size.Value) / 100
					: startOffset + resolveLength(size, extent);
				startOffset = std::clamp<std::int64_t>(startOffset, 0, extent);
				endOffset = std::clamp<std::int64_t>(endOffset, startOffset, extent);
				return std::pair{ startOffset, endOffset };
			};

		auto referenceWidth = ClampSize(
			static_cast<std::int64_t>(referenceRect.right) - referenceRect.left);
		auto referenceHeight = ClampSize(
			static_cast<std::int64_t>(referenceRect.bottom) - referenceRect.top);
		auto [left, right] = resolveAxis(referenceWidth, region.X, region.Width);
		auto [top, bottom] = resolveAxis(referenceHeight, region.Y, region.Height);
		return {
			.left = ClampPosition(static_cast<std::int64_t>(referenceRect.left) + left),
			.top = ClampPosition(static_cast<std::int64_t>(referenceRect.top) + top),
			.right = ClampPosition(static_cast<std::int64_t>(referenceRect.left) + right),
			.bottom = ClampPosition(static_cast<std::int64_t>(referenceRect.top) + bottom)
		};
	}
}