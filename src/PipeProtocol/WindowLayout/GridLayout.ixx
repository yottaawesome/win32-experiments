export module PipeProtocol:WindowLayout.GridLayout;
import std;
import Win32;
import :Dpi;
import :Error;
import :WindowLayout.Common;
import :WindowLayout.Geometry;
import :WindowLayout.Types;

export namespace WindowLayout
{
	// Equal-sized cells by default; added controls stretch to fill their cells.
	// GridLayout{ referenceHwnd, Bounds::Client }
	//     .Rows({ GridTrack::Auto(), GridTrack::Dip(32), GridTrack::Star() })
	//     .Columns({ GridTrack::Dip(120), GridTrack::Star(2), GridTrack::Star() })
	//     .RowGapDip(8).ColumnGapDip(8)
	//     .PaddingDip({ .Left = 12, .Top = 24, .Right = 12, .Bottom = 12 })
	//     .Add(firstHwnd, 0, 0).Add(secondHwnd, 1, 0, 1, 2).Apply();
	// Handles are borrowed, and the reference need not be a control's parent.
	// For group boxes, reserve caption space with top padding.
	template<typename TLayoutBounds = Bounds::ClientType>
	class GridLayout
	{
	public:
		GridLayout(Win32::HWND referenceWindow, TLayoutBounds bounds)
			: m_referenceWindow{ referenceWindow }, m_bounds{ bounds }
		{}

		// Snapshots referenceRect in coordinateWindow's client coordinates; null means screen coordinates.
		GridLayout(Win32::HWND coordinateWindow, Win32::RECT referenceRect)
			: m_referenceWindow{ coordinateWindow }, m_referenceRect{ referenceRect }
		{}

		// Restricts the layout to a region resolved from the current reference bounds on every Apply().
		auto Region(LayoutRegion region) -> GridLayout&
		{
			ValidateLayoutRegion(region);
			m_region = region;
			return *this;
		}

		// Defaults to one row and column. Counts must be positive; configure before Add().
		auto Rows(std::int32_t count) -> GridLayout&
		{
			if (count <= 0)
				throw Error::RuntimeError{ "Grid row count must be positive" };
			if (count != m_rows)
				m_rowGaps.clear();
			m_rows = count;
			m_rowDefinitions.clear();
			return *this;
		}

		auto Rows(std::initializer_list<GridTrack> rows) -> GridLayout&
		{
			if (rows.size() == 0)
				throw Error::RuntimeError{ "Grid row definitions must not be empty" };
			if (rows.size() > static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max()))
				throw Error::RuntimeError{ "Grid row count is too large" };
			if (std::ranges::any_of(rows, [](GridTrack track) { return not IsValidTrack(track); }))
				throw Error::RuntimeError{ "Invalid grid row definition" };
			if (rows.size() != static_cast<std::size_t>(m_rows))
				m_rowGaps.clear();
			m_rows = static_cast<std::int32_t>(rows.size());
			m_rowDefinitions.assign(rows);
			return *this;
		}

		auto Columns(std::int32_t count) -> GridLayout&
		{
			if (count <= 0)
				throw Error::RuntimeError{ "Grid column count must be positive" };
			if (count != m_columns)
				m_columnGaps.clear();
			m_columns = count;
			m_columnDefinitions.clear();
			return *this;
		}

