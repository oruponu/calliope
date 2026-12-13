#include "edit/event/NoteRef.h"
#include "support/OnlyClip.h"
#include "support/TrackContentTestHelpers.h"
#include "undo/event/ClipAddAction.h"
#include "undo/event/MultiNoteDeleteAction.h"
#include "undo/event/MultiNoteModifyAction.h"
#include "undo/event/NoteAddAction.h"
#include "undo/event/NoteModifyAction.h"
#include <catch2/catch_test_macros.hpp>
#include <vector>

TEST_CASE("A note undo action still finds its note after the track is removed and restored", "[undo][clip]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    const auto id = onlyClip(seq.getTrack(1)).getId();
    NoteAddAction add(&seq, id, {60, 100, 0, 100});
    add.perform();
    const MidiTrack removed = seq.getTrack(1);
    seq.removeTrack(1);
    seq.insertTrack(0, removed);
    add.undo();
    CHECK(seq.getClip(id).getContent().notes.empty());
}

TEST_CASE("MultiNoteModifyAction edits notes through their clip after the tracks are reordered", "[undo][clip]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    const auto id = onlyClip(seq.getTrack(1)).getId();
    seq.addNote(id, {60, 100, 0, 100});
    seq.reorderTracks({1, 0});
    MultiNoteModifyAction modify(&seq, {{id, 0, {64, 100, 0, 100}}});
    modify.perform();
    CHECK(seq.getClip(id).getContent().notes[0].noteNumber == 64);
}

TEST_CASE("Undoing an edit that grew the clip puts back the clip's range", "[undo][clip]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    const auto id = onlyClip(seq.getTrack(0)).getId();
    seq.addNote(id, {60, 100, 0, 100});
    NoteModifyAction modify(&seq, id, 0, {60, 100, 2000, 100});
    modify.perform();
    CHECK(seq.getClip(id).getLength() == 3840);
    modify.undo();
    CHECK(seq.getClip(id).getLength() == 1920);
    CHECK(seq.getClip(id).getContent().notes == std::vector<MidiNote>{{60, 100, 0, 100}});
}

TEST_CASE("Undoing a forward growth puts back the content ticks", "[undo][clip]")
{
    MidiSequence seq;
    MidiTrack track;
    track.addClip(MidiClip{3840, 1920, 0, {.notes = {{60, 100, 160, 100}, {62, 100, 500, 100}}}});
    const auto id = onlyClip(seq.addTrack(std::move(track))).getId();
    const auto original = seq.getClip(id).getContent().notes;

    NoteModifyAction raise(&seq, id, 1, {64, 100, 4340, 100});
    raise.perform();
    const auto raised = seq.getClip(id).getContent().notes;
    NoteModifyAction moveForward(&seq, id, 0, {60, 100, 2000, 100});
    moveForward.perform();
    REQUIRE(seq.getClip(id).getStart() == 1920);

    moveForward.undo();
    CHECK(seq.getClip(id).getStart() == 3840);
    CHECK(seq.getClip(id).getLength() == 1920);
    CHECK(seq.getClip(id).getContentOffset() == 0);
    CHECK(seq.getClip(id).getContent().notes == raised);
    raise.undo();
    CHECK(seq.getClip(id).getContent().notes == original);
}

TEST_CASE("Undoing a note delete puts the note back into a clip that starts later", "[undo][clip]")
{
    MidiSequence seq;
    MidiTrack track;
    track.addClip(MidiClip{3840, 1920, 960, {.notes = {{60, 100, 1000, 100}, {62, 100, 1200, 100}}}});
    const auto id = onlyClip(seq.addTrack(std::move(track))).getId();
    const auto original = seq.getClip(id).getContent().notes;
    MultiNoteDeleteAction remove(&seq, std::vector<NoteRef>{{0, id, 0}, {0, id, 1}});
    remove.perform();
    CHECK(seq.getClip(id).getContent().notes.empty());
    remove.undo();
    CHECK(seq.getClip(id).getContent().notes == original);
}

TEST_CASE("A clip add comes back with the same id on redo", "[undo][clip]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    ClipAddAction add(&seq, seq.getTrack(0).getId(), MidiClip{3840, 0, 0, {}});
    add.perform();
    const auto id = add.getClipId();
    REQUIRE(seq.locate(id).has_value());
    NoteAddAction note(&seq, id, {60, 100, 4000, 100});
    note.perform();

    note.undo();
    add.undo();
    CHECK_FALSE(seq.locate(id).has_value());

    add.perform();
    CHECK(add.getClipId() == id);
    REQUIRE(seq.locate(id).has_value());
    note.perform();
    CHECK(seq.getClip(id).getContent().notes.size() == 1);
}
