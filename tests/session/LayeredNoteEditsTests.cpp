#include "model/clip/MidiClip.h"
#include "session/LayeredNoteEdits.h"
#include "support/MidiNoteTestHelpers.h"
#include "support/NoteRefStringMaker.h"
#include "support/OnlyClip.h"
#include "support/TrackContentTestHelpers.h"
#include "undo/event/MultiNoteModifyAction.h"
#include <catch2/catch_test_macros.hpp>
#include <vector>

using TrackContentTest::notesOf;

namespace
{
class FakeEditor : public RecordingLayerEditor
{
public:
    std::vector<std::vector<RecordedNoteEdit>> edits;
    std::vector<std::vector<int>> removals;

    void editRecordedNotes(const std::vector<RecordedNoteEdit>& recordedEdits) override
    {
        edits.push_back(recordedEdits);
    }
    void removeRecordedNotes(const std::vector<int>& ids) override { removals.push_back(ids); }
};

MidiTrack trackWith(std::vector<MidiNote> notes)
{
    MidiTrack track;
    track.addClip(MidiClip{0, 0, 0, {notes, {}}});
    return track;
}

constexpr NoteRef recorded(int trackIndex, int id)
{
    return {trackIndex, ClipId{}, id, NoteLayer::Recording};
}

NoteRef sequenceNote(const MidiSequence& seq, int trackIndex, int noteIndex)
{
    return {trackIndex, onlyClip(seq.getTrack(trackIndex)).getId(), noteIndex};
}

void performUndoneMove(MidiSequence& seq, UndoHistory& history)
{
    history.beginNewTransaction("Move Note");
    history.perform(new MultiNoteModifyAction(&seq, {{onlyClip(seq.getTrack(0)).getId(), 0, {60, 100, 240, 480}}}));
    history.undo();
}
} // namespace

TEST_CASE("a mixed edit makes only the sequence side undoable", "[edit][layered-edits]")
{
    MidiSequence seq;
    seq.addTrack(trackWith({{60, 100, 0, 480}}));
    UndoHistory history;
    FakeEditor editor;
    LayeredNoteEdits(seq, history, &editor)
        .apply({{sequenceNote(seq, 0, 0), {.startTick = 240}}, {recorded(0, 7), {.startTick = 720}}}, "Move Notes");

    CHECK(notesOf(seq.getTrack(0)) == std::vector<MidiNote>{{60, 100, 240, 480}});
    CHECK(editor.edits == std::vector<std::vector<RecordedNoteEdit>>{{{7, {.startTick = 720}}}});
    CHECK(history.getUndoDescription() == "Move Notes");

    history.undo();
    CHECK(notesOf(seq.getTrack(0)) == std::vector<MidiNote>{{60, 100, 0, 480}});
    CHECK(editor.edits.size() == 1);
}

TEST_CASE("an edit of recorded notes only leaves the undo history alone", "[edit][layered-edits]")
{
    MidiSequence seq;
    seq.addTrack(trackWith({{60, 100, 0, 480}}));
    UndoHistory history;
    FakeEditor editor;
    performUndoneMove(seq, history);
    LayeredNoteEdits(seq, history, &editor).apply({{recorded(0, 3), {.velocity = 30}}}, "Edit Velocity");

    CHECK(editor.edits == std::vector<std::vector<RecordedNoteEdit>>{{{3, {.velocity = 30}}}});
    CHECK_FALSE(history.canUndo());
    CHECK(history.canRedo());
}

TEST_CASE("a sequence edit that changes nothing adds no undo step", "[edit][layered-edits]")
{
    MidiSequence seq;
    seq.addTrack(trackWith({{60, 100, 0, 480}}));
    UndoHistory history;
    LayeredNoteEdits(seq, history, nullptr).apply({{sequenceNote(seq, 0, 0), {.startTick = 0}}}, "Move Note");
    CHECK_FALSE(history.canUndo());
}

TEST_CASE("removing a mixed selection deletes the sequence side as one undo step", "[edit][layered-edits]")
{
    MidiSequence seq;
    seq.addTrack(trackWith({{60, 100, 0, 480}, {62, 100, 480, 480}}));
    UndoHistory history;
    FakeEditor editor;
    LayeredNoteEdits(seq, history, &editor).remove({sequenceNote(seq, 0, 1), recorded(0, 4)}, "Delete Notes");

    CHECK(notesOf(seq.getTrack(0)) == std::vector<MidiNote>{{60, 100, 0, 480}});
    CHECK(editor.removals == std::vector<std::vector<int>>{{4}});
    CHECK(history.getUndoDescription() == "Delete Notes");

    history.undo();
    CHECK(notesOf(seq.getTrack(0)).size() == 2);
}

TEST_CASE("removing recorded notes only leaves the undo history alone", "[edit][layered-edits]")
{
    MidiSequence seq;
    seq.addTrack(trackWith({{60, 100, 0, 480}}));
    UndoHistory history;
    FakeEditor editor;
    performUndoneMove(seq, history);
    LayeredNoteEdits(seq, history, &editor).remove({recorded(0, 4)}, "Delete Notes");

    CHECK(editor.removals == std::vector<std::vector<int>>{{4}});
    CHECK_FALSE(history.canUndo());
    CHECK(history.canRedo());
}

TEST_CASE("recorded edits are dropped without an editor", "[edit][layered-edits]")
{
    MidiSequence seq;
    seq.addTrack(trackWith({{60, 100, 0, 480}}));
    UndoHistory history;
    LayeredNoteEdits edits(seq, history, nullptr);
    edits.apply({{recorded(0, 3), {.velocity = 30}}}, "Edit Velocity");
    edits.remove({recorded(0, 3)}, "Delete Notes");

    CHECK(notesOf(seq.getTrack(0)) == std::vector<MidiNote>{{60, 100, 0, 480}});
    CHECK_FALSE(history.canUndo());
}

TEST_CASE("apply tells where the notes went", "[edit][layered-edits]")
{
    MidiSequence seq;
    seq.addTrack(trackWith({{60, 100, 0, 480}, {62, 100, 480, 480}}));
    const auto a = onlyClip(seq.getTrack(0)).getId();
    const auto b = seq.addClip(0, MidiClip{3840, 1920, 0, {}});
    UndoHistory history;
    LayeredNoteEdits edits(seq, history, nullptr);

    const auto unchanged = edits.apply({{{0, a, 0}, {.startTick = 0}}}, "Move Note");
    CHECK(unchanged.after({0, a, 0}) == NoteRef{0, a, 0});
    CHECK(unchanged.after({0, a, 1}) == NoteRef{0, a, 1});

    const auto moved = edits.apply({{{0, a, 0}, {.startTick = 4000}}}, "Move Note");
    CHECK(moved.after({0, a, 0}) == NoteRef{0, b, 0});
    CHECK(moved.after({0, a, 1}) == NoteRef{0, a, 0});
}
