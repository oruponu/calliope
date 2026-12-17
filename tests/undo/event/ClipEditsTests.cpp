#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include "model/clip/MidiClip.h"
#include "model/track/MidiTrack.h"
#include "model/track/TrackId.h"
#include "undo/UndoHistory.h"
#include "undo/event/ClipEdits.h"
#include "undo/event/ClipsDeleteAction.h"
#include <catch2/catch_test_macros.hpp>

namespace
{
struct TwoClips
{
    MidiSequence seq;
    ClipId a;
    ClipId b;
    ClipId other;

    TwoClips()
    {
        seq.addTrack(MidiTrack{});
        seq.addTrack(MidiTrack{});
        a = seq.addClip(0, MidiClip{1920, 1920, 0, {.notes = {{60, 100, 0, 480}}}});
        other = seq.addClip(0, MidiClip{5760, 1920, 0, {}});
        b = seq.addClip(1, MidiClip{0, 1920, 0, {}});
    }
};
} // namespace

TEST_CASE("Deleting clips removes them from every track", "[undo][clip]")
{
    TwoClips song;
    UndoHistory history;
    deleteClips(history, song.seq, {song.a, song.b});
    CHECK_FALSE(song.seq.locate(song.a).has_value());
    CHECK_FALSE(song.seq.locate(song.b).has_value());
    CHECK(history.getUndoDescription() == "Delete Clips");
}

TEST_CASE("Deleting one clip names the step in the singular", "[undo][clip]")
{
    TwoClips song;
    UndoHistory history;
    deleteClips(history, song.seq, {song.a});
    CHECK(history.getUndoDescription() == "Delete Clip");
    CHECK(song.seq.locate(song.other).has_value());
}

TEST_CASE("Undoing a clip deletion puts the clips back with their ids, ranges and content", "[undo][clip]")
{
    TwoClips song;
    UndoHistory history;
    const MidiClip before = song.seq.getClip(song.a);
    deleteClips(history, song.seq, {song.a});
    history.undo();
    REQUIRE(song.seq.locate(song.a).has_value());
    CHECK(song.seq.getClip(song.a) == before);
    CHECK(song.seq.locate(song.a)->trackIndex == 0);
}

TEST_CASE("Redoing a clip deletion removes the same clips again", "[undo][clip]")
{
    TwoClips song;
    UndoHistory history;
    deleteClips(history, song.seq, {song.a});
    history.undo();
    history.redo();
    CHECK_FALSE(song.seq.locate(song.a).has_value());
    CHECK(song.seq.locate(song.other).has_value());
}

TEST_CASE("Undoing a clip deletion after the tracks are reordered puts each clip back on its own track", "[undo][clip]")
{
    TwoClips song;
    UndoHistory history;
    deleteClips(history, song.seq, {song.a, song.b});
    song.seq.reorderTracks({1, 0});
    history.undo();
    REQUIRE(song.seq.locate(song.a).has_value());
    REQUIRE(song.seq.locate(song.b).has_value());
    CHECK(song.seq.locate(song.a)->trackIndex == 1);
    CHECK(song.seq.locate(song.b)->trackIndex == 0);
}

TEST_CASE("Undoing a clip deletion whose track is gone puts back none of the clips", "[undo][clip]")
{
    TwoClips song;
    ClipsDeleteAction action(&song.seq, {song.a, song.b});
    REQUIRE(action.perform());
    song.seq.removeTrack(1);
    CHECK_FALSE(action.undo());
    CHECK_FALSE(song.seq.locate(song.a).has_value());
}

TEST_CASE("Deleting no clips adds no step", "[undo][clip]")
{
    TwoClips song;
    UndoHistory history;
    deleteClips(history, song.seq, {});
    CHECK_FALSE(history.canUndo());
}

TEST_CASE("Adding an empty clip keeps the given range", "[undo][clip]")
{
    TwoClips song;
    UndoHistory history;
    const auto added = addEmptyClip(history, song.seq, song.seq.getTrack(1).getId(), {480, 480});
    REQUIRE(added.has_value());
    const ClipId id = *added;
    CHECK(song.seq.getClip(id).getStart() == 480);
    CHECK(song.seq.getClip(id).getLength() == 480);
    CHECK(song.seq.getClip(id).getContent().notes.empty());
    CHECK(song.seq.getClip(id).getContent().events.empty());
    CHECK(history.getUndoDescription() == "Add Clip");
}

TEST_CASE("Undoing and redoing an added clip brings back the same id", "[undo][clip]")
{
    TwoClips song;
    UndoHistory history;
    const auto added = addEmptyClip(history, song.seq, song.seq.getTrack(1).getId(), {480, 480});
    REQUIRE(added.has_value());
    const ClipId id = *added;
    history.undo();
    CHECK_FALSE(song.seq.locate(id).has_value());
    history.redo();
    REQUIRE(song.seq.locate(id).has_value());
    CHECK(song.seq.getClip(id).getStart() == 480);
    CHECK(song.seq.getClip(id).getLength() == 480);
}

TEST_CASE("Adding an empty clip to a track that is gone adds nothing", "[undo][clip]")
{
    TwoClips song;
    UndoHistory history;
    const TrackId gone = song.seq.getTrack(1).getId();
    song.seq.removeTrack(1);
    CHECK_FALSE(addEmptyClip(history, song.seq, gone, {480, 480}).has_value());
    CHECK_FALSE(history.canUndo());
}
