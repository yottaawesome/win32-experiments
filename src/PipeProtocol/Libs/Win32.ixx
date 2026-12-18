module;

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <comdef.h>
#include <wtsapi32.h>
#include <userenv.h>
#include <Lmcons.h>
#include <setupapi.h>
#include <CommCtrl.h>
#include <Uxtheme.h> // need to link with UxTheme.lib

#pragma comment(lib, "Comctl32.lib")

export module Win32;
import PlatformShared;

export namespace Win32
{
	constexpr auto EventModifyState = EVENT_MODIFY_STATE;
	constexpr auto Synchronize = SYNCHRONIZE;
	constexpr auto MaxPath = MAX_PATH;

	using
		::_mul128;

	using
		::HINSTANCE,
		::LPWSTR,
		::DWORD,
		::LRESULT,
		::HWND,
		::UINT,
		::SC_HANDLE,
		::HKEY,
		::LPDWORD,
		::WPARAM,
		::LPARAM,
		::HICON,
		::WNDCLASSW,
		::HRESULT,
		::LONG,
		::HANDLE,
		::SIZE,
		::LONG_PTR,
		::HWND,
		::BYTE,
		::LPSTR,
		::HBRUSH,
		::BOOL,
		::LPVOID,
		::HCURSOR,
		::WNDCLASSEXW,
		::GUID,
		::CREATESTRUCT,
		::LARGE_INTEGER,
		::RECT,
		::POINT,
		::INITCOMMONCONTROLSEX,
		::MSG,
		::COINIT,
		::PROPVARIANT,
		::VARENUM,
		::IUnknown,
		::CREATEFILE2_EXTENDED_PARAMETERS,
		::SERVICE_DESCRIPTIONW,
		::FILE_STANDARD_INFO,
		::FILE_INFO_BY_HANDLE_CLASS,
		::CLSCTX,
		::USHORT,
		::WCHAR,
		::LPSERVICE_MAIN_FUNCTIONW,
		::SERVICE_TABLE_ENTRY,
		::SERVICE_STATUS_HANDLE,
		::SECURITY_ATTRIBUTES,
		::SERVICE_STATUS,
		::TCITEMW,
		::WTSSESSION_NOTIFICATION,
		::CRITICAL_SECTION,
		::LPHANDLER_FUNCTION_EX,
		::SRWLOCK,
		::LPCRITICAL_SECTION,
		::PTIMERAPCROUTINE,
		::LONGLONG,
		::OVERLAPPED,
		::COMPUTER_NAME_FORMAT,
		::LPSECURITY_ATTRIBUTES,
		::HFONT,
		::NONCLIENTMETRICS,
		::HDC,
		::COLORREF,
		::HKEY,
		::PAINTSTRUCT,
		::NMHDR,
		::DRAWITEMSTRUCT,
		::HMENU,
		::UINT_PTR,
		::DWORD_PTR,
		::MEMORYSTATUSEX,
		::LPCWSTR,
		::HDEVINFO,
		::SP_DEVINFO_DATA,
		::FILETIME,
		::NONCLIENTMETRICSW,
		::ULONG_PTR,
		::PostMessageW,
		::MulDiv,
		::SetNamedPipeHandleState,
		::GetSystemTimes,
		::SystemParametersInfoForDpi,
		::GetAncestor,
		::GetClassNameW,
		::SetupDiEnumDeviceInfo,
		::SetupDiGetClassDevsW,
		::SetupDiDestroyDeviceInfoList,
		::SetupDiGetDeviceRegistryPropertyW,
		::SetupDiGetDeviceInstanceIdW,
		::SetupDiClassNameFromGuidW,
		::SetupDiGetClassDescriptionW,
		::GetLocaleInfoEx,
		::GlobalMemoryStatusEx,
		::GetPhysicallyInstalledSystemMemory,
		::SetBkMode,
		::DrawThemeParentBackground,
		::SendMessageW,
		::InvalidateRect,
		::GetWindowLongW,
		::SetWindowLongW,
		::GetWindowTextLengthW,
		::GetWindowTextW,
		::SetWindowTextW,
		::GetWindowRect,
		::GetParent,
		::MapWindowPoints,
		::EnumChildWindows,
		::SetWindowSubclass,
		::GetWindowSubclass,
		::RemoveWindowSubclass,
		::DefSubclassProc,
		::SetFocus,
		::SetTimer,
		::KillTimer,
		::BeginPaint,
		::EndPaint,
		::CreateFontIndirectW,
		::CreateFontW,
		::CreateSolidBrush,
		::CreateCompatibleDC,
		::DeleteDC,
		::GetDC,
		::ReleaseDC,
		::SelectObject,
		::DrawTextW,
		::GetTextExtentPoint32W,
		::AdjustWindowRectExForDpi,
		::SetBkColor,
		::GetBkColor,
		::SetTextColor,
		::SystemParametersInfoW,
		::DeleteObject,
		::SendMessageW,
		::GetComputerNameExW,
		::GetComputerNameA,
		::GetComputerNameW,
		::CreateFileW,
		::WriteFile,
		::DisconnectNamedPipe,
		::FlushFileBuffers,
		::WriteFileEx,
		::CreateFileA,
		::ChangeServiceConfig2W,
		::GetCurrentThreadId,
		::AcquireSRWLockShared,
		::AcquireSRWLockExclusive,
		::ReleaseSRWLockShared,
		::ReleaseSRWLockShared,
		::SetWaitableTimer,
		::CancelWaitableTimer,
		::CreateWaitableTimerW,
		::CreateWaitableTimerExW,
		::CreateNamedPipeW,
		::ReleaseSRWLockExclusive,
		::InitializeSRWLock,
		::InitCommonControls,
		::InitCommonControlsEx,
		::TryAcquireSRWLockShared,
		::TryAcquireSRWLockExclusive,
		::SetHandleInformation,
		::DuplicateHandle,
		::DuplicateToken,
		::DuplicateTokenEx,
		::GetCurrentProcess,
		::GetCurrentProcessId,
		::OpenEventA,
		::OpenEventW,
		::DeleteCriticalSection,
		::InitializeCriticalSection,
		::InitializeCriticalSectionEx,
		::InitializeCriticalSectionAndSpinCount,
		::EnterCriticalSection,
		::LeaveCriticalSection,
		::DeleteService,
		::ControlService,
		::QueryServiceStatus,
		::QueryServiceStatusEx,
		::OpenServiceW,
		::CreateServiceW,
		::CloseServiceHandle,
		::RegCloseKey,
		::GetModuleFileNameW,
		::OpenSCManagerW,
		::CreateEventW,
		::CreateEventExW,
		::RegisterServiceCtrlHandlerExW,
		::StartServiceCtrlDispatcherW,
		::WaitForSingleObject,
		::WaitForSingleObjectEx,
		::WaitForMultipleObjects,
		::WaitForMultipleObjectsEx,
		::SetServiceStatus,
		::CoUninitialize,
		::CoInitializeEx,
		::SetWindowPos,
		::GetSystemMetrics,
		::wcsncpy_s,
		::GetClientRect,
		::wcscpy_s,
		::wcscat_s,
		::wcsrchr,
		::wcslen,
		::OutputDebugStringW,
		::ReadFile,
		::GetFileInformationByHandleEx,
		::CreateFile2,
		::CoTaskMemFree,
		::SetEvent,
		::ResetEvent,
		::CreateEventExW,
		::CloseHandle,
		::MessageBoxA,
		::MessageBoxW,
		::QueryPerformanceCounter,
		::WaitNamedPipeW,
		::QueryPerformanceFrequency,
		::ShowWindow,
		::TranslateMessage,
		::GetStdHandle,
		::MultiByteToWideChar,
		::FreeConsole,
		::AllocConsole,
		::GetConsoleMode,
		::SetConsoleMode,
		::CoCreateInstance,
		::DispatchMessageW,
		::DestroyWindow,
		::PostQuitMessage,
		::GetWindowLongPtr,
		::GetDpiForWindow,
		::GetDpiForSystem,
		::SetWindowLongPtr,
		::PeekMessageA,
		::PeekMessageW,
		::GetMessageW,
		::GetLastError,
		::SetLastError,
		::GetOverlappedResult,
		::FormatMessageA,
		::FormatMessageW,
		::mbstowcs_s,
		::swprintf_s,
		::LocalFree,
		::_stricmp,
		::_aligned_free,
		::WideCharToMultiByte,
		::_aligned_malloc,
		::SetFilePointerEx,
		::GetModuleHandleW,
		::LoadIconW,
		::ConnectNamedPipe,
		::LoadCursorW,
		::GetStockObject,
		::RegisterClassExW,
		::DefWindowProcW,
		::RegisterClassW,
		::CreateWindowExW
		;

