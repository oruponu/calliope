#include "model/MidiSequence.h"
#include "model/clip/ClipCoverage.h"
#include "model/clip/ClipLimits.h"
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

TEST_CASE("A clip stops growing where the next clip starts", "[model][clip]")
{
    const MidiClip clip{0, 480, 0, {.notes = {{60, 100, 960, 960}}}};
    CHECK(ClipCoverage::covering(clip, TimelineMap{}, {.latestEnd = 1440}) == ClipRange{0, 1440, 0, 0});
}

TEST_CASE("A clip stops growing forward where the previous clip ends", "[model][clip]")
{
    const MidiClip clip{1440, 480, 960, {.notes = {{60, 100, 480, 100}}}};
    CHECK(ClipCoverage::covering(clip, TimelineMap{}, {.earliestStart = 480}) == ClipRange{480, 1440, 0, 0});
}

TEST_CASE("Limits inside the clip's range do not shrink it", "[model][clip]")
{
    const MidiClip clip{1920, 1920, 480, {.notes = {{60, 100, 0, 100}, {62, 100, 3000, 100}}}};
    CHECK(ClipCoverage::covering(clip, TimelineMap{}, {.earliestStart = 2000, .latestEnd = 3000}) ==
          ClipRange{1920, 1920, 480, 0});
}

TEST_CASE("Limits come from the clips before and after, not from overlapping ones", "[model][clip]")
{
    MidiSequence seq;
    seq.addTrack();
    seq.addClip(0, MidiClip{0, 1920, 0, {}});
    seq.addClip(0, MidiClip{960, 1920, 0, {}});
    seq.addClip(0, MidiClip{3840, 1920, 0, {}});
    const auto& clips = seq.getTrack(0).getClips();
    const auto second = ClipCoverage::limitsFor(clips[1], clips);
    CHECK(second.earliestStart == 0);
    CHECK(second.latestEnd == 3840);
    const auto third = ClipCoverage::limitsFor(clips[2], clips);
    CHECK(third.earliestStart == 2880);
    CHECK(third.latestEnd == std::numeric_limits<int>::max());
}
