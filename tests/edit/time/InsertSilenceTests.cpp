#include "edit/time/InsertSilence.h"
#include "model/SequenceContentsRules.h"
#include "model/clip/ClipId.h"
#include "model/clip/MidiClip.h"
#include "model/controller/ControllerRamps.h"
#include "support/ChordStringMaker.h"
#include "support/KeySignatureStringMaker.h"
#include "support/MetaEventStringMaker.h"
#include "support/MidiEventTestHelpers.h"
#include "support/MidiNoteTestHelpers.h"
#include "support/SysExEventStringMaker.h"
#include "support/TempoStringMaker.h"
#include "support/TimeSignatureStringMaker.h"
#include "support/TimedContentsTestHelpers.h"
#include <catch2/catch_test_macros.hpp>
#include <limits>

using TimedContentsTest::setEvents;
using TimedContentsTest::setNotes;
using TimedContentsTest::songEventsOf;
using TimedContentsTest::songNotesOf;
using TimedContentsTest::withIds;

namespace
{
constexpr int intMax = std::numeric_limits<int>::max();

TimedContents song()
{
    TimedContents contents;
    contents.ticksPerQuarterNote = 480;
    contents.tempoChanges = {{0, 120.0}};
    contents.timeSignatureChanges = {{0, 4, 4}};
    contents.tracks.push_back({});
    return contents;
}

MidiEvent cc(int tick, int number, int value, bool ramp = true)
{
    return {MidiEvent::Type::ControlChange, tick, number, value, ramp};
}

MidiEvent pb(int tick, int value)
{
    return {MidiEvent::Type::PitchBend, tick, value, 0, true};
}

MidiEvent pc(int tick, int program)
{
    return {MidiEvent::Type::ProgramChange, tick, program, 0, false};
}
} // namespace

TEST_CASE("items at and after the start move back by the inserted length", "[time][insert]")
{
    auto before = song();
    before.tempoChanges = {{0, 120.0}, {1920, 100.0}};
    before.timeSignatureChanges = {{0, 4, 4}, {1920, 3, 4}};
    before.keySignatureChanges = {{1920, 2, false}};
    before.chordChanges = {ChordChange::noChord(1920)};
    before.metaEvents = {{1919, 0x01, {'a'}}, {1920, 0x01, {'b'}}};
    auto& track = before.tracks[0];
    setNotes(track, {{60, 1, 1919, 1}, {62, 100, 1920, 100}});
    setEvents(track, {pc(1919, 1), pc(1920, 2)});
    track.sysExEvents = {{1919, {0x01}}, {1920, {0x02}}};
    track.metaEvents = {{1919, 0x06, {'x'}}, {1920, 0x06, {'y'}}};

    const auto after = insertSilence(before, 1920, 3840);

    REQUIRE(after);
    CHECK(after->tempoChanges == std::vector<TempoChange>{{0, 120.0}, {3840, 100.0}});
    CHECK(after->timeSignatureChanges == std::vector<TimeSignatureChange>{{0, 4, 4}, {3840, 3, 4}});
    CHECK(after->keySignatureChanges == std::vector<KeySignatureChange>{{3840, 2, false}});
    CHECK(after->chordChanges == std::vector<ChordChange>{ChordChange::noChord(3840)});
    CHECK(after->metaEvents == std::vector<MetaEvent>{{1919, 0x01, {'a'}}, {3840, 0x01, {'b'}}});
    const auto& moved = after->tracks[0];
    CHECK(songNotesOf(moved) == std::vector<MidiNote>{{60, 1, 1919, 1}, {62, 100, 3840, 100}});
    CHECK(songEventsOf(moved) == std::vector<MidiEvent>{pc(1919, 1), pc(3840, 2)});
    CHECK(moved.sysExEvents == std::vector<SysExEvent>{{1919, {0x01}}, {3840, {0x02}}});
    CHECK(moved.metaEvents == std::vector<MetaEvent>{{1919, 0x06, {'x'}}, {3840, 0x06, {'y'}}});
    CHECK(SequenceContentsRules::accepts(TimedContentsTest::toSequenceContents(*after)));
}

TEST_CASE("a note across the start ends at the start", "[time][insert]")
{
    auto before = song();
    setNotes(before.tracks[0], {{60, 100, 960, 1920}, {62, 100, 960, 960}});

    const auto after = insertSilence(before, 1920, 3840);

    REQUIRE(after);
    CHECK(songNotesOf(after->tracks[0]) == std::vector<MidiNote>{{60, 100, 960, 960}, {62, 100, 960, 960}});
}

TEST_CASE("the inserted span keeps the sustain pedal down", "[time][insert]")
{
    auto before = song();
    setEvents(before.tracks[0], {cc(0, 64, 127, false), cc(2400, 64, 0, false)});

    const auto after = insertSilence(before, 1920, 3840);

    REQUIRE(after);
    CHECK(songEventsOf(after->tracks[0]) == std::vector<MidiEvent>{cc(0, 64, 127, false), cc(4320, 64, 0, false)});
}