	[[nodiscard]]
	constexpr auto FileTimeToUint64(Win32::FILETIME time) noexcept -> std::uint64_t
	{
		return (static_cast<std::uint64_t>(time.dwHighDateTime) << 32)
			| static_cast<std::uint64_t>(time.dwLowDateTime);
	}

	constexpr auto UnlimitedPipeInstances = PIPE_UNLIMITED_INSTANCES;
	constexpr auto MaxComputerNameLength = MAX_COMPUTERNAME_LENGTH;
	constexpr auto SpiGetNonClientMetrics = SPI_GETNONCLIENTMETRICS;
	constexpr auto OdtMenu = ODT_MENU;
	constexpr auto DefaultCharset = DEFAULT_CHARSET;

	namespace GetAncestorFlags
	{
		enum
		{
			Parent = GA_PARENT,
			Root = GA_ROOT,
			RootOwner = GA_ROOTOWNER
		};
	}

	namespace DIGCF
	{
		enum
		{
			Default = DIGCF_DEFAULT,
			Present = DIGCF_PRESENT,
			AllClasses = DIGCF_ALLCLASSES,
			Profile = DIGCF_PROFILE,
			DeviceInterface = DIGCF_DEVICEINTERFACE
		};
	}

	namespace SPDRP
	{
		enum
		{
			FriendlyName = SPDRP_FRIENDLYNAME,
			DeviceDescription = SPDRP_DEVICEDESC
		};
	}