		auto Columns(std::initializer_list<GridTrack> columns) -> GridLayout&
		{
			if (columns.size() == 0)
				throw Error::RuntimeError{ "Grid column definitions must not be empty" };
			if (columns.size() > static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max()))
				throw Error::RuntimeError{ "Grid column count is too large" };
			if (std::ranges::any_of(columns, [](GridTrack track) { return not IsValidTrack(track); }))
				throw Error::RuntimeError{ "Invalid grid column definition" };
			if (columns.size() != static_cast<std::size_t>(m_columns))
				m_columnGaps.clear();
			m_columns = static_cast<std::int32_t>(columns.size());
			m_columnDefinitions.assign(columns);
			return *this;
		}

		// Padding and gaps are non-negative pixel values.
		auto Padding(Margins padding) -> GridLayout&
		{
			if (padding.Left < 0 or padding.Top < 0 or padding.Right < 0 or padding.Bottom < 0)
				throw Error::RuntimeError{ "Grid padding must be non-negative" };
			m_padding = padding;
			m_paddingIsDip = false;
			return *this;
		}

		auto PaddingDip(Margins padding) -> GridLayout&
		{
			if (padding.Left < 0 or padding.Top < 0 or padding.Right < 0 or padding.Bottom < 0)
				throw Error::RuntimeError{ "Grid DIP padding must be non-negative" };
			m_padding = padding;
			m_paddingIsDip = true;
			return *this;
		}

		auto RowGap(std::int32_t gap) -> GridLayout&
		{
			if (gap < 0)
				throw Error::RuntimeError{ "Grid row gap must be non-negative" };
			m_rowGap = gap;
			m_rowGapIsDip = false;
			m_rowGaps.clear();
			return *this;
		}

		auto RowGapDip(std::int32_t gap) -> GridLayout&
		{
			if (gap < 0)
				throw Error::RuntimeError{ "Grid DIP row gap must be non-negative" };
			m_rowGap = gap;
			m_rowGapIsDip = true;
			m_rowGaps.clear();
			return *this;
		}

		auto RowGaps(std::initializer_list<std::int32_t> gaps) -> GridLayout&
		{
			ValidateGaps(gaps, m_rows, "Grid row gaps must match the configured row boundaries");
			m_rowGaps.assign(gaps);
			m_rowGapIsDip = false;
			return *this;
		}

		auto RowGapsDip(std::initializer_list<std::int32_t> gaps) -> GridLayout&
		{
			ValidateGaps(gaps, m_rows, "Grid DIP row gaps must match the configured row boundaries");
			m_rowGaps.assign(gaps);
			m_rowGapIsDip = true;
			return *this;
		}

		// Content-sized rows use the maximum current outer height of their controls.
		// They overflow vertically rather than shrinking when the content is too tall.
		auto RowSizing(GridRowSizing sizing) -> GridLayout&
		{
			if (sizing < GridRowSizing::Equal or sizing > GridRowSizing::Content)
				throw Error::RuntimeError{ "Invalid grid row sizing" };
			m_rowSizing = sizing;
			m_rowDefinitions.clear();
			return *this;
		}

		auto ColumnGap(std::int32_t gap) -> GridLayout&
		{
			if (gap < 0)
				throw Error::RuntimeError{ "Grid column gap must be non-negative" };
			m_columnGap = gap;
			m_columnGapIsDip = false;
			m_columnGaps.clear();
			return *this;
		}

		auto ColumnGapDip(std::int32_t gap) -> GridLayout&
		{
			if (gap < 0)
				throw Error::RuntimeError{ "Grid DIP column gap must be non-negative" };
			m_columnGap = gap;
			m_columnGapIsDip = true;
			m_columnGaps.clear();
			return *this;
		}

		auto ColumnGaps(std::initializer_list<std::int32_t> gaps) -> GridLayout&
		{
			ValidateGaps(gaps, m_columns, "Grid column gaps must match the configured column boundaries");
			m_columnGaps.assign(gaps);
			m_columnGapIsDip = false;
			return *this;
		}

		auto ColumnGapsDip(std::initializer_list<std::int32_t> gaps) -> GridLayout&
		{
			ValidateGaps(gaps, m_columns, "Grid DIP column gaps must match the configured column boundaries");
			m_columnGaps.assign(gaps);
			m_columnGapIsDip = true;
			return *this;
		}

		// Indices are zero-based; spans count cells and include the gaps between them.
		// To fill a row, start at column zero and span the configured column count.
		// Adding a control does not move or resize it.
		auto Add(
			Win32::HWND window,
			std::int32_t row,
			std::int32_t column,
			std::int32_t rowSpan = 1,
			std::int32_t columnSpan = 1
		) -> GridLayout&
		{
			return Add(window, row, column, rowSpan, columnSpan, GridItemOptions{});
		}

		auto Add(
			Win32::HWND window,
			std::int32_t row,
			std::int32_t column,
			std::int32_t rowSpan,
			std::int32_t columnSpan,
			GridItemOptions options
		) -> GridLayout&
		{
			ValidateCell(row, column, rowSpan, columnSpan);
			if (options.Horizontal < HorizontalAlignment::Stretch or options.Horizontal > HorizontalAlignment::Right)
				throw Error::RuntimeError{ "Invalid horizontal grid alignment" };
			if (options.Vertical < VerticalAlignment::Stretch or options.Vertical > VerticalAlignment::Bottom)
				throw Error::RuntimeError{ "Invalid vertical grid alignment" };
			m_placements.push_back({ window, row, column, rowSpan, columnSpan, options });
			return *this;
		}

		auto Add(
			Win32::HWND window,
			std::int32_t row,
			std::int32_t column,
			GridItemOptions options
		) -> GridLayout&
		{
			return Add(window, row, column, 1, 1, options);
		}

		// Auto tracks use the maximum current outer size of their controls.
		// DIP and auto tracks do not shrink; star tracks share the remaining space.
		// Reuse from OnResize after all windows exist.
		void Apply() const
		{
			// Counts can change after Add(); validate every cell before moving any control.
			for (const auto& placement : m_placements)
				ValidateCell(placement.Row, placement.Column, placement.RowSpan, placement.ColumnSpan);

			auto referenceRect = m_referenceRect
				? MapBounds(*m_referenceRect, m_referenceWindow, nullptr)
				: GetBounds(m_referenceWindow, m_bounds, nullptr);

			auto dpi = std::optional<unsigned>{};
			auto getDpi = [&]() -> unsigned
				{
					if (dpi)
						return *dpi;
					if (not m_referenceWindow)
						throw Error::RuntimeError{ "DPI-aware grid values require a reference window" };
					dpi = Win32::GetDpiForWindow(m_referenceWindow);
					if (*dpi == 0)
						throw Error::RuntimeError{ "Failed to retrieve grid reference window DPI" };
					return *dpi;
				};
			referenceRect = ResolveRegion(referenceRect, m_region, UsesDip(m_region) ? getDpi() : 96);
			auto padding = m_padding;
			if (m_paddingIsDip)
			{
				auto currentDpi = getDpi();
				padding = {
					.Left = Dpi::ToPixels(padding.Left, currentDpi),
					.Top = Dpi::ToPixels(padding.Top, currentDpi),
					.Right = Dpi::ToPixels(padding.Right, currentDpi),
					.Bottom = Dpi::ToPixels(padding.Bottom, currentDpi)
				};
			}
			auto resolveGaps =
				[&](
					const std::vector<std::int32_t>& configuredGaps,
					std::int32_t trackCount,
					std::int32_t defaultGap,
					bool isDip,
					std::string_view error
				)
				{
					if (not configuredGaps.empty()
						and configuredGaps.size() != static_cast<std::size_t>(trackCount - 1))
						throw Error::RuntimeError{ std::string{ error } };
					auto gaps = configuredGaps;
					if (gaps.empty())
						gaps.assign(static_cast<std::size_t>(trackCount - 1), defaultGap);
					if (isDip)
					{
						auto currentDpi = getDpi();
						std::ranges::transform(gaps, gaps.begin(),
							[&](std::int32_t gap) { return Dpi::ToPixels(gap, currentDpi); });
					}
					return gaps;
				};
			auto rowGaps = resolveGaps(
				m_rowGaps,
				m_rows,
				m_rowGap,
				m_rowGapIsDip,
				"Grid row gaps no longer match the configured row boundaries");
			auto columnGaps = resolveGaps(
				m_columnGaps,
				m_columns,
				m_columnGap,
				m_columnGapIsDip,
				"Grid column gaps no longer match the configured column boundaries");

			auto preferredSizes = std::vector<Geometry::Size>{};
			auto columnItems = std::vector<Geometry::AxisItem>{};
			auto rowItems = std::vector<Geometry::AxisItem>{};
			preferredSizes.reserve(m_placements.size());
			columnItems.reserve(m_placements.size());
			rowItems.reserve(m_placements.size());
			for (const auto& placement : m_placements)
			{
				auto parent = Win32::GetParent(placement.Window);
				auto current = GetBounds(placement.Window, Bounds::Outer, parent);
				auto preferredSize = Geometry::Size{
					.Width = ClampSize(static_cast<std::int64_t>(current.right) - current.left),
					.Height = ClampSize(static_cast<std::int64_t>(current.bottom) - current.top)
				};
				preferredSizes.push_back(preferredSize);
				columnItems.push_back({
					.Start = placement.Column,
					.Span = placement.ColumnSpan,
					.PreferredSize = preferredSize.Width
				});
				rowItems.push_back({
					.Start = placement.Row,
					.Span = placement.RowSpan,
					.PreferredSize = preferredSize.Height
				});
			}

			auto sumGaps = [](const std::vector<std::int32_t>& gaps)
				{
					return std::accumulate(gaps.begin(), gaps.end(), std::int64_t{});
				};
			auto availableWidth = std::max<std::int64_t>(0,
				static_cast<std::int64_t>(referenceRect.right) - referenceRect.left - padding.Left - padding.Right
				- sumGaps(columnGaps));
			auto availableHeight = std::max<std::int64_t>(0,
				static_cast<std::int64_t>(referenceRect.bottom) - referenceRect.top - padding.Top - padding.Bottom
				- sumGaps(rowGaps));
			auto geometryDpi = 96u;
			if (std::ranges::any_of(m_columnDefinitions,
					[](GridTrack track) { return track.Sizing == GridTrackSizing::Dip; })
				or std::ranges::any_of(m_rowDefinitions,
					[](GridTrack track) { return track.Sizing == GridTrackSizing::Dip; }))
				geometryDpi = getDpi();
			auto columnWidths = Geometry::CalculateTracks(
				m_columnDefinitions,
				m_columns,
				false,
				availableWidth,
				columnGaps,
				columnItems,
				geometryDpi);
			auto rowHeights = Geometry::CalculateTracks(
				m_rowDefinitions,
				m_rows,
				m_rowSizing == GridRowSizing::Content,
				availableHeight,
				rowGaps,
				rowItems,
				geometryDpi);

			auto columnLefts = Geometry::CalculateOffsets(columnWidths, columnGaps);
			auto rowTops = Geometry::CalculateOffsets(rowHeights, rowGaps);

			for (auto placementIndex = std::size_t{}; placementIndex < m_placements.size(); ++placementIndex)
			{
				const auto& placement = m_placements[placementIndex];
				auto parent = Win32::GetParent(placement.Window);
				auto rect = MapBounds(referenceRect, nullptr, parent);
				auto control = Geometry::Align(
					{
						.X = static_cast<std::int64_t>(padding.Left) + columnLefts[placement.Column],
						.Y = static_cast<std::int64_t>(padding.Top) + rowTops[placement.Row],
						.Width = Geometry::CalculateSpanSize(
							columnWidths, columnGaps, placement.Column, placement.ColumnSpan),
						.Height = Geometry::CalculateSpanSize(
							rowHeights, rowGaps, placement.Row, placement.RowSpan)
					},
					preferredSizes[placementIndex],
					placement.Options);
				auto success = Win32::SetWindowPos(
					placement.Window,
					nullptr,
					ClampPosition(static_cast<std::int64_t>(rect.left) + control.X),
					ClampPosition(static_cast<std::int64_t>(rect.top) + control.Y),
					static_cast<int>(control.Width),
					static_cast<int>(control.Height),
					Win32::SetWindowPosFlags::NoZOrder | Win32::SetWindowPosFlags::NoActivate);
				if (not success)
					throw Error::Win32Error{ Win32::GetLastError(), "Failed to apply grid layout" };
			}
		}

	private:
		[[nodiscard]]
		static constexpr auto IsValidTrack(GridTrack track) noexcept -> bool
		{
			switch (track.Sizing)
			{
				case GridTrackSizing::Auto:
					return track.Value == 0;
				case GridTrackSizing::Dip:
					return track.Value >= 0;
				case GridTrackSizing::Star:
					return track.Value > 0;
			}
			return false;
		}

		static void ValidateGaps(
			std::initializer_list<std::int32_t> gaps,
			std::int32_t trackCount,
			std::string_view countError
		)
		{
			if (gaps.size() != static_cast<std::size_t>(trackCount - 1))
				throw Error::RuntimeError{ std::string{ countError } };
			if (std::ranges::any_of(gaps, [](std::int32_t gap) { return gap < 0; }))
				throw Error::RuntimeError{ "Grid gaps must be non-negative" };
		}

		struct Placement
		{
			Win32::HWND Window;
			std::int32_t Row;
			std::int32_t Column;
			std::int32_t RowSpan;
			std::int32_t ColumnSpan;
			GridItemOptions Options;
		};

		void ValidateCell(
			std::int32_t row, std::int32_t column, std::int32_t rowSpan, std::int32_t columnSpan
		) const
		{
			if (rowSpan <= 0 or columnSpan <= 0)
				throw Error::RuntimeError{ "Grid spans must be positive" };
			// Subtract from the counts to avoid overflowing an index plus its span.
			if (row < 0 or row >= m_rows or column < 0 or column >= m_columns
				or rowSpan > m_rows - row or columnSpan > m_columns - column)
				throw Error::RuntimeError{ "Grid cell span is outside the configured rows and columns" };
		}

	private:
		Win32::HWND m_referenceWindow;
		TLayoutBounds m_bounds;
		std::optional<Win32::RECT> m_referenceRect;
		LayoutRegion m_region;
		std::int32_t m_rows = 1;
		std::int32_t m_columns = 1;
		Margins m_padding{};
		bool m_paddingIsDip = false;
		std::int32_t m_rowGap = 0;
		bool m_rowGapIsDip = false;
		std::vector<std::int32_t> m_rowGaps;
		std::int32_t m_columnGap = 0;
		bool m_columnGapIsDip = false;
		std::vector<std::int32_t> m_columnGaps;
		GridRowSizing m_rowSizing = GridRowSizing::Equal;
		std::vector<GridTrack> m_rowDefinitions;
		std::vector<GridTrack> m_columnDefinitions;
		std::vector<Placement> m_placements;
	};
}