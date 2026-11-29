#include "engine/render/TailTracker.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("the tail ends after half a second of silence", "[tail]")
{
    TailTracker tracker(48000.0);

    CHECK_FALSE(tracker.feed(0.0f, 23999));
    CHECK(tracker.feed(0.0f, 1));
}

TEST_CASE("sound restarts the silent stretch", "[tail]")
{
    TailTracker tracker(48000.0);

    CHECK_FALSE(tracker.feed(0.0f, 20000));
    CHECK_FALSE(tracker.feed(0.5f, 100));
    CHECK_FALSE(tracker.feed(0.0f, 23999));
    CHECK(tracker.feed(0.0f, 1));
}

TEST_CASE("a level just under the threshold counts as silence", "[tail]")
{
    TailTracker tracker(48000.0);

    CHECK(tracker.feed(3.0e-5f, 24000));
}

TEST_CASE("a tail that never falls silent ends after ten seconds", "[tail]")
{
    TailTracker tracker(48000.0);

    CHECK_FALSE(tracker.feed(0.5f, 480000 - 1));
    CHECK(tracker.feed(0.5f, 1));
}
