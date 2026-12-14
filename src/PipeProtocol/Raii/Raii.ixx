export module PipeProtocol:Raii;
import std;
import Win32;
import :Error;

export namespace Raii
{
	template<auto VDeleteFn>
	struct Deleter
	{
		static constexpr void operator()(auto handle) noexcept
		{
			VDeleteFn(handle);
		}
	};
	template<typename T, auto VDeleter>
	using UniquePtr = std::unique_ptr<T, Deleter<VDeleter>>;
	template<typename T, auto VDeleter>
	using IndirectUniquePtr = std::unique_ptr<std::remove_pointer_t<T>, Deleter<VDeleter>>;

	using ServiceUniquePtr = IndirectUniquePtr<Win32::SC_HANDLE, Win32::CloseServiceHandle>;
	using HandleUniquePtr = IndirectUniquePtr<Win32::HANDLE, Win32::CloseHandle>;
	using EnvironmentUniquePtr = UniquePtr<void, Win32::CloseHandle>;
	using HkeyUniquePtr = IndirectUniquePtr<Win32::HKEY, Win32::RegCloseKey>;
	using HwndUniquePtr = IndirectUniquePtr<Win32::HWND, Win32::DestroyWindow>;
	using FontUniquePtr = IndirectUniquePtr<Win32::HFONT, Win32::DeleteObject>;
	using Brush = IndirectUniquePtr<Win32::HBRUSH, Win32::DeleteObject>;
}

export namespace Raii
{
	class Win32Handle
	{
	public:
		~Win32Handle()
		{
			Close();
		}
		Win32Handle() noexcept = default;
		Win32Handle(Win32::HANDLE handle) noexcept
			: m_handle(handle)
		{}

		Win32Handle(const Win32Handle&) = delete;
		Win32Handle& operator=(const Win32Handle&) = delete;

		explicit Win32Handle(Win32Handle&& other) noexcept
			: m_handle(std::exchange(other.m_handle, nullptr))
		{}
		auto operator=(Win32Handle&& other) noexcept -> Win32Handle&
		{
			if (this != &other)
			{
				Close();
				m_handle = std::exchange(other.m_handle, nullptr);
			}
			return *this;
		}

		void Close() noexcept
		{
			if (IsValid())
			{
				Win32::CloseHandle(m_handle);
				m_handle = nullptr;
			}
		}

		[[nodiscard]]
		constexpr auto IsValid() const noexcept -> bool
		{
			return m_handle != nullptr and m_handle != Win32::InvalidHandleValue;
		}

		[[nodiscard]]
		constexpr operator bool() const noexcept
		{
			return IsValid();
		}

		[[nodiscard]]
		constexpr auto get() const noexcept -> Win32::HANDLE
		{
			return m_handle;
		}

		constexpr void reset(Win32::HANDLE handle = nullptr) noexcept
		{
			if (m_handle == handle)
				return;
			CloseHandle(m_handle);
			m_handle = handle;
		}

		void SetInheritance(bool inherit)
		{
			SetInheritance(m_handle, inherit);
		}

		static void SetInheritance(Win32::HANDLE handle, bool inherit)
		{
			if (handle == nullptr or handle == Win32::InvalidHandleValue)
				throw Error::RuntimeError{ "Invalid handle" };
			auto succeeded = Win32::SetHandleInformation(handle, Win32::HandleFlags::Inherit, inherit ? Win32::HandleFlags::Inherit : 0);
			if (not succeeded)
				throw Error::Win32Error{ Win32::GetLastError(), "Failed to set handle inheritance" };
		}

		[[nodiscard]]
		auto Duplicate() const -> Win32Handle
		{
			return DuplicateHandle(m_handle);
		}

		[[nodiscard]]
		static auto DuplicateHandle(Win32::HANDLE handle) -> Win32Handle
		{
			if (not handle)
				return {};
			if (handle == Win32::InvalidHandleValue)
				return Win32Handle{Win32::InvalidHandleValue};

			auto duplicatedHandle = Win32::HANDLE{};
			auto succeeded = Win32::DuplicateHandle(
				Win32::GetCurrentProcess(),
				handle,
				Win32::GetCurrentProcess(),
				&duplicatedHandle,
				0,
				false,
				Win32::DuplicateHandleFlags::SameAccess
			);
			if (not succeeded)
				throw Error::Win32Error{ Win32::GetLastError(), "Failed to duplicate handle" };
			return Win32Handle{ duplicatedHandle };
		}

		[[nodiscard]]
		constexpr auto operator==(const Win32Handle& other) const noexcept -> bool
		{
			return m_handle == other.m_handle;
		}

		[[nodiscard]]
		constexpr auto operator==(Win32::HANDLE other) const noexcept -> bool
		{
			return m_handle == other;
		}

	private:
		Win32::HANDLE m_handle = nullptr;
	};
}