	namespace LocalizedConstants
	{
		enum
		{
			CountryName = LOCALE_SLOCALIZEDCOUNTRYNAME,
			DisplayName = LOCALE_SLOCALIZEDDISPLAYNAME,
			LanguageName = LOCALE_SLOCALIZEDLANGUAGENAME
		};

	}

	namespace PredefinedLocaleNames
	{
		constexpr auto Invariant = LOCALE_NAME_INVARIANT;
		constexpr auto SystemDefault = LOCALE_NAME_SYSTEM_DEFAULT;
		constexpr auto UserDefault = LOCALE_NAME_USER_DEFAULT;
	}

	namespace TabControlNotification
	{
		enum
		{
			SelectionChanging = TCN_SELCHANGING,
			SelectionChange = TCN_SELCHANGE
		};
	}

	namespace TabCtrl
	{
		constexpr auto InsertItem(
			Win32::HWND hwnd,
			int iItem,
			const Win32::TCITEMW* pitem
		) noexcept -> int
		{
			return static_cast<int>(
				SendMessageW(hwnd,
					TCM_INSERTITEMW,
					static_cast<WPARAM>(iItem),
					reinterpret_cast<LPARAM>(pitem)
				));
		}

		auto GetSelectedTab(Win32::HWND hwnd) noexcept -> int
		{
			return static_cast<int>(
				SendMessageW(hwnd, TCM_GETCURSEL, 0, 0));
		}

		auto AdjustRect(Win32::HWND hwnd, bool isLarger, Win32::RECT rect) noexcept -> Win32::RECT
		{
			SendMessageW(hwnd, TCM_ADJUSTRECT, static_cast<WPARAM>(isLarger), reinterpret_cast<LPARAM>(&rect));
			return rect;
		}
	}

	namespace TCIF
	{
		enum
		{
			Text = TCIF_TEXT,
			Image = TCIF_IMAGE,
			Param = TCIF_PARAM,
			State = TCIF_STATE,
		};
	}

	namespace WindowClasses
	{
		constexpr auto Button = WC_BUTTON;
		constexpr auto Edit = WC_EDIT;
		constexpr auto ListBox = WC_LISTBOX;
		constexpr auto ScrollBar = WC_SCROLLBAR;
		constexpr auto Tab = WC_TABCONTROL;
		constexpr auto Static = WC_STATIC;
	}