TEST_CASE("a line across the start is held flat through the inserted span", "[time][insert]")
{
    auto before = song();
    setEvents(before.tracks[0], {cc(0, 7, 0), cc(3840, 7, 100), pb(0, 0), pb(3840, 16000)});

    const auto after = insertSilence(before, 1920, 3840);

    REQUIRE(after);
    std::vector<MidiEvent> volume;
    std::vector<MidiEvent> bend;
    for (const auto& e : songEventsOf(after->tracks[0]))
        (e.type == MidiEvent::Type::ControlChange ? volume : bend).push_back(e);
    auto restartedBend = pb(3840, 8000);
    restartedBend.ramp = false;
    CHECK(volume == std::vector<MidiEvent>{cc(0, 7, 0), cc(1919, 7, 50), cc(3840, 7, 50, false), cc(5760, 7, 100)});
    CHECK(bend == std::vector<MidiEvent>{pb(0, 0), pb(1919, 8000), restartedBend, pb(5760, 16000)});
}

TEST_CASE("a line ending at the start is not stretched", "[time][insert]")
{
    auto before = song();
    setEvents(before.tracks[0], {cc(0, 7, 0), cc(1920, 7, 100)});

    const auto after = insertSilence(before, 1920, 3840);

    REQUIRE(after);
    CHECK(songEventsOf(after->tracks[0]) == std::vector<MidiEvent>{cc(0, 7, 0), cc(1919, 7, 100), cc(3840, 7, 100)});
}

TEST_CASE("a line starting at the start begins after the inserted span", "[time][insert]")
{
    auto before = song();
    setEvents(before.tracks[0], {cc(0, 7, 30), cc(1920, 7, 30), cc(3840, 7, 100)});

    const auto after = insertSilence(before, 1920, 3840);

    REQUIRE(after);
    CHECK(songEventsOf(after->tracks[0]) == std::vector<MidiEvent>{cc(0, 7, 30), cc(3840, 7, 30), cc(5760, 7, 100)});
}

TEST_CASE("a flat line across the start gets no extra points", "[time][insert]")
{
    auto before = song();
    setEvents(before.tracks[0], {cc(0, 7, 40), cc(3840, 7, 40)});

    const auto after = insertSilence(before, 1920, 3840);

    REQUIRE(after);
    CHECK(songEventsOf(after->tracks[0]) == std::vector<MidiEvent>{cc(0, 7, 40), cc(5760, 7, 40)});
}

TEST_CASE("inserting at the song start keeps the settings of tick 0 there", "[time][insert]")
{
    auto before = song();
    before.keySignatureChanges = {{0, 2, false}};
    before.chordChanges = {ChordChange::noChord(0)};
    before.metaEvents = {{0, 0x02, {'c'}}, {0, 0x05, {'l'}}};
    auto& track = before.tracks[0];
    setNotes(track, {{60, 100, 0, 480}});
    setEvents(track, {pc(0, 5)});
    track.sysExEvents = {{0, {0x01}}};
    track.metaEvents = {{0, 0x04, {'n'}}, {0, 0x06, {'m'}}};

    const auto after = insertSilence(before, 0, 1920);

    REQUIRE(after);
    CHECK(after->tempoChanges == std::vector<TempoChange>{{0, 120.0}, {1920, 120.0}});
    CHECK(after->timeSignatureChanges == std::vector<TimeSignatureChange>{{0, 4, 4}, {1920, 4, 4}});
    CHECK(after->keySignatureChanges == std::vector<KeySignatureChange>{{1920, 2, false}});
    CHECK(after->chordChanges == std::vector<ChordChange>{ChordChange::noChord(1920)});
    CHECK(after->metaEvents == std::vector<MetaEvent>{{0, 0x02, {'c'}}, {1920, 0x05, {'l'}}});
    const auto& moved = after->tracks[0];
    CHECK(songNotesOf(moved) == std::vector<MidiNote>{{60, 100, 1920, 480}});
    CHECK(songEventsOf(moved) == std::vector<MidiEvent>{pc(1920, 5)});
    CHECK(moved.sysExEvents == std::vector<SysExEvent>{{0, {0x01}}});
    CHECK(moved.metaEvents == std::vector<MetaEvent>{{0, 0x04, {'n'}}, {1920, 0x06, {'m'}}});
    CHECK(SequenceContentsRules::accepts(TimedContentsTest::toSequenceContents(*after)));
}

