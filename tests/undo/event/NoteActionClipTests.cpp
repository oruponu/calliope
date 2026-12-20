#include "edit/event/NoteRef.h"
#include "support/NoteRefStringMaker.h"
#include "support/OnlyClip.h"
#include "support/TrackContentTestHelpers.h"
#include "undo/event/ClipAddAction.h"
#include "undo/event/MultiNoteDeleteAction.h"
#include "undo/event/MultiNoteModifyAction.h"
#include "undo/event/NoteAddAction.h"
#include <catch2/catch_test_macros.hpp>
#include <utility>
#include <vector>

namespace
{
ClipId addClip(MidiSequence& seq, int start, int length, std::vector<MidiNote> notes = {})
{
    return seq.addClip(0, MidiClip{start, length, 0, {std::move(notes), {}}});
}
} // namespace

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
    MultiNoteModifyAction modify(&seq, {{id, 0, {60, 100, 2000, 100}}});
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

    MultiNoteModifyAction raise(&seq, {{id, 1, {64, 100, 4340, 100}}});
    raise.perform();
    const auto raised = seq.getClip(id).getContent().notes;
    MultiNoteModifyAction moveForward(&seq, {{id, 0, {60, 100, 2000, 100}}});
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

TEST_CASE("A note moved into another clip leaves its own", "[undo][clip]")
{
    MidiSequence seq;
    seq.addTrack();
    const auto a = addClip(seq, 0, 1920, {{60, 100, 0, 100}, {62, 100, 480, 100}});
    const auto b = addClip(seq, 3840, 1920);
    MultiNoteModifyAction move(&seq, {{a, 0, {60, 100, 4000, 100}}});
    REQUIRE(move.perform());
    CHECK(seq.getClip(a).getContent().notes == std::vector<MidiNote>{{62, 100, 480, 100}});
    CHECK(seq.getClip(a).getStart() == 0);
    CHECK(seq.getClip(a).getLength() == 1920);
    CHECK(seq.getClip(b).getContent().notes == std::vector<MidiNote>{{60, 100, 160, 100}});
    CHECK(move.getRelocations().after({0, a, 0}) == NoteRef{0, b, 0});
    CHECK(move.getRelocations().after({0, a, 1}) == NoteRef{0, a, 0});
}

TEST_CASE("Undoing and redoing a move between clips puts both clips back whole", "[undo][clip]")
{
    MidiSequence seq;
    seq.addTrack();
    const auto a = addClip(seq, 0, 1920, {{60, 100, 0, 100}, {62, 100, 480, 100}});
    const auto b = addClip(seq, 3840, 1920);
    const auto beforeA = seq.getClip(a);
    const auto beforeB = seq.getClip(b);
    MultiNoteModifyAction move(&seq, {{a, 0, {60, 100, 4000, 100}}});
    REQUIRE(move.perform());
    const auto afterA = seq.getClip(a);
    const auto afterB = seq.getClip(b);

    REQUIRE(move.undo());
    CHECK(seq.getClip(a) == beforeA);
    CHECK(seq.getClip(b) == beforeB);
    REQUIRE(move.perform());
    CHECK(seq.getClip(a) == afterA);
    CHECK(seq.getClip(b) == afterB);
}

TEST_CASE("Moved notes are placed in time order, so one growth carries the next", "[undo][clip]")
{
    MidiSequence seq;
    seq.addTrack();
    const auto a = addClip(seq, 0, 1920, {{60, 100, 0, 100}, {62, 100, 480, 100}});
    const auto b = addClip(seq, 5760, 1920);
    MultiNoteModifyAction move(&seq, {{a, 0, {60, 100, 3900, 100}}, {a, 1, {62, 100, 2000, 100}}});
    REQUIRE(move.perform());
    CHECK(seq.getClip(a).getContent().notes.size() == 2);
    CHECK(seq.getClip(a).getEnd() == 5760);
    CHECK(seq.getClip(b).getContent().notes.empty());
}

TEST_CASE("A change that keeps a note's start keeps its clip", "[undo][clip]")
{
    MidiSequence seq;
    seq.addTrack();
    const auto a = addClip(seq, 0, 1920, {{60, 100, 960, 100}});
    const auto b = addClip(seq, 1920, 1920);
    MultiNoteModifyAction lengthen(&seq, {{a, 0, {60, 100, 960, 1500}}});
    REQUIRE(lengthen.perform());
    CHECK(seq.getClip(a).getContent().notes == std::vector<MidiNote>{{60, 100, 960, 1500}});
    CHECK(seq.getClip(b).getContent().notes.empty());
}

TEST_CASE("Editing a note of a clip that is gone does nothing", "[undo][clip]")
{
    MidiSequence seq;
    seq.addTrack();
    const auto a = addClip(seq, 0, 1920, {{60, 100, 0, 100}});
    MultiNoteModifyAction move(&seq, {{a, 0, {60, 100, 480, 100}}});
    seq.removeClip(a);
    CHECK_FALSE(move.perform());
}

TEST_CASE("A note moved past another clip gets a clip of its own", "[undo][clip]")
{
    MidiSequence seq;
    seq.addTrack();
    const auto a = addClip(seq, 0, 1920, {{60, 100, 0, 100}});
    addClip(seq, 3840, 1920);
    MultiNoteModifyAction move(&seq, {{a, 0, {60, 100, 9600, 100}}});
    REQUIRE(move.perform());
    REQUIRE(seq.getTrack(0).getClips().size() == 3);
    const auto made = move.getRelocations().after({0, a, 0}).clip;
    CHECK(seq.getClip(made).getStart() == 9600);
    CHECK(seq.getClip(made).getEnd() == 11520);
    CHECK(seq.getClip(made).getContent().notes == std::vector<MidiNote>{{60, 100, 0, 100}});
    CHECK(seq.getClip(a).getEnd() == 1920);

    REQUIRE(move.undo());
    CHECK(seq.getTrack(0).getClips().size() == 2);
    REQUIRE(move.perform());
    CHECK(seq.getTrack(0).getClips().size() == 3);
    CHECK(seq.locate(made).has_value());
}
