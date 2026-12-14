export module PipeProtocol:Util.CircularBuffer;
import std;

export namespace Util
{
	template<typename T, unsigned N>
	struct CircularBuffer
	{
		static_assert(N > 0, "CircularBuffer capacity must be greater than zero.");

		// Once full, adding a value replaces the oldest entry.
		auto Add(this auto&& self, std::convertible_to<T> auto&& value) -> decltype(self)
		{
			if (self.IsFull())
			{
				*self.m_data[self.m_front] = value;
				self.m_front = self.GetIndex(1);
			}
			else
			{
				self.m_data[self.GetIndex(self.m_size)].emplace(std::forward<decltype(value)>(value));
				++self.m_size;
			}
			return self;
		}

		auto back() const -> std::optional<T>
		{
			if (m_size == 0)
				return std::nullopt;
			return m_data[GetIndex(m_size - 1)];
		}

		auto PopFront() -> std::optional<T>
		{
			if (m_size == 0)
				return std::nullopt;

			auto value = std::move(m_data[m_front]);
			m_data[m_front].reset();
			m_front = GetIndex(1);
			--m_size;
			return value;
		}

		auto PopBack() -> std::optional<T>
		{
			if (m_size == 0)
				return std::nullopt;

			auto& back = m_data[GetIndex(m_size - 1)];
			auto value = std::move(back);
			back.reset();
			--m_size;
			return value;
		}

		auto IsFull() const noexcept -> bool
		{
			return m_size == N;
		}

		auto GetAll() const -> std::vector<T>
		{
			auto result = std::vector<T>{};
			result.reserve(m_size);
			for (auto i = 0sz; i < m_size; ++i)
				result.push_back(*m_data[GetIndex(i)]);
			return result;
		}

		auto Clear() noexcept -> void
		{
			for (auto i = 0sz; i < m_size; ++i)
				m_data[GetIndex(i)].reset();
			m_front = 0;
			m_size = 0;
		}

	private:
		auto GetIndex(std::size_t offset) const noexcept -> std::size_t
		{
			return (m_front + offset) % N;
		}

		std::array<std::optional<T>, N> m_data{};
		std::size_t m_front = 0;
		std::size_t m_size = 0;
	};
}