TEST_CASE("inserting at the song start keeps meta events in tick order", "[time][insert]")
{
    auto before = song();
    before.metaEvents = {{0, 0x05, {'l'}}, {0, 0x02, {'c'}}};
    before.tracks[0].metaEvents = {{0, 0x06, {'m'}}, {0, 0x04, {'i'}}};

    const auto after = insertSilence(before, 0, 1920);

    REQUIRE(after);
    CHECK(after->metaEvents == std::vector<MetaEvent>{{0, 0x02, {'c'}}, {1920, 0x05, {'l'}}});
    CHECK(after->tracks[0].metaEvents == std::vector<MetaEvent>{{0, 0x04, {'i'}}, {1920, 0x06, {'m'}}});
    CHECK(SequenceContentsRules::accepts(TimedContentsTest::toSequenceContents(*after)));
}

TEST_CASE("inserting at the song start moves a line with its clip", "[time][insert]")
{
    auto before = song();
    setEvents(before.tracks[0], {cc(0, 7, 0), cc(1920, 7, 100)});

    const auto after = insertSilence(before, 0, 1920);

    REQUIRE(after);
    CHECK(songEventsOf(after->tracks[0]) == std::vector<MidiEvent>{cc(1920, 7, 0), cc(3840, 7, 100)});
}

TEST_CASE("a whole-bar insert inside one time signature is accepted", "[time][insert]")
{
    auto before = song();
    before.timeSignatureChanges = {{0, 4, 4}, {3840, 3, 4}};

    const auto after = insertSilence(before, 1920, 3840);

    REQUIRE(after);
    CHECK(after->timeSignatureChanges == std::vector<TimeSignatureChange>{{0, 4, 4}, {5760, 3, 4}});
}

TEST_CASE("an insert across a time signature change is refused", "[time][insert]")
{
    auto before = song();
    before.timeSignatureChanges = {{0, 4, 4}, {3840, 3, 4}};

    const auto after = insertSilence(before, 1920, 5280);

    REQUIRE_FALSE(after);
    CHECK(after.error() == TimeEditError::TimeSignatureOffBar);
}

TEST_CASE("a mid-bar insert is accepted without a later time signature", "[time][insert]")
{
    CHECK(insertSilence(song(), 480, 960));
}

TEST_CASE("a mid-bar insert before a time signature change is refused", "[time][insert]")
{
    auto before = song();
    before.timeSignatureChanges = {{0, 4, 4}, {1920, 3, 4}};

    const auto after = insertSilence(before, 480, 960);

    REQUIRE_FALSE(after);
    CHECK(after.error() == TimeEditError::TimeSignatureOffBar);
}

TEST_CASE("an empty range is refused", "[time][insert]")
{
    const auto empty = insertSilence(song(), 1920, 1920);
    const auto reversed = insertSilence(song(), 1920, 960);

    REQUIRE_FALSE(empty);
    REQUIRE_FALSE(reversed);
    CHECK(empty.error() == TimeEditError::EmptyRange);
    CHECK(reversed.error() == TimeEditError::EmptyRange);
}

TEST_CASE("a shifted note may end exactly at the last tick", "[time][insert]")
{
    auto before = song();
    setNotes(before.tracks[0], {{60, 100, 1920, intMax - 3840}});

    const auto after = insertSilence(before, 1920, 3840);

    REQUIRE(after);
    CHECK(songNotesOf(after->tracks[0]) == std::vector<MidiNote>{{60, 100, 3840, intMax - 3840}});
}

TEST_CASE("a shifted note past the last tick is refused", "[time][insert]")
{
    auto before = song();
    setNotes(before.tracks[0], {{60, 100, 1920, intMax - 3840 + 1}});

    const auto after = insertSilence(before, 1920, 3840);

    REQUIRE_FALSE(after);
    CHECK(after.error() == TimeEditError::TickOverflow);
}

TEST_CASE("Clips at or after the start move back by the length", "[time][insert][clip]")
{
    auto before = song();
    before.tracks[0].clips =
        withIds({MidiClip{0, 1920, 0, {}}, MidiClip{3840, 1920, 0, {.notes = {{60, 100, 0, 100}}}}});

    const auto after = insertSilence(before, 3840, 5760);

    REQUIRE(after);
    const auto& clips = after->tracks[0].clips;
    REQUIRE(clips.size() == 2);
    CHECK(clips[0] == before.tracks[0].clips[0]);
    CHECK(clips[1].getId() == before.tracks[0].clips[1].getId());
    CHECK(clips[1].getStart() == 5760);
    CHECK(clips[1].getLength() == 1920);
    CHECK(songNotesOf(after->tracks[0]) == std::vector<MidiNote>{{60, 100, 5760, 100}});
}

