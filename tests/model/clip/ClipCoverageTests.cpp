#include "model/clip/ClipCoverage.h"
#include "model/timeline/TimelineMap.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("coveringLength gives an empty clip one bar", "[model][clip]")
{
    CHECK(ClipCoverage::coveringLength(MidiClip{0, 0, 0, {}}, TimelineMap{}) == 1920);
}

TEST_CASE("coveringLength reaches the end of the bar holding the last note's end", "[model][clip]")
{
    CHECK(ClipCoverage::coveringLength(MidiClip{0, 0, 0, {.notes = {{60, 100, 0, 1920}}}}, TimelineMap{}) == 1920);
    CHECK(ClipCoverage::coveringLength(MidiClip{0, 0, 0, {.notes = {{60, 100, 0, 1921}}}}, TimelineMap{}) == 3840);
}

TEST_CASE("coveringLength counts an event at a bar line into that bar", "[model][clip]")
{
    CHECK(ClipCoverage::coveringLength(MidiClip{0, 0, 0, {.events = {{.tick = 1920, .data1 = 7, .data2 = 1}}}},
                                       TimelineMap{}) == 3840);
}

TEST_CASE("coveringLength never shrinks a clip", "[model][clip]")
{
    CHECK(ClipCoverage::coveringLength(MidiClip{0, 7680, 0, {.notes = {{60, 100, 0, 100}}}}, TimelineMap{}) == 7680);
}

TEST_CASE("coveringLength follows a time signature change", "[model][clip]")
{
    TimelineMap timeline;
    timeline.setTimeSignatureChanges({{0, 4, 4}, {1920, 3, 4}});
    CHECK(ClipCoverage::coveringLength(MidiClip{0, 0, 0, {.notes = {{60, 100, 1920, 100}}}}, timeline) == 3360);
}