	namespace EditControl
	{
		namespace Styles
		{
			enum
			{
				Left = ES_LEFT,
				Center = ES_CENTER,
				Right = ES_RIGHT,
				Multiline = ES_MULTILINE,
				Uppercase = ES_UPPERCASE,
				Lowercase = ES_LOWERCASE,
				Password = ES_PASSWORD,
				ReadOnly = ES_READONLY,
				WantReturn = ES_WANTRETURN,
				AutoVerticalScroll = ES_AUTOVSCROLL,
				AutoHorizontalScroll = ES_AUTOHSCROLL,
				OEMConvert = ES_OEMCONVERT,
				NoHideSel = ES_NOHIDESEL,
				Number = ES_NUMBER
			};
		}

		namespace Messages
		{
			enum
			{
				SetLimitText = EM_SETLIMITTEXT,
				GetLimitText = EM_GETLIMITTEXT,
				SetReadOnly = EM_SETREADONLY,
				SetPasswordChar = EM_SETPASSWORDCHAR,
				GetPasswordChar = EM_GETPASSWORDCHAR,
				SetSelection = EM_SETSEL,
				ReplaceSelection = EM_REPLACESEL,
				GetSelection = EM_GETSEL,
				GetLine = EM_GETLINE,
				GetLineCount = EM_GETLINECOUNT,
			};
		}
	}

	namespace ICC
	{
		enum
		{
			Win95Classes = ICC_WIN95_CLASSES,
			StandardClasses = ICC_STANDARD_CLASSES,
			LinkClass = ICC_LINK_CLASS,
			ProgressClass = ICC_PROGRESS_CLASS,
			TreeViewClass = ICC_TREEVIEW_CLASSES,
			ListViewClass = ICC_LISTVIEW_CLASSES,
			TabClasses = ICC_TAB_CLASSES,
			UpDownClass = ICC_UPDOWN_CLASS,
			HotKeyClass = ICC_HOTKEY_CLASS,
			DateClasses = ICC_DATE_CLASSES,
			UserExClasses = ICC_USEREX_CLASSES
		};
	}

	namespace Gwl
	{
		enum
		{
			Style = GWL_STYLE,
			ExStyle = GWL_EXSTYLE,
		};
	}

	namespace SS
	{
		enum
		{
			NoChange = SS_NOPREFIX,
			NoPrefix = SS_NOPREFIX,
			Center = SS_CENTER,
			Left = SS_LEFT,
			Right = SS_RIGHT,
			Simple = SS_SIMPLE,
			LeftNoWordWrap = SS_LEFTNOWORDWRAP,
			OwnerDraw = SS_OWNERDRAW,
			TypeMask = SS_TYPEMASK,
			CenterImage = SS_CENTERIMAGE,
			EditControl = SS_EDITCONTROL,
			EndEllipsis = SS_ENDELLIPSIS,
			EllipsisMask = SS_ELLIPSISMASK,
		};
	}

	namespace DrawTextFlags
	{
		enum
		{
			CalcRect = DT_CALCRECT,
			ExpandTabs = DT_EXPANDTABS,
			NoPrefix = DT_NOPREFIX,
			SingleLine = DT_SINGLELINE,
			WordBreak = DT_WORDBREAK,
			EditControl = DT_EDITCONTROL,
		};
	}

	namespace ShowWindowOptions
	{
		enum
		{
			Hide = SW_HIDE,
			ShowNormal = SW_SHOWNORMAL
		};
	}

	namespace OutPrecision
	{
		enum
		{
			OutOutlinePrecision = OUT_OUTLINE_PRECIS
		};
	}

	namespace ClipPrecision
	{
		enum
		{
			DefaultPrecision = CLIP_DEFAULT_PRECIS
		};
	}

	namespace FontQuality
	{
		enum
		{
			ClearType = CLEARTYPE_QUALITY
		};
	}

	namespace Pitch
	{
		enum
		{
			Variable = VARIABLE_PITCH
		};
	}

	namespace FontFamily
	{
		enum
		{
			Swiss = FF_SWISS
		};
	}

	namespace FontWeight
	{
		enum
		{
			Normal = FW_NORMAL
		};
	}

	namespace Pipe
	{
		enum
		{
			AcceptRemoteClients = PIPE_ACCEPT_REMOTE_CLIENTS,
			RejectRemoteClients = PIPE_REJECT_REMOTE_CLIENTS,
		};
	}

	namespace PipeAccess
	{
		enum
		{
			Duplex = PIPE_ACCESS_DUPLEX,
			Read = PIPE_ACCESS_INBOUND,
			Write = PIPE_ACCESS_OUTBOUND
		};
	}

