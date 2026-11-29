#include "engine/render/RenderTimeline.h"
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

namespace
{
constexpr double sampleRate = 48000.0;
const PlaybackSnapshot snapshot;
} // namespace

TEST_CASE("the timeline starts at the start tick", "[render-timeline]")
{
    const RenderTimeline timeline(snapshot, 0, 1920, 96000, sampleRate, {});
    CHECK(timeline.positionAt(0).ppq == Catch::Approx(0.0));
    CHECK(timeline.positionAt(0).playing);
    CHECK(timeline.positionAt(24000).ppq == Catch::Approx(1.0));
}

TEST_CASE("the time counts from the start of the song", "[render-timeline]")
{
    const RenderTimeline timeline(snapshot, 1920, 3840, 96000, sampleRate, {});
    const auto position = timeline.positionAt(0);
    CHECK(position.ppq == Catch::Approx(4.0));
    CHECK(position.timeInSamples == 96000);
    CHECK(position.seconds == Catch::Approx(2.0));
}

TEST_CASE("before the start the start tempo runs backwards", "[render-timeline]")
{
    const RenderTimeline timeline(snapshot, 1920, 3840, 96000, sampleRate, {});
    const auto position = timeline.positionAt(-12000);
    CHECK(position.ppq == Catch::Approx(3.5));
    CHECK(position.playing);
}

TEST_CASE("past the end the position stops at the end", "[render-timeline]")
{
    const RenderTimeline timeline(snapshot, 0, 1920, 96000, sampleRate, {});
    CHECK(timeline.positionAt(95999).playing);
    CHECK(timeline.positionAt(96000).ppq == Catch::Approx(4.0));
    CHECK(!timeline.positionAt(96000).playing);
    CHECK(timeline.positionAt(200000).ppq == Catch::Approx(4.0));
    CHECK(!timeline.positionAt(200000).playing);
}

TEST_CASE("an export neither loops nor records but gives the loop range", "[render-timeline]")
{
    const RenderTimeline timeline(snapshot, 0, 1920, 96000, sampleRate, LoopRange{true, 960, 1920});
    const auto position = timeline.positionAt(0);
    CHECK(!position.looping);
    CHECK(!position.recording);
    REQUIRE(position.loopPoints.has_value());
    CHECK(position.loopPoints->startPpq == Catch::Approx(2.0));
    CHECK(position.loopPoints->endPpq == Catch::Approx(4.0));
}
