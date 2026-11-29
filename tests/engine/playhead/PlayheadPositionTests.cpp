#include "engine/playhead/PlayheadPosition.h"
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

namespace
{
constexpr double sampleRate = 48000.0;

PlaybackSnapshot makeSnapshot()
{
    PlaybackSnapshot s;
    s.tempoChanges = {{0, 120.0}, {1920, 60.0}};
    s.timeSignatureChanges = {{0, 4, 4}, {1920, 3, 4}};
    return s;
}

PlayheadPosition positionAt(double tick)
{
    return playheadPositionAt(makeSnapshot(), tick, sampleRate, {}, {});
}
} // namespace

TEST_CASE("a tick before any change takes the first tempo and time signature", "[engine][playhead]")
{
    const auto position = positionAt(960.0);
    CHECK(position.ppq == Catch::Approx(2.0));
    CHECK(position.bpm == Catch::Approx(120.0));
    CHECK(position.numerator == 4);
    CHECK(position.denominator == 4);
    CHECK(position.barStartPpq == Catch::Approx(0.0));
    CHECK(position.seconds == Catch::Approx(1.0));
    CHECK(position.timeInSamples == 48000);
}

TEST_CASE("seconds add up across a tempo change", "[engine][playhead]")
{
    const auto position = positionAt(2400.0);
    CHECK(position.ppq == Catch::Approx(5.0));
    CHECK(position.bpm == Catch::Approx(60.0));
    CHECK(position.seconds == Catch::Approx(3.0));
    CHECK(position.timeInSamples == 144000);
}

TEST_CASE("bars follow a time signature change", "[engine][playhead]")
{
    const auto first = positionAt(2400.0);
    CHECK(first.numerator == 3);
    CHECK(first.denominator == 4);
    CHECK(first.barStartPpq == Catch::Approx(4.0));
    CHECK(positionAt(3360.0).barStartPpq == Catch::Approx(7.0));
}

TEST_CASE("a fractional tick keeps its fraction", "[engine][playhead]")
{
    const auto position = positionAt(960.5);
    CHECK(position.ppq == Catch::Approx(960.5 / 480.0));
    CHECK(position.barStartPpq == Catch::Approx(0.0));
}

TEST_CASE("a tick before zero runs the first tempo backwards", "[engine][playhead]")
{
    const auto position = positionAt(-240.0);
    CHECK(position.ppq == Catch::Approx(-0.5));
    CHECK(position.seconds == Catch::Approx(-0.25));
    CHECK(position.timeInSamples == -12000);
    CHECK(position.bpm == Catch::Approx(120.0));
    CHECK(position.numerator == 4);
    CHECK(position.denominator == 4);
    CHECK(position.barStartPpq == Catch::Approx(-4.0));
}

TEST_CASE("an empty timeline is 120 BPM in 4/4", "[engine][playhead]")
{
    const auto position = playheadPositionAt(PlaybackSnapshot{}, 1920.0, sampleRate, {}, {});
    CHECK(position.bpm == Catch::Approx(120.0));
    CHECK(position.numerator == 4);
    CHECK(position.denominator == 4);
    CHECK(position.barStartPpq == Catch::Approx(4.0));
    CHECK(position.seconds == Catch::Approx(2.0));
}

TEST_CASE("loop points are given for a range whether or not the loop is on", "[engine][playhead]")
{
    const auto snapshot = makeSnapshot();
    const auto ranged = playheadPositionAt(snapshot, 0.0, sampleRate, {}, LoopRange{false, 960, 1920});
    CHECK(ranged.loopPoints == PlayheadLoopPoints{2.0, 4.0});
    const auto empty = playheadPositionAt(snapshot, 0.0, sampleRate, {}, LoopRange{true, 960, 960});
    CHECK(!empty.loopPoints);
}

TEST_CASE("transport flags pass through", "[engine][playhead]")
{
    const auto snapshot = makeSnapshot();
    const auto all = playheadPositionAt(snapshot, 0.0, sampleRate, TransportFlags{true, true, true}, {});
    CHECK(all.playing);
    CHECK(all.recording);
    CHECK(all.looping);
    const auto none = playheadPositionAt(snapshot, 0.0, sampleRate, {}, {});
    CHECK(!none.playing);
    CHECK(!none.recording);
    CHECK(!none.looping);
}