	namespace PipeType
	{
		enum
		{
			Byte = PIPE_TYPE_BYTE,
			Message = PIPE_TYPE_MESSAGE
		};
	}

	namespace ReadMode
	{
		enum : unsigned long
		{
			Byte = PIPE_READMODE_BYTE,
			Message = PIPE_READMODE_MESSAGE
		};
	}

	namespace Security
	{
		enum
		{
			Anonymous = SECURITY_ANONYMOUS,
			Identification = SECURITY_IDENTIFICATION,
			Impersonation = SECURITY_IMPERSONATION,
			Delegation = SECURITY_DELEGATION
		};
	}

	namespace FileFlags
	{
		enum
		{
			SequentialScan = FILE_FLAG_SEQUENTIAL_SCAN,
			RandomAccess = FILE_FLAG_RANDOM_ACCESS,
			WriteThrough = FILE_FLAG_WRITE_THROUGH,
			NoBuffering = FILE_FLAG_NO_BUFFERING,
			Overlapped = FILE_FLAG_OVERLAPPED,
			DeleteOnClose = FILE_FLAG_DELETE_ON_CLOSE,
			BackupSemantics = FILE_FLAG_BACKUP_SEMANTICS,
			PosixSemantics = FILE_FLAG_POSIX_SEMANTICS,
			OpenReparsePoint = FILE_FLAG_OPEN_REPARSE_POINT,
			OpenNoRecall = FILE_FLAG_OPEN_NO_RECALL,
			FirstPipeInstance = FILE_FLAG_FIRST_PIPE_INSTANCE
		};
	}

	namespace ServiceConfig
	{
		enum
		{
			Description = SERVICE_CONFIG_DESCRIPTION,
			FailureActions = SERVICE_CONFIG_FAILURE_ACTIONS,
			DelayedAutoStartInfo = SERVICE_CONFIG_DELAYED_AUTO_START_INFO,
			FailureActionsFlag = SERVICE_CONFIG_FAILURE_ACTIONS_FLAG,
			ServiceSidInfo = SERVICE_CONFIG_SERVICE_SID_INFO,
			RequiredPrivilegesInfo = SERVICE_CONFIG_REQUIRED_PRIVILEGES_INFO,
			PreShutdownInfo = SERVICE_CONFIG_PRESHUTDOWN_INFO,
			TriggerInfo = SERVICE_CONFIG_TRIGGER_INFO,
			PreferredNode = SERVICE_CONFIG_PREFERRED_NODE,
			LaunchProtected = SERVICE_CONFIG_LAUNCH_PROTECTED
		};
	}

	constexpr auto Truncate = _TRUNCATE;

	constexpr auto WaitObject0 = WAIT_OBJECT_0;

	constexpr auto Infinite = INFINITE;

	namespace HandleFlags
	{
		enum
		{
			Inherit = HANDLE_FLAG_INHERIT,
			ProtectFromClose = HANDLE_FLAG_PROTECT_FROM_CLOSE
		};
	}

	namespace DuplicateHandleFlags
	{
		enum
		{
			CloseSource = DUPLICATE_CLOSE_SOURCE,
			SameAccess = DUPLICATE_SAME_ACCESS
		};
	}

	namespace WaitResult
	{
		enum : unsigned long
		{
			Failed = WAIT_FAILED,
			Success = WAIT_OBJECT_0,
			Timeout = WAIT_TIMEOUT,
			Abandoned = WAIT_ABANDONED,
			IoCompletion = WAIT_IO_COMPLETION,
			InvalidHandle = static_cast<unsigned long>(-1)
		};
	}

