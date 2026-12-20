#include "model/MidiSequence.h"
#include "model/clip/ClipFlattening.h"
#include "model/clip/ClipId.h"
#include "model/clip/MidiClip.h"
#include "model/controller/ControllerPointConversion.h"
#include "model/track/TrackId.h"
#include "support/MidiEventTestHelpers.h"
#include "support/MidiNoteTestHelpers.h"
#include "support/NoteRefStringMaker.h"
#include "support/TrackContentTestHelpers.h"
#include "undo/event/RecordTakeAction.h"
#include <catch2/catch_test_macros.hpp>
#include <map>
#include <vector>

using TrackContentTest::trackWith;

namespace
{
MidiEvent ccAt(int tick, int value)
{
    return {.type = MidiEvent::Type::ControlChange, .tick = tick, .data1 = 7, .data2 = value};
}

const MidiClip& lastClip(const MidiSequence& seq, int trackIndex)
{
    return seq.getTrack(trackIndex).getClips().back();
}

std::vector<int> clipStarts(const MidiSequence& seq, int trackIndex)
{
    std::vector<int> starts;
    for (const auto& clip : seq.getTrack(trackIndex).getClips())
        starts.push_back(clip.getStart());
    return starts;
}
} // namespace

TEST_CASE("Recording makes a new clip on each track that got notes or events", "[undo][record]")
{
    MidiSequence seq;
    const TrackId piano = seq.addTrack(trackWith({{60, 100, 0, 480}})).getId();
    const TrackId bass = seq.addTrack(trackWith({{40, 100, 0, 480}})).getId();
    RecordTakeAction action(&seq, Take{{piano, {{{64, 90, 240, 240}}, {}}}, {bass, {{}, {ccAt(480, 20)}}}});

    action.perform();
    REQUIRE(seq.getTrack(0).getClips().size() == 2);
    REQUIRE(seq.getTrack(1).getClips().size() == 2);
    CHECK(lastClip(seq, 0).getContent().notes == std::vector<MidiNote>{{64, 90, 240, 240}});
    CHECK(lastClip(seq, 1).getContent().events == convertStepsToPoints({ccAt(480, 20)}));

    action.undo();
    CHECK(seq.getTrack(0).getClips().size() == 1);
    CHECK(seq.getTrack(1).getClips().size() == 1);
}

TEST_CASE("The new clip spans the bars of what was recorded", "[undo][record]")
{
    MidiSequence seq;
    const TrackId id = seq.addTrack(trackWith({})).getId();
    RecordTakeAction action(&seq, Take{{id, {{{64, 90, 2000, 500}}, {ccAt(6000, 20)}}}});

    action.perform();
    CHECK(lastClip(seq, 0).getStart() == 1920);
    CHECK(lastClip(seq, 0).getLength() == 5760);
    CHECK(lastClip(seq, 0).getContentOffset() == 0);
}

TEST_CASE("Recorded notes and events sound where they were played", "[undo][record]")
{
    MidiSequence seq;
    const TrackId id = seq.addTrack(trackWith({})).getId();
    RecordTakeAction action(&seq, Take{{id, {{{64, 90, 2000, 500}}, {ccAt(6000, 20)}}}});

    action.perform();
    const auto& clip = lastClip(seq, 0);
    CHECK(clip.getContent().notes.front().startTick == 80);
    CHECK(clip.getContent().events.front().tick == 4080);
    const auto& clips = seq.getTrack(0).getClips();
    CHECK(ClipFlattening::playedNotes(clips).front().startTick == 2000);
    CHECK(ClipFlattening::playedEvents(clips).front().tick == 6000);
}

TEST_CASE("A track's existing clips are left as they were", "[undo][record]")
{
    MidiSequence seq;
    const TrackId id = seq.addTrack(trackWith({{60, 100, 0, 480}}, {ccAt(0, 10), ccAt(960, 30)})).getId();
    const auto before = seq.getTrack(0).getClips().front();
    RecordTakeAction action(&seq, Take{{id, {{{64, 90, 240, 240}}, {ccAt(480, 20)}}}});

    action.perform();
    REQUIRE(seq.getTrack(0).getClips().size() == 2);
    CHECK(clipStarts(seq, 0) == std::vector{0, 0});
    CHECK(seq.getTrack(0).getClips().front() == before);

    action.undo();
    REQUIRE(seq.getTrack(0).getClips().size() == 1);
    CHECK(seq.getTrack(0).getClips().front() == before);
}

TEST_CASE("A track that got nothing gets no clip", "[undo][record]")
{
    MidiSequence seq;
    const TrackId piano = seq.addTrack(trackWith({})).getId();
    const TrackId bass = seq.addTrack(trackWith({})).getId();
    RecordTakeAction action(&seq, Take{{piano, {{{60, 90, 0, 120}}, {}}}, {bass, {}}});

    action.perform();
    CHECK(seq.getTrack(0).getClips().size() == 2);
    CHECK(seq.getTrack(1).getClips().size() == 1);
}

