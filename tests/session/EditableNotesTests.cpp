#include "engine/recording/HeldTakeNote.h"
#include "model/clip/MidiClip.h"
#include "session/EditableNotes.h"
#include "support/MidiNoteTestHelpers.h"
#include "support/NoteRefStringMaker.h"
#include "support/OnlyClip.h"
#include "support/TrackContentTestHelpers.h"
#include <catch2/catch_test_macros.hpp>
#include <ranges>
#include <vector>

namespace
{
class FakeLayer : public RecordingLayer
{
public:
    Take take;
    std::vector<HeldTakeNote> held;

    const Take& getTake() const override { return take; }
    std::vector<HeldTakeNote> getHeldNotes() const override { return held; }
};

MidiTrack trackWith(std::vector<MidiNote> notes)
{
    MidiTrack track;
    track.addClip(MidiClip{0, 0, 0, {notes, {}}});
    return track;
}

std::vector<NoteRef> refsInClip(const EditableNotes& notes, int trackIndex, ClipId clip)
{
    return notes.inClip(trackIndex, clip) | std::views::keys | std::ranges::to<std::vector>();
}

ClipId clipOf(const MidiSequence& seq, int trackIndex)
{
    return onlyClip(seq.getTrack(trackIndex)).getId();
}

constexpr NoteRef recorded(int trackIndex, int id)
{
    return {trackIndex, ClipId{}, id, NoteLayer::Recording};
}

NoteRef sequenceNote(const MidiSequence& seq, int trackIndex, int noteIndex)
{
    return {trackIndex, onlyClip(seq.getTrack(trackIndex)).getId(), noteIndex};
}
} // namespace

TEST_CASE("a sequence ref reads the note on the track", "[edit][editable-notes]")
{
    MidiSequence seq;
    seq.addTrack(trackWith({{60, 100, 0, 480}}));
    const EditableNotes notes(seq, nullptr, 0);
    REQUIRE(notes.find(sequenceNote(seq, 0, 0)).has_value());
    CHECK(*notes.find(sequenceNote(seq, 0, 0)) == MidiNote{60, 100, 0, 480});
}

TEST_CASE("EditableNotes refers to a sequence note by its clip", "[edit][editable-notes]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    const auto id = onlyClip(seq.getTrack(0)).getId();
    seq.addNote(id, {60, 100, 0, 100});
    const EditableNotes notes(seq, nullptr, 0);
    const auto inClip = notes.inClip(0, id);
    REQUIRE(inClip.size() == 1);
    CHECK(inClip[0].first.clip == id);
    CHECK(inClip[0].first.noteIndex == 0);
}

TEST_CASE("a recorded ref reads the recording layer by id", "[edit][editable-notes]")
{
    MidiSequence seq;
    const TrackId id = seq.addTrack(TrackContentTest::trackWithEmptyClip()).getId();
    FakeLayer layer;
    layer.take[id] = {{{62, 80, 240, 120}}, {}, {7}};
    const EditableNotes notes(seq, &layer, 0);
    REQUIRE(notes.find(recorded(0, 7)).has_value());
    CHECK(*notes.find(recorded(0, 7)) == MidiNote{62, 80, 240, 120});
}

TEST_CASE("a held note ends at the playhead", "[edit][editable-notes]")
{
    MidiSequence seq;
    const TrackId id = seq.addTrack(TrackContentTest::trackWithEmptyClip()).getId();
    FakeLayer layer;
    layer.held = {{id, 64, 70, 480, 9}};
    const EditableNotes notes(seq, &layer, 900);
    REQUIRE(notes.find(recorded(0, 9)).has_value());
    CHECK(*notes.find(recorded(0, 9)) == MidiNote{64, 70, 480, 420});
}

TEST_CASE("a held note at the playhead is one tick long", "[edit][editable-notes]")
{
    MidiSequence seq;
    const TrackId id = seq.addTrack(TrackContentTest::trackWithEmptyClip()).getId();
    FakeLayer layer;
    layer.held = {{id, 64, 70, 900, 9}};
    const EditableNotes notes(seq, &layer, 900);
    REQUIRE(notes.find(recorded(0, 9)).has_value());
    CHECK(*notes.find(recorded(0, 9)) == MidiNote{64, 70, 900, 1});
}

TEST_CASE("refs to missing notes are not found", "[edit][editable-notes]")
{
    MidiSequence seq;
    const TrackId id = seq.addTrack(trackWith({{60, 100, 0, 480}})).getId();
    FakeLayer layer;
    layer.take[id] = {{{62, 80, 240, 120}}, {}, {7}};
    const EditableNotes notes(seq, &layer, 0);
    CHECK_FALSE(notes.find(sequenceNote(seq, 0, 1)).has_value());
    CHECK_FALSE(notes.find(recorded(0, 8)).has_value());
    CHECK_FALSE(notes.find({1, ClipId{}, 0}).has_value());
    CHECK_FALSE(EditableNotes(seq, nullptr, 0).find(recorded(0, 7)).has_value());
}

