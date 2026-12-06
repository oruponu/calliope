#include "model/track/OnlyClip.h"
#include "undo/event/MultiNoteModifyAction.h"
#include "undo/event/NoteAddAction.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("A note undo action still finds its note after the track is removed and restored", "[undo][clip]")
{
    MidiSequence seq;
    seq.addTrack();
    seq.addTrack();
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
    seq.addTrack();
    seq.addTrack();
    const auto id = onlyClip(seq.getTrack(1)).getId();
    seq.addNote(id, {60, 100, 0, 100});
    seq.reorderTracks({1, 0});
    MultiNoteModifyAction modify(&seq, {{id, 0, {60, 100, 0, 100}, {64, 100, 0, 100}}});
    modify.perform();
    CHECK(seq.getClip(id).getContent().notes[0].noteNumber == 64);
}
