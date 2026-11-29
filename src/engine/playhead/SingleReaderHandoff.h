#pragma once

#include <algorithm>
#include <atomic>
#include <memory>
#include <vector>

// Hands immutable values from one publishing thread to one reader thread. The reader never waits, allocates or frees:
// what acquire returns stays alive until the reader's next acquire, and the publisher frees the rest on its next
// publish.
template <typename T> class SingleReaderHandoff
{
public:
    static_assert(std::atomic<const T*>::is_always_lock_free);

    // Publishing thread only; nullptr allowed.
    void publish(std::shared_ptr<const T> value)
    {
        const T* pointer = value.get();
        if (pointer != nullptr && pointer != published.load())
            kept.push_back(std::move(value));
        published.store(pointer);

        const T* currentlyPublished = published.load();
        const T* currentlyInUse = inUse.load();
        std::erase_if(kept, [&](const std::shared_ptr<const T>& entry)
                      { return entry.get() != currentlyPublished && entry.get() != currentlyInUse; });
    }

    // Reader thread only.
    const T* acquire()
    {
        for (;;)
        {
            const T* candidate = published.load();
            inUse.store(candidate);
            if (published.load() == candidate)
                return candidate;
        }
    }

private:
    std::atomic<const T*> published{nullptr};
    std::atomic<const T*> inUse{nullptr};
    std::vector<std::shared_ptr<const T>> kept;
};
