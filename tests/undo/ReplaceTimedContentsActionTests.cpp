#include "edit/time/InsertSilence.h"
#include "model/MidiSequence.h"
#include "model/clip/MidiClip.h"
#include "model/event/MidiEvent.h"
#include "support/TimedContentsTestHelpers.h"
#include "undo/ReplaceTimedContentsAction.h"
#include "undo/UndoHistory.h"
#include <catch2/catch_test_macros.hpp>
#include <vector>

using TimedContentsTest::setEvents;
using TimedContentsTest::setNotes;
using TimedContentsTest::songNotesOf;

namespace
{
TimedContents song(MidiSequence& seq)
{
    seq.addTrack();
    TimedContents contents = seq.getTimedContents();
    contents.ticksPerQuarterNote = 480;
    contents.tempoChanges = {{0, 120.0}};
    contents.timeSignatureChanges = {{0, 4, 4}};
    contents.metaEvents = {{3840, 0x01, {'a'}}};
    setNotes(contents.tracks[0], {{60, 100, 3840, 100}});
    seq.setTimedContents(contents);
    return seq.getTimedContents();
}
} // namespace

TEST_CASE("replacing timed contents is undone and redone", "[undo][time]")
{
    MidiSequence seq;
    const TimedContents before = song(seq);
    TimedContents after = before;
    setNotes(after.tracks[0], {{60, 100, 7680, 100}});
    ReplaceTimedContentsAction action(&seq, before, after);

    CHECK(action.perform());
    CHECK(songNotesOf(seq.getTimedContents().tracks[0]) == songNotesOf(after.tracks[0]));

    CHECK(action.undo());
    CHECK(seq.getTimedContents() == before);

    CHECK(action.perform());
    CHECK(songNotesOf(seq.getTimedContents().tracks[0]) == songNotesOf(after.tracks[0]));
}

TEST_CASE("undoing a silence insertion through the history restores the song in one step", "[undo][time]")
{
    MidiSequence seq;
    const TimedContents before = song(seq);
    const auto after = insertSilence(before, 1920, 3840);
    REQUIRE(after);
    UndoHistory history;

    performReplaceTimedContents(history, &seq, "Insert Silence", before, *after);

    CHECK(songNotesOf(seq.getTimedContents().tracks[0]) == songNotesOf(after->tracks[0]));
    CHECK(seq.getTimedContents().metaEvents == after->metaEvents);
    CHECK(history.getUndoDescription() == "Insert Silence");

    history.undo();

    CHECK(seq.getTimedContents() == before);
    CHECK(history.getRedoDescription() == "Insert Silence");
}

TEST_CASE("A clip made by a time edit keeps its id through undo and redo", "[undo][time]")
{
    MidiSequence seq;
    seq.addTrack();
    const auto before = seq.getTimedContents();
    auto after = before;
    after.tracks[0].clips.push_back(MidiClip{3840, 0, 0, {}});
    ReplaceTimedContentsAction action(&seq, before, after);

    action.perform();
    REQUIRE(seq.getTrack(0).getClips().size() == 2);
    const auto id = seq.getTrack(0).getClips()[1].getId();
    action.undo();
    CHECK(seq.getTrack(0).getClips().size() == 1);
    action.perform();
    REQUIRE(seq.getTrack(0).getClips().size() == 2);
    CHECK(seq.getTrack(0).getClips()[1].getId() == id);
}

TEST_CASE("A clip split through a line by Insert Silence keeps its front part before the start", "[undo][time]")
{
    MidiSequence seq;
    seq.addTrack();
    TimedContents contents = seq.getTimedContents();
    contents.ticksPerQuarterNote = 480;
    contents.tempoChanges = {{0, 120.0}};
    contents.timeSignatureChanges = {{0, 4, 4}};
    setEvents(contents.tracks[0],
              {{MidiEvent::Type::ControlChange, 0, 7, 0, false}, {MidiEvent::Type::ControlChange, 5760, 7, 127, true}});
    seq.setTimedContents(contents);
    const auto before = seq.getTimedContents();
    const auto after = insertSilence(before, 1920, 3840);
    REQUIRE(after);
    ReplaceTimedContentsAction action(&seq, before, *after);

    action.perform();

    const auto& clips = seq.getTrack(0).getClips();
    REQUIRE(clips.size() == 2);
    CHECK(clips[0].getStart() == 0);
    CHECK(clips[0].getEnd() == 1920);
    CHECK(clips[1].getStart() == 3840);
}
