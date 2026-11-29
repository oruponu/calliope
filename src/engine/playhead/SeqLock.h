#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <optional>
#include <type_traits>

// One writer at a time (callers serialise writers); readers never wait or allocate. T must be trivially copyable. The
// value is held in relaxed atomic 64-bit words so that a torn read is not a data race.
template <typename T> class SeqLock
{
public:
    static_assert(std::is_trivially_copyable_v<T>);
    static_assert(std::is_default_constructible_v<T>);
    static_assert(std::atomic<std::uint64_t>::is_always_lock_free);

    static constexpr int maxReadAttempts = 4;

    SeqLock()
    {
        const T initial{};
        std::array<std::uint64_t, wordCount> buffer{};
        std::memcpy(buffer.data(), &initial, sizeof(T));
        for (std::size_t i = 0; i < wordCount; ++i)
            words[i].store(buffer[i], std::memory_order_relaxed);
    }

    void write(const T& value)
    {
        std::array<std::uint64_t, wordCount> buffer{};
        std::memcpy(buffer.data(), &value, sizeof(T));

        const auto current = sequence.load(std::memory_order_relaxed);
        sequence.store(current + 1, std::memory_order_relaxed);
        std::atomic_thread_fence(std::memory_order_release);
        for (std::size_t i = 0; i < wordCount; ++i)
            words[i].store(buffer[i], std::memory_order_relaxed);
        sequence.store(current + 2, std::memory_order_release);
    }

    // nullopt when every attempt overlapped a write (a writer preempted mid-write must not stall the reader).
    std::optional<T> tryRead() const
    {
        for (int attempt = 0; attempt < maxReadAttempts; ++attempt)
        {
            const auto before = sequence.load(std::memory_order_acquire);
            if ((before & 1) != 0)
                continue;

            std::array<std::uint64_t, wordCount> buffer{};
            for (std::size_t i = 0; i < wordCount; ++i)
                buffer[i] = words[i].load(std::memory_order_relaxed);
            std::atomic_thread_fence(std::memory_order_acquire);

            if (sequence.load(std::memory_order_relaxed) != before)
                continue;

            T value;
            std::memcpy(&value, buffer.data(), sizeof(T));
            return value;
        }
        return std::nullopt;
    }

private:
    static constexpr std::size_t wordCount = (sizeof(T) + 7) / 8;

    std::atomic<std::uint64_t> sequence{0};
    std::array<std::atomic<std::uint64_t>, wordCount> words{};
};
