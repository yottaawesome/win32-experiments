export module PipeProtocol:Dpi;
import std;
import Win32;

export namespace Dpi
{
	[[nodiscard]]
	constexpr auto ToPixels(int value, unsigned dpi) noexcept -> int
	{
		return Win32::MulDiv(value, static_cast<int>(dpi), 96);
	}

	struct PixelDimensions
	{
		int X = 0;
		int Y = 0;
		unsigned Width = 0;
		unsigned Height = 0;
	};

	struct PixelRect
	{
		int Left = 0;
		int Top = 0;
		int Right = 0;
		int Bottom = 0;
	};

	struct Dimensions
	{
		int X = 0;
		int Y = 0;
		unsigned Width = 0;
		unsigned Height = 0;

		[[nodiscard]]
		auto ToPixelDimensions(unsigned dpi) const noexcept -> PixelDimensions
		{
			return PixelDimensions{
				.X = ToPixels(X, dpi),
				.Y = ToPixels(Y, dpi),
				.Width = static_cast<unsigned>(ToPixels(Width, dpi)),
				.Height = static_cast<unsigned>(ToPixels(Height, dpi))
			};
		}

		[[nodiscard]]
		auto ToPixelRect(unsigned dpi) const noexcept -> PixelRect
		{
			return PixelRect{
				.Left = ToPixels(X, dpi),
				.Top = ToPixels(Y, dpi),
				.Right = ToPixels(X + static_cast<int>(Width), dpi),
				.Bottom = ToPixels(Y + static_cast<int>(Height), dpi)
			};
		}
	};
}