	namespace SystemCodes
	{
		enum
		{
			NoError = ERROR_SUCCESS,
			NotFound = ERROR_FILE_NOT_FOUND,
			AlreadyExists = ERROR_ALREADY_EXISTS,
			AccessDenied = ERROR_ACCESS_DENIED,
			InvalidParameter = ERROR_INVALID_PARAMETER,
			InvalidData = ERROR_INVALID_DATA,
			InvalidClass = ERROR_INVALID_CLASS,
			ClassDoesNotExist = ERROR_CLASS_DOES_NOT_EXIST,
			CallNotImplemented = ERROR_CALL_NOT_IMPLEMENTED,
			InsufficientBuffer = ERROR_INSUFFICIENT_BUFFER,
			NoMoreItems = ERROR_NO_MORE_ITEMS,
			ServiceDoesNotExist = ERROR_SERVICE_DOES_NOT_EXIST,
			ServiceAlreadyRunning = ERROR_SERVICE_ALREADY_RUNNING,
			ServiceNotActive = ERROR_SERVICE_NOT_ACTIVE,
			ServiceRequestTimeout = ERROR_SERVICE_REQUEST_TIMEOUT,
			ServiceNoThread = ERROR_SERVICE_NO_THREAD,
			ServiceDatabaseLocked = ERROR_SERVICE_DATABASE_LOCKED,
			UnidentifiedError = ERROR_UNIDENTIFIED_ERROR,
			InternalError = ERROR_INTERNAL_ERROR,
			ServiceSpecificError = ERROR_SERVICE_SPECIFIC_ERROR,
			PipeBusy = ERROR_PIPE_BUSY,
			IoPending = ERROR_IO_PENDING,
			IoIncomplete = ERROR_IO_INCOMPLETE,
			PipeConnected = ERROR_PIPE_CONNECTED,
			MoreData = ERROR_MORE_DATA,
			FileNotFound = ERROR_FILE_NOT_FOUND,
			ClassAlreadyExists = ERROR_CLASS_ALREADY_EXISTS,
		};
	}

	namespace SystemMetrics
	{
		enum
		{
			ScreenWidth = SM_CXSCREEN,
			ScreenHeight = SM_CYSCREEN
		};
	}

	namespace CodePage
	{
		enum
		{
			Utf8 = CP_UTF8,
			Ansi = CP_ACP
		};
	}

	namespace WideCharFlags
	{
		enum
		{
			NoBestFitChars = WC_NO_BEST_FIT_CHARS
		};
	}

	constexpr auto MaximumWaitObjects = MAXIMUM_WAIT_OBJECTS;

	constexpr auto GuidNull = PlatformShared::ConstexprValue < [] {return GUID_NULL; } > {};
	constexpr auto EnableVirtualTerminalProcessing = ENABLE_VIRTUAL_TERMINAL_PROCESSING;
	constexpr auto StdOutputHandle = STD_OUTPUT_HANDLE;

	constexpr auto FileShareRead = FILE_SHARE_READ;
	constexpr auto FileShareWrite = FILE_SHARE_WRITE;
	constexpr auto FileShareDelete = FILE_SHARE_DELETE;
	constexpr auto OpenExisting = OPEN_EXISTING;

	constexpr auto FileAttributeNormal = FILE_ATTRIBUTE_NORMAL;
	constexpr auto FileFlagSequentialScan = FILE_FLAG_SEQUENTIAL_SCAN;
	constexpr auto SecurityQosAnonymous = SECURITY_ANONYMOUS;
	constexpr auto FileBegin = FILE_BEGIN;
	constexpr auto InvalidHandleValue = PlatformShared::ConstexprValue<INVALID_HANDLE_VALUE>{};

	namespace HrCodes
	{
		constexpr auto Ok = S_OK;
		constexpr auto False = S_FALSE;
		constexpr auto Fail = E_FAIL;
		constexpr auto OutOfMemory = E_OUTOFMEMORY;
		constexpr auto NoInterface = E_NOINTERFACE;
	}

	namespace AccessRights
	{
		constexpr auto GenericRead = GENERIC_READ;
		constexpr auto GenericWrite = GENERIC_WRITE;
		constexpr auto EventModifyState = EVENT_MODIFY_STATE;
		constexpr auto Synchronize = SYNCHRONIZE;
	}

	constexpr auto Transparent = TRANSPARENT;

	namespace Brushes
	{
		enum
		{
			White = WHITE_BRUSH,
			Black = BLACK_BRUSH,
			Gray = GRAY_BRUSH,
			Hollow = HOLLOW_BRUSH
		};
	}

	namespace MessageBoxFlags
	{
		enum
		{
			Ok = MB_OK,
			IconError = MB_ICONERROR
		};
	}

	namespace SetWindowPosFlags
	{
		enum
		{
			NoZOrder = SWP_NOZORDER,
			NoActivate = SWP_NOACTIVATE,
			NoMove = SWP_NOMOVE,
			NoSize = SWP_NOSIZE
		};
	}

