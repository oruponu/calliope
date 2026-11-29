#include "engine/playhead/ToPositionInfo.h"
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("a position info carries every field of the position", "[engine][playhead]")
{
    PlayheadPosition position;
    position.ppq = 2.5;
    position.barStartPpq = 2.0;
    position.bpm = 90.0;
    position.numerator = 3;
    position.denominator = 4;
    position.seconds = 1.5;
    position.timeInSamples = 72000;
    position.playing = true;
    position.recording = true;
    position.looping = true;
    position.loopPoints = PlayheadLoopPoints{1.0, 3.0};

    const auto info = toPositionInfo(position);

    CHECK(*info.getPpqPosition() == Catch::Approx(2.5));
    CHECK(*info.getPpqPositionOfLastBarStart() == Catch::Approx(2.0));
    CHECK(*info.getBpm() == Catch::Approx(90.0));
    CHECK(info.getTimeSignature()->numerator == 3);
    CHECK(info.getTimeSignature()->denominator == 4);
    CHECK(*info.getTimeInSeconds() == Catch::Approx(1.5));
    CHECK(*info.getTimeInSamples() == 72000);
    CHECK(info.getIsPlaying());
    CHECK(info.getIsRecording());
    CHECK(info.getIsLooping());
    CHECK(info.getLoopPoints()->ppqStart == Catch::Approx(1.0));
    CHECK(info.getLoopPoints()->ppqEnd == Catch::Approx(3.0));
}

TEST_CASE("a position info without loop points has none", "[engine][playhead]")
{
    const auto info = toPositionInfo(PlayheadPosition{});
    CHECK(!info.getLoopPoints().hasValue());
    CHECK(!info.getIsPlaying());
}