TEST_CASE("a track lists its sequence notes, then its recorded notes, then its held notes", "[edit][editable-notes]")
{
    MidiSequence seq;
    const TrackId id = seq.addTrack(trackWith({{60, 100, 0, 480}})).getId();
    FakeLayer layer;
    layer.take[id] = {{{62, 80, 240, 120}}, {}, {7}};
    layer.held = {{id, 64, 70, 480, 9}};
    const EditableNotes notes(seq, &layer, 900);
    CHECK(refsInClip(notes, 0, clipOf(seq, 0)) ==
          std::vector<NoteRef>{sequenceNote(seq, 0, 0), recorded(0, 7), recorded(0, 9)});
}

TEST_CASE("another track's recorded notes are not listed", "[edit][editable-notes]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    const TrackId other = seq.addTrack(TrackContentTest::trackWithEmptyClip()).getId();
    FakeLayer layer;
    layer.take[other] = {{{62, 80, 240, 120}}, {}, {7}};
    layer.held = {{other, 64, 70, 480, 9}};
    const EditableNotes notes(seq, &layer, 900);
    CHECK(refsInClip(notes, 0, clipOf(seq, 0)).empty());
    CHECK(refsInClip(notes, 1, clipOf(seq, 1)) == std::vector<NoteRef>{recorded(1, 7), recorded(1, 9)});
}

TEST_CASE("notes are ordered by start, then pitch, then ref across both layers", "[edit][editable-notes]")
{
    MidiSequence seq;
    const TrackId id = seq.addTrack(trackWith({{60, 100, 480, 240}, {62, 100, 0, 240}})).getId();
    FakeLayer layer;
    layer.take[id] = {{{60, 80, 480, 120}}, {}, {7}};
    layer.held = {{id, 55, 70, 240, 9}};
    const EditableNotes notes(seq, &layer, 1000);
    CHECK(notes.inTimeOrder(0, clipOf(seq, 0)) ==
          std::vector<NoteRef>{sequenceNote(seq, 0, 1), recorded(0, 9), recorded(0, 7), sequenceNote(seq, 0, 0)});
}

TEST_CASE("only a recorded note whose key is still down is held", "[edit][editable-notes]")
{
    MidiSequence seq;
    const TrackId id = seq.addTrack(trackWith({{60, 100, 0, 480}})).getId();
    const TrackId other = seq.addTrack(TrackContentTest::trackWithEmptyClip()).getId();
    FakeLayer layer;
    layer.take[id] = {{{62, 80, 240, 120}}, {}, {7}};
    layer.held = {{id, 64, 70, 480, 9}, {other, 65, 70, 480, 10}};
    const EditableNotes notes(seq, &layer, 900);
    CHECK(notes.isHeld(recorded(0, 9)));
    CHECK_FALSE(notes.isHeld(recorded(0, 7)));
    CHECK_FALSE(notes.isHeld(sequenceNote(seq, 0, 0)));
    CHECK_FALSE(notes.isHeld(recorded(0, 10)));
    CHECK_FALSE(EditableNotes(seq, nullptr, 900).isHeld(recorded(0, 9)));
}

TEST_CASE("Only the given clip's notes are editable", "[edit][editable-notes]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    const ClipId first = seq.addClip(0, MidiClip{0, 1920, 0, {{{60, 100, 0, 480}}, {}}});
    const ClipId second = seq.addClip(0, MidiClip{1920, 1920, 0, {{{62, 100, 0, 480}, {64, 100, 480, 480}}, {}}});
    const EditableNotes notes(seq, nullptr, 0);
    const auto inSecond = notes.inClip(0, second);
    REQUIRE(inSecond.size() == 2);
    CHECK(inSecond[0] == std::pair{NoteRef{0, second, 0}, MidiNote{62, 100, 1920, 480}});
    CHECK(inSecond[1] == std::pair{NoteRef{0, second, 1}, MidiNote{64, 100, 2400, 480}});
    CHECK(refsInClip(notes, 0, first) == std::vector<NoteRef>{{0, first, 0}});
}

TEST_CASE("Recorded notes come with the clip's notes on their track", "[edit][editable-notes]")
{
    MidiSequence seq;
    const TrackId id = seq.addTrack(TrackContentTest::trackWithEmptyClip()).getId();
    const ClipId first = seq.addClip(0, MidiClip{0, 1920, 0, {{{60, 100, 0, 480}}, {}}});
    const ClipId second = seq.addClip(0, MidiClip{1920, 1920, 0, {{{62, 100, 0, 480}}, {}}});
    FakeLayer layer;
    layer.take[id] = {{{62, 80, 240, 120}}, {}, {7}};
    const EditableNotes notes(seq, &layer, 900);
    CHECK(refsInClip(notes, 0, first) == std::vector<NoteRef>{{0, first, 0}, recorded(0, 7)});
    CHECK(refsInClip(notes, 0, second) == std::vector<NoteRef>{{0, second, 0}, recorded(0, 7)});
    CHECK(refsInClip(notes, 0, ClipId{}) == std::vector<NoteRef>{recorded(0, 7)});
}