	namespace WindowStyles
	{
		enum
		{
			Child = WS_CHILD,
			ClipSiblings = WS_CLIPSIBLINGS,
			ClipChildren = WS_CLIPCHILDREN,
			Visible = WS_VISIBLE,
			OverlappedWindow = WS_OVERLAPPEDWINDOW,
			HScroll = WS_HSCROLL,
			VScroll = WS_VSCROLL,
			Border = WS_BORDER,
			DefPushButton = BS_DEFPUSHBUTTON,
			PushButton = BS_PUSHBUTTON,
			VRedraw = CS_VREDRAW,
			HRedraw = CS_HREDRAW,
			AutoCheckBox = BS_AUTOCHECKBOX,
			PushLike = BS_PUSHLIKE,
			GroupBox = BS_GROUPBOX,
			ChildWindow = WS_CHILD,
		};

		namespace Static
		{
			enum
			{
				Right = SS_RIGHT
			};
		}
	}

	constexpr auto LoWord(auto dw) noexcept -> auto
	{
		return LOWORD(dw);
	}

	constexpr auto HiWord(auto dw) noexcept -> auto
	{
		return HIWORD(dw);
	}

	void ZeroAllMemory(void* ptr, std::size_t size) noexcept
	{
		std::memset(ptr, 0, size);
	}

	constexpr auto HrFacility(Win32::HRESULT hr) noexcept -> long
	{
		return HRESULT_FACILITY(hr);
	}
	constexpr auto HrCode(Win32::HRESULT hr) noexcept -> long
	{
		return HRESULT_CODE(hr);
	}
	constexpr auto HrSeverity(Win32::HRESULT hr) noexcept -> long
	{
		return HRESULT_SEVERITY(hr);
	}
	constexpr auto HrResult(Win32::HRESULT hr) noexcept -> long
	{
		return HRESULT_CODE(hr);
	}
	constexpr auto Succeeded(Win32::HRESULT hr) noexcept -> bool
	{
		return SUCCEEDED(hr);
	}
	constexpr auto Failed(Win32::HRESULT hr) noexcept -> bool
	{
		return FAILED(hr);
	}
	constexpr auto FacilityWindows = FACILITY_WINDOWS;

	constexpr auto IdiApplication = PlatformShared::ConstexprValue<IDI_APPLICATION>{};
	constexpr auto IdcArrow = PlatformShared::ConstexprValue<IDC_ARROW>{};

	namespace FormatMessageFlags
	{
		enum
		{
			FromSystem = FORMAT_MESSAGE_FROM_SYSTEM,
			AllocateBuffer = FORMAT_MESSAGE_ALLOCATE_BUFFER,
			IgnoreInserts = FORMAT_MESSAGE_IGNORE_INSERTS
		};
	}

	namespace WindowStylesExtended
	{
		enum
		{
			WindowEdge = WS_EX_WINDOWEDGE,
			ClientEdge = WS_EX_CLIENTEDGE,
			ThickFrame = WS_THICKFRAME,
		};
	}

	namespace CreateWindowFlags
	{
		enum
		{
			UseDefault = CW_USEDEFAULT
		};
	}

	namespace  Gwlp
	{
		enum
		{
			UserData = GWLP_USERDATA
		};
	}

