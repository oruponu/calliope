#include "model/MidiSequence.h"
#include "model/clip/MidiClip.h"
#include "support/MidiNoteTestHelpers.h"
#include "support/TrackContentTestHelpers.h"
#include <catch2/catch_test_macros.hpp>
#include <vector>

TEST_CASE("MidiClip maps content ticks to song ticks through its start and offset", "[model][clip]")
{
    const MidiClip clip{960, 1920, 480, {}};
    CHECK(clip.toSongTick(480) == 960);
    CHECK(clip.toSongTick(960) == 1440);
    CHECK(clip.toContentTick(1440) == 960);
    CHECK(clip.getEnd() == 2880);
}

TEST_CASE("MidiClip shows content from its offset up to but not including offset plus length", "[model][clip]")
{
    const MidiClip clip{960, 1920, 480, {}};
    CHECK_FALSE(clip.showsContentTick(479));
    CHECK(clip.showsContentTick(480));
    CHECK(clip.showsContentTick(2399));
    CHECK_FALSE(clip.showsContentTick(2400));
}

TEST_CASE("MidiClip converts notes and events both ways", "[model][clip]")
{
    const MidiClip clip{960, 1920, 480, {}};
    CHECK(clip.toSongNote({60, 100, 480, 240}) == MidiNote{60, 100, 960, 240});
    CHECK(clip.toContentNote({60, 100, 960, 240}) == MidiNote{60, 100, 480, 240});
    CHECK(clip.toSongEvent({.tick = 600, .data1 = 7, .data2 = 90}).tick == 1080);
    CHECK(clip.toContentEvent({.tick = 1080, .data1 = 7, .data2 = 90}).tick == 600);
}

TEST_CASE("MidiClip lists its events in song ticks and converts a list back", "[model][clip]")
{
    const MidiClip clip{960, 1920, 480, {{}, {{.tick = 600, .data1 = 7}, {.tick = 480, .data1 = 10}}}};
    const std::vector<MidiEvent> song{{.tick = 1080, .data1 = 7}, {.tick = 960, .data1 = 10}};
    CHECK(clip.songEvents() == song);
    CHECK(clip.toContentEvents(song) == clip.getContent().events);
}

TEST_CASE("A default MidiClip is empty and has no id", "[model][clip]")
{
    const MidiClip clip;
    CHECK(clip.getContent() == ClipContent{});
    CHECK(clip.getId() == ClipId{});
}

TEST_CASE("withRange and withContent keep the clip's id", "[model][clip]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    const auto& clip = seq.getTrack(0).getClips()[0];
    const auto ranged = clip.withRange(1920, 3840, 480);
    CHECK(ranged.getId() == clip.getId());
    CHECK(ranged.getStart() == 1920);
    CHECK(ranged.getLength() == 3840);
    CHECK(ranged.getContentOffset() == 480);
    const ClipContent content{.notes = {{60, 100, 0, 100}}};
    const auto filled = clip.withContent(content);
    CHECK(filled.getId() == clip.getId());
    CHECK(filled.getContent() == content);
    CHECK(filled.getStart() == clip.getStart());
}
