export module PipeProtocol:WindowLayout.StackLayout;
import std;
import Win32;
import :Error;
import :WindowLayout.Common;

export namespace WindowLayout
{
	struct StackItemOptions
	{
		HorizontalAlignment Horizontal = HorizontalAlignment::Left;
	};

	// Stacks controls vertically in insertion order, preserving their outer heights.
	// Widths are preserved unless an item uses HorizontalAlignment::Stretch.
	// Handles are borrowed, and the reference need not be a control's parent.
	// Zero gap makes adjacent outer edges touch.
	template<typename TLayoutBounds>
	class StackLayout
	{
	public:
		StackLayout(Win32::HWND referenceWindow, TLayoutBounds bounds)
			: m_referenceWindow{ referenceWindow }, m_bounds{ bounds }
		{}

		auto Padding(Margins padding) -> StackLayout&
		{
			if (padding.Left < 0 or padding.Top < 0 or padding.Right < 0 or padding.Bottom < 0)
				throw Error::RuntimeError{ "Stack padding must be non-negative" };
			m_padding = padding;
			return *this;
		}

		auto Gap(std::int32_t gap) -> StackLayout&
		{
			if (gap < 0)
				throw Error::RuntimeError{ "Stack gap must be non-negative" };
			m_gap = gap;
			return *this;
		}

		// Adding a control does not move or resize it.
		auto Add(Win32::HWND window, StackItemOptions options = {}) -> StackLayout&
		{
			if (options.Horizontal < HorizontalAlignment::Stretch or options.Horizontal > HorizontalAlignment::Right)
				throw Error::RuntimeError{ "Invalid horizontal stack alignment" };
			m_placements.push_back({ window, options });
			return *this;
		}

		// Re-reads reference bounds and control sizes; reapply after sizing controls.
		// Items overflow vertically rather than shrinking when space runs out.
		void Apply() const
		{
			auto referenceRect = GetBounds(m_referenceWindow, m_bounds, nullptr);
			auto offset = static_cast<std::int64_t>(m_padding.Top);
			for (const auto& placement : m_placements)
			{
				auto parent = Win32::GetParent(placement.Window);
				auto rect = MapBounds(referenceRect, nullptr, parent);
				auto current = GetBounds(placement.Window, Bounds::Outer, parent);
				auto width = ClampSize(static_cast<std::int64_t>(current.right) - current.left);
				auto height = ClampSize(static_cast<std::int64_t>(current.bottom) - current.top);
				auto availableWidth = ClampSize(
					static_cast<std::int64_t>(rect.right) - rect.left - m_padding.Left - m_padding.Right);
				auto x = static_cast<std::int64_t>(rect.left) + m_padding.Left;
				if (placement.Options.Horizontal == HorizontalAlignment::Stretch)
					width = availableWidth;
				else if (placement.Options.Horizontal == HorizontalAlignment::Center)
					x += (availableWidth - width) / 2;
				else if (placement.Options.Horizontal == HorizontalAlignment::Right)
					x += availableWidth - width;

				auto success = Win32::SetWindowPos(
					placement.Window,
					nullptr,
					ClampPosition(x),
					ClampPosition(static_cast<std::int64_t>(rect.top) + offset),
					static_cast<int>(width),
					static_cast<int>(height),
					Win32::SetWindowPosFlags::NoZOrder | Win32::SetWindowPosFlags::NoActivate);
				if (not success)
					throw Error::Win32Error{ Win32::GetLastError(), "Failed to apply stack layout" };
				offset += height + m_gap;
			}
		}

	private:
		struct Placement
		{
			Win32::HWND Window;
			StackItemOptions Options;
		};

		Win32::HWND m_referenceWindow;
		TLayoutBounds m_bounds;
		Margins m_padding{};
		std::int32_t m_gap = 0;
		std::vector<Placement> m_placements;
	};
}