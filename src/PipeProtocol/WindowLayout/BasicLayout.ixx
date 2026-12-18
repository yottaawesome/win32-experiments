export module PipeProtocol:WindowLayout.BasicLayout;
import std;
import Win32;
import :Error;
import :WindowLayout.Common;

export namespace WindowLayout
{
	template<typename TLayoutBounds>
	class BasicLayout
	{
	public:
		// Snapshots geometry without owning either window; Apply() commits the result.
		BasicLayout(Win32::HWND window, Win32::HWND referenceWindow, TLayoutBounds bounds)
			: BasicLayout{ window, nullptr, GetBounds(referenceWindow, bounds, nullptr) }
		{}

		// referenceRect uses coordinateWindow's client coordinates, or screen coordinates when null.
		BasicLayout(Win32::HWND window, Win32::HWND coordinateWindow, Win32::RECT referenceRect)
			: m_window{ window }
		{
			auto parent = Win32::GetParent(window);
			auto rect = GetBounds(window, Bounds::Outer, parent);
			m_referenceRect = MapBounds(referenceRect, coordinateWindow, parent);
			m_x = rect.left;
			m_y = rect.top;
			m_width = ClampSize(static_cast<std::int64_t>(rect.right) - rect.left);
			m_height = ClampSize(static_cast<std::int64_t>(rect.bottom) - rect.top);
		}

		auto AlignRight(std::int32_t margin = 0) noexcept -> BasicLayout&
		{
			m_x = static_cast<std::int64_t>(m_referenceRect.right) - m_width - margin;
			return *this;
		}

		auto AlignLeft(std::int32_t margin = 0) noexcept -> BasicLayout&
		{
			m_x = static_cast<std::int64_t>(m_referenceRect.left) + margin;
			return *this;
		}

		auto AlignBottom(std::int32_t margin = 0) noexcept -> BasicLayout&
		{
			m_y = static_cast<std::int64_t>(m_referenceRect.bottom) - m_height - margin;
			return *this;
		}

		auto AlignTop(std::int32_t margin = 0) noexcept -> BasicLayout&
		{
			m_y = static_cast<std::int64_t>(m_referenceRect.top) + margin;
			return *this;
		}

		auto SizeToWidth(std::int32_t reduction = 0) noexcept -> BasicLayout&
		{
			m_width = ClampSize(static_cast<std::int64_t>(m_referenceRect.right) - m_referenceRect.left - reduction);
			return *this;
		}

		auto SizeToHeight(std::int32_t reduction = 0) noexcept -> BasicLayout&
		{
			m_height = ClampSize(static_cast<std::int64_t>(m_referenceRect.bottom) - m_referenceRect.top - reduction);
			return *this;
		}

		auto SizeTo(std::int32_t widthReduction = 0, std::int32_t heightReduction = 0) noexcept -> BasicLayout&
		{
			return SizeToWidth(widthReduction).SizeToHeight(heightReduction);
		}

		auto FillWidth(Margins margins = {}) noexcept -> BasicLayout&
		{
			m_x = static_cast<std::int64_t>(m_referenceRect.left) + margins.Left;
			m_width = ClampSize(
				static_cast<std::int64_t>(m_referenceRect.right) - m_referenceRect.left - margins.Left - margins.Right);
			return *this;
		}

		auto FillHeight(Margins margins = {}) noexcept -> BasicLayout&
		{
			m_y = static_cast<std::int64_t>(m_referenceRect.top) + margins.Top;
			m_height = ClampSize(
				static_cast<std::int64_t>(m_referenceRect.bottom) - m_referenceRect.top - margins.Top - margins.Bottom);
			return *this;
		}

		auto Fill(Margins margins = {}) noexcept -> BasicLayout&
		{
			return FillWidth(margins).FillHeight(margins);
		}

		void Apply() const
		{
			auto success = Win32::SetWindowPos(
				m_window,
				nullptr,
				ClampPosition(m_x),
				ClampPosition(m_y),
				static_cast<int>(m_width),
				static_cast<int>(m_height),
				Win32::SetWindowPosFlags::NoZOrder | Win32::SetWindowPosFlags::NoActivate);
			if (not success)
				throw Error::Win32Error{ Win32::GetLastError(), "Failed to apply control layout" };
		}

	private:
		Win32::HWND m_window;
		Win32::RECT m_referenceRect{};
		std::int64_t m_x = 0;
		std::int64_t m_y = 0;
		std::int64_t m_width = 0;
		std::int64_t m_height = 0;
	};
}