export module PipeProtocol:WindowLayout.Types;
import std;
import :WindowLayout.Common;

export namespace WindowLayout
{
	enum class GridTrackSizing
	{
		Auto,
		Dip,
		Star
	};

	struct GridTrack
	{
		[[nodiscard]]
		static constexpr auto Auto() noexcept -> GridTrack
		{
			return { .Sizing = GridTrackSizing::Auto, .Value = 0 };
		}

		[[nodiscard]]
		static constexpr auto Dip(std::int32_t size) noexcept -> GridTrack
		{
			return { .Sizing = GridTrackSizing::Dip, .Value = size };
		}

		[[nodiscard]]
		static constexpr auto Star(std::int32_t weight = 1) noexcept -> GridTrack
		{
			return { .Sizing = GridTrackSizing::Star, .Value = weight };
		}

		GridTrackSizing Sizing = GridTrackSizing::Star;
		std::int32_t Value = 1;
	};

	using GridRow = GridTrack;

	enum class VerticalAlignment
	{
		Stretch,
		Top,
		Center,
		Bottom
	};

	enum class GridRowSizing
	{
		Equal,
		Content
	};

	struct GridItemOptions
	{
		// Non-stretched axes keep the current outer size, even if it exceeds the cell.
		HorizontalAlignment Horizontal = HorizontalAlignment::Stretch;
		VerticalAlignment Vertical = VerticalAlignment::Stretch;
	};
}