	namespace WindowMessages
	{
		enum : UINT
		{
			Quit = WM_QUIT,
			Create = WM_CREATE,
			NonClientCreate = WM_NCCREATE,
			NonClientDestroy = WM_NCDESTROY,
			Destroy = WM_DESTROY,
			Close = WM_CLOSE,
			Paint = WM_PAINT,
			KeyUp = WM_KEYUP,
			KeyDown = WM_KEYDOWN,
			Command = WM_COMMAND,
			Notify = WM_NOTIFY,
			DrawItem = WM_DRAWITEM,
			Size = WM_SIZE,
			WindowPosChanging = WM_WINDOWPOSCHANGING,
			Sizing = WM_SIZING,
			ExitSizeMove = WM_EXITSIZEMOVE,
			DisplayChange = WM_DISPLAYCHANGE,
			DpiChanged = WM_DPICHANGED,
			Timer = WM_TIMER,
			SetFont = WM_SETFONT,
			GetFont = WM_GETFONT,
			GetText = WM_GETTEXT,
			GetTextLength = WM_GETTEXTLENGTH,
			EraseBackground = WM_ERASEBKGND,
			MouseMove = WM_MOUSEMOVE,
			MouseLeftButtonDown = WM_LBUTTONDOWN,
			MouseLeftButtonUp = WM_LBUTTONUP,
			MouseRightButtonDown = WM_RBUTTONDOWN,
			MouseRightButtonUp = WM_RBUTTONUP,
			MouseMiddleButtonDown = WM_MBUTTONDOWN,
			MouseMiddleButtonUp = WM_MBUTTONUP,
			MouseWheel = WM_MOUSEWHEEL,
			MouseHorizontalWheel = WM_MOUSEHWHEEL,
			MouseLeave = WM_MOUSELEAVE,
			MouseHover = WM_MOUSEHOVER,
			MouseActivate = WM_MOUSEACTIVATE,
			MouseCaptureChanged = WM_CAPTURECHANGED,
			MouseNonClientLeftButtonDown = WM_NCLBUTTONDOWN,
			MouseNonClientLeftButtonUp = WM_NCLBUTTONUP,
			MouseNonClientRightButtonDown = WM_NCRBUTTONDOWN,
			ButtonClicked = BN_CLICKED,
			ButtonClick = BM_CLICK,
			LeftButtonUp = WM_LBUTTONUP,
			LeftButtonDown = WM_LBUTTONDOWN,
			CtlColorStatic = WM_CTLCOLORSTATIC,

			UnhandledException = WM_APP + 1,
			ReflectedCommand = WM_APP + 2,
			ReflectedCtlColorStatic = WM_APP + 3,
			ReflectedNotify = WM_APP + 4,
			LogMessagesAvailable = WM_APP + 5,
		};
	}

	namespace OwnerDrawTypes
	{
		enum : UINT
		{
			Menu = ODT_MENU,
			Button = ODT_BUTTON
		};
	}

	namespace WindowSizeState
	{
		enum : WPARAM
		{
			Restored = SIZE_RESTORED,
			Minimized = SIZE_MINIMIZED,
			Maximized = SIZE_MAXIMIZED
		};
	}

	namespace VirtualKey
	{
		enum : WPARAM
		{
			Escape = VK_ESCAPE,
			Left = VK_LEFT,
			Up = VK_UP,
			Right = VK_RIGHT,
			Down = VK_DOWN,
			Space = VK_SPACE,
		};
	}

	namespace PeekMessageFlags
	{
		enum
		{
			NoRemove = PM_NOREMOVE,
			Remove = PM_REMOVE,
			NoYield = PM_NOYIELD
		};
	}

	namespace ShowWindowFlags
	{
		enum
		{
			Show = SW_SHOW,
			Hide = SW_HIDE,
			ShowDefault = SW_SHOWNORMAL
		};
	}

	constexpr auto ScManagerAllAccess = SC_MANAGER_ALL_ACCESS;
	constexpr auto ServiceAllAccess = SERVICE_ALL_ACCESS;
	constexpr auto ServiceWin32OwnProcess = SERVICE_WIN32_OWN_PROCESS;
	constexpr auto ServiceDemandStart = SERVICE_DEMAND_START;
	constexpr auto ServiceErrorNormal = SERVICE_ERROR_NORMAL;
	constexpr auto ServiceAcceptStop = SERVICE_ACCEPT_STOP;
	constexpr auto ServiceAcceptShutdown = SERVICE_ACCEPT_SHUTDOWN;
	constexpr auto ServiceAcceptSessionChange = SERVICE_ACCEPT_SESSIONCHANGE;
	constexpr auto ServiceStartPending = SERVICE_START_PENDING;
	constexpr auto ServiceControlShutdown = SERVICE_CONTROL_SHUTDOWN;
	constexpr auto ServiceRunning = SERVICE_RUNNING;
	constexpr auto ServiceStopped = SERVICE_STOPPED;
	constexpr auto ServiceStopPending = SERVICE_STOP_PENDING;

	namespace ServiceControl
	{
		enum
		{
			Stop = SERVICE_CONTROL_STOP,
			Interrogate = SERVICE_CONTROL_INTERROGATE,
			SessionChange = SERVICE_CONTROL_SESSIONCHANGE,
			Shutdown = SERVICE_CONTROL_SHUTDOWN,
			PowerEvent = SERVICE_CONTROL_POWEREVENT,
		};
	}

	constexpr auto Delete = DELETE;
}