TEST_CASE("Redo puts the recorded clip back with the same id", "[undo][record]")
{
    MidiSequence seq;
    const TrackId id = seq.addTrack(trackWith({})).getId();
    RecordTakeAction action(&seq, Take{{id, {{{64, 90, 240, 240}}, {ccAt(480, 20)}}}});

    action.perform();
    const auto recorded = lastClip(seq, 0);
    action.undo();
    action.perform();
    REQUIRE(seq.getTrack(0).getClips().size() == 2);
    CHECK(lastClip(seq, 0).getId() == recorded.getId());
    CHECK(lastClip(seq, 0) == recorded);
}

TEST_CASE("recorded events from several passes go in tick order", "[undo][record]")
{
    MidiSequence seq;
    const TrackId id = seq.addTrack(trackWith({})).getId();
    RecordTakeAction action(&seq, Take{{id, {{}, {ccAt(900, 1), ccAt(100, 2), ccAt(100, 3)}}}});

    action.perform();
    CHECK(lastClip(seq, 0).getContent().events == convertStepsToPoints({ccAt(100, 2), ccAt(100, 3), ccAt(900, 1)}));
}

TEST_CASE("a recorded take is written by track id after indices shift", "[undo][record]")
{
    MidiSequence seq;
    seq.addTrack(trackWith({}));
    const TrackId second = seq.addTrack(trackWith({})).getId();
    RecordTakeAction action(&seq, Take{{second, {{{64, 90, 0, 120}}, {}}}});

    seq.removeTrack(0);
    action.perform();
    CHECK(lastClip(seq, 0).getContent().notes == std::vector<MidiNote>{{64, 90, 0, 120}});

    action.undo();
    CHECK(seq.getTrack(0).getClips().size() == 1);
}

TEST_CASE("a track that no longer exists is skipped", "[undo][record]")
{
    MidiSequence seq;
    const TrackId kept = seq.addTrack(trackWith({})).getId();
    const TrackId removed = seq.addTrack(trackWith({})).getId();
    seq.removeTrack(1);
    RecordTakeAction action(&seq, Take{{kept, {{{60, 90, 0, 120}}, {}}}, {removed, {{{62, 90, 0, 120}}, {}}}});

    action.perform();
    CHECK(seq.getNumTracks() == 1);
    CHECK(lastClip(seq, 0).getContent().notes == std::vector<MidiNote>{{60, 90, 0, 120}});

    action.undo();
    CHECK(seq.getTrack(0).getClips().size() == 1);
}

TEST_CASE("each recorded note id is mapped to where it was added", "[undo][record]")
{
    MidiSequence seq;
    const TrackId first = seq.addTrack(trackWith({{60, 100, 0, 480}, {62, 100, 480, 480}})).getId();
    const TrackId second = seq.addTrack(trackWith({})).getId();
    RecordTakeAction action(&seq, Take{{first, {{{64, 90, 0, 240}, {65, 90, 240, 240}}, {}, {5, 3}}},
                                       {second, {{{67, 90, 0, 240}}, {}, {8}}}});

    action.perform();
    const auto firstClip = lastClip(seq, 0).getId();
    const auto secondClip = lastClip(seq, 1).getId();
    CHECK(action.getCommittedNotes() ==
          std::map<int, NoteRef>{{3, {0, firstClip, 1}}, {5, {0, firstClip, 0}}, {8, {1, secondClip, 0}}});
}

TEST_CASE("a recorded track that no longer exists maps no ids", "[undo][record]")
{
    MidiSequence seq;
    seq.addTrack();
    RecordTakeAction action(&seq, Take{{TrackId{99}, {{{64, 90, 0, 240}}, {}, {5}}}});

    action.perform();
    CHECK(action.getCommittedNotes().empty());
}

TEST_CASE("each recording track's new clip is reported", "[undo][record]")
{
    MidiSequence seq;
    const TrackId piano = seq.addTrack().getId();
    const TrackId bass = seq.addTrack(trackWith({{40, 100, 0, 480}})).getId();
    RecordTakeAction action(&seq, Take{{piano, {{{64, 90, 240, 240}}, {}}}, {bass, {{}, {ccAt(480, 20)}}}});

    action.perform();
    CHECK(action.getAddedClips() ==
          std::map<TrackId, ClipId>{{piano, lastClip(seq, 0).getId()}, {bass, lastClip(seq, 1).getId()}});
}

TEST_CASE("A take over an existing clip is not cut short", "[undo][record]")
{
    MidiSequence seq;
    const TrackId id = seq.addTrack().getId();
    seq.addClip(0, MidiClip{1920, 1920, 0, {}});
    RecordTakeAction action(&seq, Take{{id, {{{60, 100, 0, 3000}}, {}}}});

    action.perform();
    const auto& recorded = seq.getTrack(0).getClips().front();
    CHECK(recorded.getStart() == 0);
    CHECK(recorded.getEnd() == 3840);
}
