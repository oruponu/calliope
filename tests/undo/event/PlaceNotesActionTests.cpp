#include "support/OnlyClip.h"
#include "undo/UndoHistory.h"
#include "undo/event/NoteAddAction.h"
#include "undo/event/PlaceNotesAction.h"
#include <catch2/catch_test_macros.hpp>
#include <vector>

TEST_CASE("Pasted notes go to the clips they land in", "[undo][clip][place-notes]")
{
    MidiSequence seq;
    const auto track = seq.addTrack().getId();
    const auto a = seq.addClip(0, MidiClip{0, 1920, 0, {}});
    const auto b = seq.addClip(0, MidiClip{3840, 1920, 0, {}});
    PlaceNotesAction paste(&seq, track, a, {{62, 100, 4000, 100}, {60, 100, 1000, 100}});
    REQUIRE(paste.perform());
    CHECK(seq.getClip(a).getContent().notes == std::vector<MidiNote>{{60, 100, 1000, 100}});
    CHECK(seq.getClip(b).getContent().notes == std::vector<MidiNote>{{62, 100, 160, 100}});
    CHECK(paste.getPlaced() == std::vector<PlacedNote>{{a, 0}, {b, 0}});

    REQUIRE(paste.undo());
    CHECK(seq.getClip(a).getContent().notes.empty());
    CHECK(seq.getClip(b).getContent().notes.empty());
}

TEST_CASE("Notes pasted near each other share one new clip", "[undo][clip][place-notes]")
{
    MidiSequence seq;
    const auto track = seq.addTrack().getId();
    PlaceNotesAction paste(&seq, track, ClipId{}, {{60, 100, 3840, 100}, {62, 100, 4320, 100}, {64, 100, 5800, 100}});
    REQUIRE(paste.perform());
    const auto& clip = onlyClip(seq.getTrack(0));
    CHECK(clip.getStart() == 3840);
    CHECK(clip.getEnd() == 7680);
    CHECK(clip.getContent().notes.size() == 3);
}

TEST_CASE("Notes pasted bars apart make a clip each", "[undo][clip][place-notes]")
{
    MidiSequence seq;
    const auto track = seq.addTrack().getId();
    PlaceNotesAction paste(&seq, track, ClipId{}, {{60, 100, 3840, 100}, {62, 100, 11520, 100}});
    REQUIRE(paste.perform());
    const auto& clips = seq.getTrack(0).getClips();
    REQUIRE(clips.size() == 2);
    CHECK(clips[0].getStart() == 3840);
    CHECK(clips[0].getEnd() == 5760);
    CHECK(clips[1].getStart() == 11520);
    CHECK(clips[1].getEnd() == 13440);
}

TEST_CASE("Redoing a paste brings back the clip a later edit uses", "[undo][clip][place-notes]")
{
    MidiSequence seq;
    const auto track = seq.addTrack().getId();
    UndoHistory history;
    history.beginNewTransaction("Paste Notes");
    REQUIRE(history.perform(new PlaceNotesAction(&seq, track, ClipId{}, {{60, 100, 3840, 100}})));
    const auto id = onlyClip(seq.getTrack(0)).getId();
    history.beginNewTransaction("Add Note");
    REQUIRE(history.perform(new NoteAddAction(&seq, id, {62, 100, 4000, 100})));

    REQUIRE(history.undo());
    REQUIRE(history.undo());
    CHECK(seq.getTrack(0).getClips().empty());
    REQUIRE(history.redo());
    REQUIRE(history.redo());
    CHECK(onlyClip(seq.getTrack(0)).getId() == id);
    CHECK(seq.getClip(id).getContent().notes.size() == 2);
}

TEST_CASE("Pasting onto a track that is gone adds nothing", "[undo][clip][place-notes]")
{
    MidiSequence seq;
    const auto track = seq.addTrack().getId();
    seq.addTrack();
    PlaceNotesAction paste(&seq, track, ClipId{}, {{60, 100, 0, 100}});
    seq.removeTrack(0);
    CHECK_FALSE(paste.perform());
    CHECK(seq.getTrack(0).getClips().empty());
}
