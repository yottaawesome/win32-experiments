export module PipeProtocol:Fonts.SystemFont;
import std;
import Win32;
import :Error;
import :Raii;

export namespace Fonts
{
	class SystemFont
	{
	public:
		SystemFont(unsigned dpi)
		{
			Initialize(dpi);
		}

		[[nodiscard]]
		constexpr auto GetFont() const noexcept -> Win32::HFONT
		{
			return m_font.get();
		}

	protected:
		auto Initialize(this auto&& self, unsigned dpi) -> void
		{
			auto metrics = Win32::NONCLIENTMETRICSW{ .cbSize = sizeof(Win32::NONCLIENTMETRICSW) };
			if (not Win32::SystemParametersInfoForDpi(Win32::SpiGetNonClientMetrics, metrics.cbSize, &metrics, 0, dpi))
				throw Error::Win32Error{ Win32::GetLastError(), "Failed to get non-client metrics." };
			// When you're done with the font, don't forget to call Win32::DeleteObject();
			auto font = Win32::CreateFontIndirectW(&metrics.lfMessageFont);
			if (not font)
				throw Error::Win32Error{ Win32::GetLastError(), "Failed to load system font." };
			self.m_font = Raii::FontUniquePtr{ font };
		}

	protected:
		Raii::FontUniquePtr m_font;
	};
}
