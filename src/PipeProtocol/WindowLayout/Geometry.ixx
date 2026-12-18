export module PipeProtocol:WindowLayout.Geometry;
import std;
import :Dpi;
import :WindowLayout.Common;
import :WindowLayout.Types;

export namespace WindowLayout::Geometry
{
	struct Size
	{
		std::int64_t Width = 0;
		std::int64_t Height = 0;
	};

	struct Rect
	{
		std::int64_t X = 0;
		std::int64_t Y = 0;
		std::int64_t Width = 0;
		std::int64_t Height = 0;
	};

	struct AxisItem
	{
		std::int32_t Start = 0;
		std::int32_t Span = 1;
		std::int64_t PreferredSize = 0;
	};

	[[nodiscard]]
	auto CalculateTracks(
		const std::vector<GridTrack>& configuredTracks,
		std::int32_t trackCount,
		bool autoSizeByDefault,
		std::int64_t availableSize,
		const std::vector<std::int32_t>& gaps,
		const std::vector<AxisItem>& items,
		unsigned dpi
	) -> std::vector<std::int64_t>
	{
		auto tracks = configuredTracks;
		if (tracks.empty())
		{
			auto defaultTrack = autoSizeByDefault ? GridTrack::Auto() : GridTrack::Star();
			tracks.assign(static_cast<std::size_t>(trackCount), defaultTrack);
		}

		auto sizes = std::vector<std::int64_t>(static_cast<std::size_t>(trackCount));
		for (auto track = std::int32_t{}; track < trackCount; ++track)
			if (tracks[track].Sizing == GridTrackSizing::Dip)
				sizes[track] = ClampSize(Dpi::ToPixels(tracks[track].Value, dpi));

		for (const auto& item : items)
			if (item.Span == 1 and tracks[item.Start].Sizing == GridTrackSizing::Auto)
				sizes[item.Start] = std::max(sizes[item.Start], item.PreferredSize);

		auto usedSize = std::int64_t{};
		auto totalWeight = std::int64_t{};
		for (auto track = std::int32_t{}; track < trackCount; ++track)
		{
			if (tracks[track].Sizing == GridTrackSizing::Star)
				totalWeight += tracks[track].Value;
			else
				usedSize += sizes[track];
		}

		auto remainingSize = std::max<std::int64_t>(0, availableSize - usedSize);
		auto remainingWeight = totalWeight;
		for (auto track = std::int32_t{}; track < trackCount; ++track)
		{
			if (tracks[track].Sizing != GridTrackSizing::Star)
				continue;
			auto size = remainingWeight == tracks[track].Value
				? remainingSize
				: remainingSize * tracks[track].Value / remainingWeight;
			sizes[track] = size;
			remainingSize -= size;
			remainingWeight -= tracks[track].Value;
		}

		// Spanning content may enlarge auto tracks, but never fixed or star tracks.
		for (const auto& item : items)
		{
			if (item.Span == 1)
				continue;

			auto spanSize = std::int64_t{};
			for (auto gap = item.Start; gap < item.Start + item.Span - 1; ++gap)
				spanSize += gaps[gap];
			auto autoTrackCount = std::int32_t{};
			for (auto track = item.Start; track < item.Start + item.Span; ++track)
			{
				spanSize += sizes[track];
				if (tracks[track].Sizing == GridTrackSizing::Auto)
					++autoTrackCount;
			}
			auto deficit = item.PreferredSize - spanSize;
			if (deficit <= 0 or autoTrackCount == 0)
				continue;

			auto autoTrackIndex = std::int32_t{};
			for (auto track = item.Start; track < item.Start + item.Span; ++track)
			{
				if (tracks[track].Sizing != GridTrackSizing::Auto)
					continue;
				auto previous = deficit * autoTrackIndex / autoTrackCount;
				auto next = deficit * (autoTrackIndex + 1) / autoTrackCount;
				sizes[track] += next - previous;
				++autoTrackIndex;
			}
		}
		return sizes;
	}

	[[nodiscard]]
	auto CalculateUniformTracks(
		std::int32_t trackCount,
		std::int64_t availableSize,
		const std::vector<std::int32_t>& gaps
	) -> std::vector<std::int64_t>
	{
		auto trackSpace = std::max<std::int64_t>(
			0, availableSize - std::accumulate(gaps.begin(), gaps.end(), std::int64_t{}));
		auto sizes = std::vector<std::int64_t>(static_cast<std::size_t>(trackCount));
		for (auto track = std::int32_t{}; track < trackCount; ++track)
		{
			auto start = trackSpace * track / trackCount;
			auto end = trackSpace * (track + 1) / trackCount;
			sizes[track] = end - start;
		}
		return sizes;
	}

	[[nodiscard]]
	auto CalculateOffsets(
		const std::vector<std::int64_t>& sizes,
		const std::vector<std::int32_t>& gaps
	) -> std::vector<std::int64_t>
	{
		auto offsets = std::vector<std::int64_t>(sizes.size());
		for (auto index = std::size_t{ 1 }; index < sizes.size(); ++index)
			offsets[index] = offsets[index - 1] + sizes[index - 1] + gaps[index - 1];
		return offsets;
	}

	[[nodiscard]]
	auto CalculateSpanSize(
		const std::vector<std::int64_t>& sizes,
		const std::vector<std::int32_t>& gaps,
		std::int32_t start,
		std::int32_t span
	) -> std::int64_t
	{
		auto size = std::int64_t{};
		for (auto track = start; track < start + span; ++track)
			size += sizes[track];
		for (auto gap = start; gap < start + span - 1; ++gap)
			size += gaps[gap];
		return ClampSize(size);
	}

	[[nodiscard]]
	auto Align(Rect cell, Size preferredSize, GridItemOptions options) -> Rect
	{
		auto result = cell;
		if (options.Horizontal != HorizontalAlignment::Stretch)
			result.Width = ClampSize(preferredSize.Width);
		if (options.Vertical != VerticalAlignment::Stretch)
			result.Height = ClampSize(preferredSize.Height);

		if (options.Horizontal == HorizontalAlignment::Center)
			result.X += (cell.Width - result.Width) / 2;
		else if (options.Horizontal == HorizontalAlignment::Right)
			result.X += cell.Width - result.Width;
		if (options.Vertical == VerticalAlignment::Center)
			result.Y += (cell.Height - result.Height) / 2;
		else if (options.Vertical == VerticalAlignment::Bottom)
			result.Y += cell.Height - result.Height;
		return result;
	}
}
