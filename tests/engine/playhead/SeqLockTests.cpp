#include "engine/playhead/SeqLock.h"
#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <thread>

namespace
{
struct Pair
{
    std::int64_t a = 0;
    std::int64_t b = 0;
    bool operator==(const Pair&) const = default;
};
} // namespace

TEST_CASE("a seqlock reads back what was written", "[engine][playhead]")
{
    SeqLock<Pair> lock;
    CHECK(lock.tryRead() == Pair{0, 0});
    lock.write(Pair{1, 2});
    CHECK(lock.tryRead() == Pair{1, 2});
}

TEST_CASE("a seqlock never returns a torn value", "[engine][playhead]")
{
    SeqLock<Pair> lock;
    std::thread writer(
        [&lock]
        {
            for (std::int64_t i = 1; i <= 200000; ++i)
                lock.write(Pair{i, -i});
        });

    for (;;)
    {
        const auto value = lock.tryRead();
        if (value)
        {
            CHECK(value->a == -value->b);
            if (value->a == 200000)
                break;
        }
    }
    writer.join();
}

TEST_CASE("a seqlock starts from a default constructed value", "[engine][playhead]")
{
    struct Defaults
    {
        int a = 7;
        double b = 2.5;
        bool operator==(const Defaults&) const = default;
    };
    SeqLock<Defaults> lock;
    CHECK(lock.tryRead() == Defaults{});
}
