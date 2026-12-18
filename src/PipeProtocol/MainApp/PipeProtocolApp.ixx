export module PipeProtocol:MainApp.PipeProtocolApp;
import std;
import Win32;
import :UI;
import :Error;
import :Fonts;
import :Ipc;
import :WindowLayout;
import :MainApp.PipeThread;

export namespace MainApp
{
	class PipeProtocolApp
	{
	public:
		PipeProtocolApp()
		{
			Initialize();
		}

		PipeProtocolApp(PipeProtocolApp&&) = delete;
		auto operator=(PipeProtocolApp&&) -> PipeProtocolApp & = delete;

	public:
		auto Run() -> int
		{
			auto msg = Win32::MSG{};
			while (auto result = Win32::GetMessageW(&msg, nullptr, 0, 0))
			{
				if (result == -1)
				{
					throw Error::Win32Error{ Win32::GetLastError(), "Failed to retrieve window message" };
				}
				else
				{
					Win32::TranslateMessage(&msg);
					Win32::DispatchMessageW(&msg);
				}
			}
			return static_cast<int>(msg.wParam);
		}

	private:
		void Initialize()
		{
			Win32::InitCommonControls();
			m_mainWindow.emplace(
				UI::TopLevelCreateParams{
					.Title = L"Pipe Protocol",
					.WindowCallbacks = 
						UI::Callbacks{
							.OnDpiChanged = 
								[this](const Win32::RECT& suggested, unsigned dpi)
								{
									auto scaledSystemFont = Fonts::SystemFont{ dpi };
									m_mainWindow->SetFontOnHierarchy(scaledSystemFont.GetFont());
									m_systemFont.emplace(std::move(scaledSystemFont));
									ApplyLayout();
								},
							.OnMaximized =
								[this](unsigned width, unsigned height)
								{
									ApplyLayout();
								},
							.OnRestoreOrResizing =
								[this](unsigned width, unsigned height)
								{
									ApplyLayout();
								}
						}
				});
			m_systemFont.emplace(m_mainWindow->GetDpiForWindow());
			m_panel.emplace(UI::PanelCreateParams{ .Parent = m_mainWindow->GetHwnd() });

			m_textControl.emplace(
				UI::TextControlCreateParams{
					.Title = L"Application log",
					.Style = Win32::WindowStyles::Child | Win32::WindowStyles::Visible,
					.X = 25,
					.Y = 25,
					.Width = 300,
					.Height = 100,
					.Parent = m_panel->GetHwnd(),
				});
			m_editControl.emplace(
				UI::EditControlCreateParams{
					.Title = L"Waiting for pipe connection...",
					.Style = Win32::WindowStyles::Child | Win32::WindowStyles::Visible | Win32::EditControl::Styles::Multiline | Win32::EditControl::Styles::ReadOnly,
					.X = 25,
					.Y = 150,
					.Width = 500,
					.Height = 300,
					.Parent = m_panel->GetHwnd(),
				});

			m_mainWindow->SetFontOnHierarchy(m_systemFont->GetFont());

			m_pipeThread.emplace();
			m_pipeThread->Start();

			ApplyLayout();
		}

		auto ApplyLayout() -> void
		{
			m_panel->ResizeToParent();

			WindowLayout::GridLayout{ m_panel->GetHwnd(), WindowLayout::Bounds::Client }
				.Region({
					.Width = WindowLayout::LayoutLength::Percent(100),
					.Height = WindowLayout::LayoutLength::Percent(100) })
				.Rows({
					WindowLayout::GridTrack::Dip(25), // title
					WindowLayout::GridTrack::Star(), 
					//WindowLayout::GridTrack::Dip(25) 
				})
				.Columns({ WindowLayout::GridTrack::Star(), })
				.PaddingDip({ .Left = 10, .Top = 10, .Right = 10, .Bottom = 10 })
				.Add(m_textControl->GetHwnd(), 0, 0)
				.Add(m_editControl->GetHwnd(), 1, 0)
				.Apply()
				;
		}

	private:
		std::optional<Fonts::SystemFont> m_systemFont;
		std::optional<UI::TopLevelWindow> m_mainWindow;
		std::optional<UI::Panel> m_panel;
		std::optional<UI::TextControl> m_textControl;
		std::optional<UI::EditControl> m_editControl;
		std::optional<PipeThread> m_pipeThread;
	};
}