TEST_CASE("A clip across the start splits in two", "[time][insert][clip]")
{
    auto before = song();
    before.tracks[0].clips = withIds({MidiClip{0, 3840, 0, {.notes = {{60, 100, 1000, 2000}, {62, 100, 3000, 100}}}}});

    const auto after = insertSilence(before, 1920, 3840);

    REQUIRE(after);
    const auto& clips = after->tracks[0].clips;
    REQUIRE(clips.size() == 2);
    CHECK(clips[0].getId() == before.tracks[0].clips[0].getId());
    CHECK(clips[0].getStart() == 0);
    CHECK(clips[0].getLength() == 1920);
    CHECK(clips[0].getContent().notes == std::vector<MidiNote>{{60, 100, 1000, 920}});
    CHECK(clips[1].getId() == ClipId{});
    CHECK(clips[1].getStart() == 3840);
    CHECK(clips[1].getLength() == 1920);
    CHECK(clips[1].getContent().notes.size() == 1);
    CHECK(clips[1].toSongNote(clips[1].getContent().notes[0]) == MidiNote{62, 100, 4920, 100});
}

TEST_CASE("A line across the start restarts at the moved part's start", "[time][insert][clip]")
{
    auto before = song();
    before.tracks[0].clips = withIds({MidiClip{0, 5760, 0, {.events = {cc(0, 7, 0), cc(3840, 7, 127)}}}});

    const auto after = insertSilence(before, 1920, 3840);

    REQUIRE(after);
    const auto& clips = after->tracks[0].clips;
    REQUIRE(clips.size() == 2);
    CHECK(clips[0].songEvents() ==
          std::vector<MidiEvent>{cc(0, 7, 0), cc(1919, 7, rampValueAt(0, 0, 3840, 127, 1920))});
    CHECK(clips[1].songEvents() ==
          std::vector<MidiEvent>{cc(3840, 7, rampValueAt(0, 0, 3840, 127, 1920), false), cc(5760, 7, 127)});
}

TEST_CASE("A clip ending at the start does not split", "[time][insert][clip]")
{
    auto before = song();
    before.tracks[0].clips = withIds({MidiClip{0, 1920, 0, {.notes = {{60, 100, 0, 100}}}}});

    const auto after = insertSilence(before, 1920, 3840);

    REQUIRE(after);
    CHECK(after->tracks[0].clips == before.tracks[0].clips);
}

TEST_CASE("A clip starting at the start moves without splitting", "[time][insert][clip]")
{
    auto before = song();
    before.tracks[0].clips = withIds({MidiClip{1920, 1920, 0, {.notes = {{60, 100, 0, 100}}}}});

    const auto after = insertSilence(before, 1920, 3840);

    REQUIRE(after);
    REQUIRE(after->tracks[0].clips.size() == 1);
    CHECK(after->tracks[0].clips[0].getId() == before.tracks[0].clips[0].getId());
    CHECK(after->tracks[0].clips[0].getStart() == 3840);
    CHECK(after->tracks[0].clips[0].getLength() == 1920);
}

TEST_CASE("Inserting at the song start moves channel events with their clip", "[time][insert][clip]")
{
    auto before = song();
    before.tracks[0].clips = withIds({MidiClip{0, 1920, 0, {.events = {pc(0, 5)}}}});

    const auto after = insertSilence(before, 0, 1920);

    REQUIRE(after);
    REQUIRE(after->tracks[0].clips.size() == 1);
    CHECK(after->tracks[0].clips[0].getStart() == 1920);
    CHECK(songEventsOf(after->tracks[0]) == std::vector<MidiEvent>{pc(1920, 5)});
    CHECK(after->tempoChanges == std::vector<TempoChange>{{0, 120.0}, {1920, 120.0}});
}

TEST_CASE("Hidden content beyond the far ends stays", "[time][insert][clip]")
{
    auto before = song();
    before.tracks[0].clips =
        withIds({MidiClip{0, 3840, 480, {.notes = {{60, 100, 0, 100}, {62, 100, 1000, 100}, {64, 100, 4400, 100}}}}});

    const auto after = insertSilence(before, 1920, 3840);

    REQUIRE(after);
    const auto& clips = after->tracks[0].clips;
    REQUIRE(clips.size() == 2);
    CHECK(clips[0].getContent().notes == std::vector<MidiNote>{{60, 100, 0, 100}, {62, 100, 1000, 100}});
    CHECK(clips[1].getContent().notes == std::vector<MidiNote>{{64, 100, 4400, 100}});
}

TEST_CASE("A part left without content stays as an empty clip", "[time][insert][clip]")
{
    auto before = song();
    before.tracks[0].clips = withIds({MidiClip{0, 3840, 0, {.notes = {{60, 100, 100, 100}}}}});

    const auto after = insertSilence(before, 1920, 3840);

    REQUIRE(after);
    const auto& clips = after->tracks[0].clips;
    REQUIRE(clips.size() == 2);
    CHECK(clips[1].getContent() == ClipContent{});
    CHECK(clips[1].getStart() == 3840);
    CHECK(clips[1].getLength() == 1920);
}
