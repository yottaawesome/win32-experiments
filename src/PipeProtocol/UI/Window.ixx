export module PipeProtocol:UI.Window;
import Win32;
import std;
import :Raii;

export namespace UI
{
	class Window
	{
	public:
		constexpr Window() = default;
		constexpr Window(Window&&) noexcept = default;
		constexpr auto operator=(Window&&) noexcept -> Window & = default;

	public:
		constexpr Window(Win32::HWND hwnd) noexcept
			: m_hwnd{ hwnd }
		{}
		constexpr Window(Raii::HwndUniquePtr hwnd) noexcept
			: m_hwnd{ std::move(hwnd) }
		{}

	public:
		[[nodiscard]]
		auto GetHwnd() const noexcept -> Win32::HWND
		{
			return m_hwnd.get();
		}

		[[nodiscard]]
		constexpr auto detach() noexcept -> Win32::HWND
		{
			return m_hwnd.release();
		}

	protected:
		Raii::HwndUniquePtr m_hwnd;
	};
}