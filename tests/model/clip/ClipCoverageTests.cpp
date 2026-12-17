#include "model/clip/ClipCoverage.h"
#include "model/clip/ClipRange.h"
#include "model/timeline/TimelineMap.h"
#include <catch2/catch_test_macros.hpp>
#include <limits>

TEST_CASE("An empty clip covers the bar holding its start", "[model][clip]")
{
    CHECK(ClipCoverage::covering(MidiClip{0, 0, 0, {}}, TimelineMap{}) == ClipRange{0, 1920, 0, 0});
    CHECK(ClipCoverage::covering(MidiClip{2000, 0, 0, {}}, TimelineMap{}) == ClipRange{2000, 1840, 0, 0});
}

TEST_CASE("A clip grows back to the end of the bar holding its last content", "[model][clip]")
{
    CHECK(ClipCoverage::covering(MidiClip{0, 1920, 0, {.notes = {{60, 100, 2000, 100}}}}, TimelineMap{}) ==
          ClipRange{0, 3840, 0, 0});
}

TEST_CASE("A note's last sounding tick decides the bar it reaches", "[model][clip]")
{
    CHECK(ClipCoverage::covering(MidiClip{0, 0, 0, {.notes = {{60, 100, 0, 1920}}}}, TimelineMap{}).length == 1920);
    CHECK(ClipCoverage::covering(MidiClip{0, 0, 0, {.notes = {{60, 100, 0, 1921}}}}, TimelineMap{}).length == 3840);
}

TEST_CASE("An event at a bar line counts into that bar", "[model][clip]")
{
    CHECK(ClipCoverage::covering(MidiClip{0, 0, 0, {.events = {{.tick = 1920, .data1 = 7, .data2 = 1}}}}, TimelineMap{})
              .length == 3840);
}

TEST_CASE("A clip grows forward to the start of the bar holding its first content", "[model][clip]")
{
    CHECK(ClipCoverage::covering(MidiClip{3840, 1920, 1920, {.notes = {{60, 100, 0, 100}}}}, TimelineMap{}) ==
          ClipRange{1920, 3840, 0, 0});
}

TEST_CASE("Growing forward past the content start shifts the content", "[model][clip]")
{
    const MidiClip clip{3840, 1920, 480, {.notes = {{60, 100, 0, 100}}}};
    const auto range = ClipCoverage::covering(clip, TimelineMap{});
    CHECK(range == ClipRange{1920, 3840, 0, 1440});
    CHECK(range.start + (0 + range.contentShift - range.contentOffset) == clip.toSongTick(0));
}

TEST_CASE("A clip never shrinks", "[model][clip]")
{
    CHECK(ClipCoverage::covering(MidiClip{0, 7680, 0, {.notes = {{60, 100, 1920, 100}}}}, TimelineMap{}) ==
          ClipRange{0, 7680, 0, 0});
}

TEST_CASE("Coverage follows a time signature change", "[model][clip]")
{
    TimelineMap timeline;
    timeline.setTimeSignatureChanges({{0, 4, 4}, {1920, 3, 4}});
    CHECK(ClipCoverage::covering(MidiClip{0, 0, 0, {.notes = {{60, 100, 1920, 100}}}}, timeline).length == 3360);
}

TEST_CASE("A clip whose content lies inside keeps its range", "[model][clip]")
{
    CHECK(ClipCoverage::covering(MidiClip{480, 960, 0, {.notes = {{60, 100, 0, 100}}}}, TimelineMap{}) ==
          ClipRange{480, 960, 0, 0});
}

TEST_CASE("An empty clip with a length keeps it", "[model][clip]")
{
    CHECK(ClipCoverage::covering(MidiClip{480, 480, 0, {}}, TimelineMap{}) == ClipRange{480, 480, 0, 0});
}

TEST_CASE("Content past the end of a short clip grows it to the end of that bar", "[model][clip]")
{
    CHECK(ClipCoverage::covering(MidiClip{480, 960, 0, {.notes = {{60, 100, 960, 100}}}}, TimelineMap{}) ==
          ClipRange{480, 1440, 0, 0});
}

TEST_CASE("Content in a bar that ends past the largest int grows the clip up to the largest int", "[model][clip]")
{
    CHECK(ClipCoverage::covering(MidiClip{0, 0, 0, {.notes = {{127, 0, 2147483646, 1}}}}, TimelineMap{}) ==
          ClipRange{0, std::numeric_limits<int>::max(), 0, 0});
}
