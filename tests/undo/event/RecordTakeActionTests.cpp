#include "model/MidiSequence.h"
#include "model/clip/ClipFlattening.h"
#include "model/clip/MidiClip.h"
#include "model/controller/ControllerPointConversion.h"
#include "model/controller/ControllerRamps.h"
#include "model/track/OnlyClip.h"
#include "support/MidiEventTestHelpers.h"
#include "support/MidiNoteTestHelpers.h"
#include "support/NoteRefStringMaker.h"
#include "support/TrackContentTestHelpers.h"
#include "undo/event/RecordTakeAction.h"
#include <catch2/catch_test_macros.hpp>
#include <map>
#include <vector>

using TrackContentTest::eventsOf;
using TrackContentTest::notesOf;

namespace
{
MidiEvent ccAt(int tick, int value)
{
    return {.type = MidiEvent::Type::ControlChange, .tick = tick, .data1 = 7, .data2 = value};
}

MidiTrack trackWith(std::vector<MidiNote> notes, std::vector<MidiEvent> events)
{
    MidiTrack track;
    track.addClip(MidiClip{0, 0, 0, {notes, events}});
    return track;
}
} // namespace

TEST_CASE("a recorded take is added and removed again by undo", "[undo][record]")
{
    MidiSequence seq;
    const TrackId id = seq.addTrack(trackWith({{60, 100, 0, 480}}, {ccAt(0, 10), ccAt(960, 30)})).getId();
    RecordTakeAction action(&seq, Take{{id, {{{64, 90, 240, 240}}, {ccAt(480, 20), ccAt(1440, 40)}}}});

    action.perform();
    CHECK(notesOf(seq.getTrack(0)) == std::vector<MidiNote>{{60, 100, 0, 480}, {64, 90, 240, 240}});
    CHECK(eventsOf(seq.getTrack(0)) ==
          convertStepsToPoints({ccAt(0, 10), ccAt(480, 20), ccAt(960, 30), ccAt(1440, 40)}));

    action.undo();
    CHECK(notesOf(seq.getTrack(0)) == std::vector<MidiNote>{{60, 100, 0, 480}});
    CHECK(eventsOf(seq.getTrack(0)) == std::vector<MidiEvent>{ccAt(0, 10), ccAt(960, 30)});

    action.perform();
    CHECK(notesOf(seq.getTrack(0)).size() == 2);
    CHECK(eventsOf(seq.getTrack(0)) ==
          convertStepsToPoints({ccAt(0, 10), ccAt(480, 20), ccAt(960, 30), ccAt(1440, 40)}));
}

TEST_CASE("recorded events from several passes go in tick order after existing ones", "[undo][record]")
{
    MidiSequence seq;
    const TrackId id = seq.addTrack(trackWith({}, {ccAt(100, 0)})).getId();
    RecordTakeAction action(&seq, Take{{id, {{}, {ccAt(900, 1), ccAt(100, 2), ccAt(100, 3)}}}});

    action.perform();
    CHECK(eventsOf(seq.getTrack(0)) == convertStepsToPoints({ccAt(100, 0), ccAt(100, 2), ccAt(100, 3), ccAt(900, 1)}));

    action.undo();
    CHECK(eventsOf(seq.getTrack(0)) == std::vector<MidiEvent>{ccAt(100, 0)});
}

TEST_CASE("a recorded take is written by track id after indices shift", "[undo][record]")
{
    MidiSequence seq;
    seq.addTrack();
    const TrackId second = seq.addTrack().getId();
    RecordTakeAction action(&seq, Take{{second, {{{64, 90, 0, 120}}, {}}}});

    seq.removeTrack(0);
    action.perform();
    CHECK(notesOf(seq.getTrack(0)) == std::vector<MidiNote>{{64, 90, 0, 120}});

    action.undo();
    CHECK(notesOf(seq.getTrack(0)).empty());
}

TEST_CASE("a track that no longer exists is skipped", "[undo][record]")
{
    MidiSequence seq;
    const TrackId kept = seq.addTrack().getId();
    const TrackId removed = seq.addTrack().getId();
    seq.removeTrack(1);
    RecordTakeAction action(&seq, Take{{kept, {{{60, 90, 0, 120}}, {}}}, {removed, {{{62, 90, 0, 120}}, {}}}});

    action.perform();
    CHECK(seq.getNumTracks() == 1);
    CHECK(notesOf(seq.getTrack(0)) == std::vector<MidiNote>{{60, 90, 0, 120}});

    action.undo();
    CHECK(notesOf(seq.getTrack(0)).empty());
}

TEST_CASE("a take across two tracks is added and undone together", "[undo][record]")
{
    MidiSequence seq;
    const TrackId piano = seq.addTrack().getId();
    const TrackId bass = seq.addTrack().getId();
    RecordTakeAction action(&seq, Take{{piano, {{{60, 90, 0, 240}}, {}}}, {bass, {{{40, 90, 240, 240}}, {}}}});

    action.perform();
    CHECK(notesOf(seq.getTrack(0)).size() == 1);
    CHECK(notesOf(seq.getTrack(1)).size() == 1);

    action.undo();
    CHECK(notesOf(seq.getTrack(0)).empty());
    CHECK(notesOf(seq.getTrack(1)).empty());
}

TEST_CASE("each recorded note id is mapped to where it was added", "[undo][record]")
{
    MidiSequence seq;
    const TrackId first = seq.addTrack(trackWith({{60, 100, 0, 480}, {62, 100, 480, 480}}, {})).getId();
    const TrackId second = seq.addTrack().getId();
    RecordTakeAction action(&seq, Take{{first, {{{64, 90, 0, 240}, {65, 90, 240, 240}}, {}, {5, 3}}},
                                       {second, {{{67, 90, 0, 240}}, {}, {8}}}});

    action.perform();
    const auto firstClip = onlyClip(seq.getTrack(0)).getId();
    const auto secondClip = onlyClip(seq.getTrack(1)).getId();
    CHECK(action.getCommittedNotes() ==
          std::map<int, NoteRef>{{3, {0, firstClip, 3}}, {5, {0, firstClip, 2}}, {8, {1, secondClip, 0}}});
}

TEST_CASE("a recorded track that no longer exists maps no ids", "[undo][record]")
{
    MidiSequence seq;
    seq.addTrack();
    RecordTakeAction action(&seq, Take{{TrackId{99}, {{{64, 90, 0, 240}}, {}, {5}}}});

    action.perform();
    CHECK(action.getCommittedNotes().empty());
}

TEST_CASE("recorded steps become points with the existing events and come back by undo", "[undo][record]")
{
    MidiSequence seq;
    const TrackId id = seq.addTrack(trackWith({}, {ccAt(0, 10)})).getId();
    RecordTakeAction action(&seq, Take{{id, {{}, {ccAt(960, 30)}}}});

    action.perform();
    CHECK(eventsOf(seq.getTrack(0)) ==
          std::vector<MidiEvent>{
              {.type = MidiEvent::Type::ControlChange, .tick = 0, .data1 = 7, .data2 = 10, .ramp = true},
              {.type = MidiEvent::Type::ControlChange, .tick = 960, .data1 = 7, .data2 = 10, .ramp = true},
              {.type = MidiEvent::Type::ControlChange, .tick = 960, .data1 = 7, .data2 = 30, .ramp = true}});

    action.undo();
    CHECK(eventsOf(seq.getTrack(0)) == std::vector<MidiEvent>{ccAt(0, 10)});
}

TEST_CASE("a value recorded inside a held stretch is held until the next switch", "[undo][record]")
{
    const auto point = [](int tick, int value)
    {
        return MidiEvent{
            .type = MidiEvent::Type::ControlChange, .tick = tick, .data1 = 7, .data2 = value, .ramp = true};
    };
    MidiSequence seq;
    const TrackId id = seq.addTrack(trackWith({}, {point(0, 50), point(960, 50), point(960, 100)})).getId();
    RecordTakeAction action(&seq, Take{{id, {{}, {ccAt(480, 80)}}}});

    action.perform();
    CHECK(eventsOf(seq.getTrack(0)) ==
          std::vector<MidiEvent>{point(0, 50), point(480, 50), point(480, 80), point(960, 80), point(960, 100)});
}

TEST_CASE("a drop recorded before a held drop plays without a ramp", "[undo][record]")
{
    const auto point = [](int tick, int value)
    {
        return MidiEvent{
            .type = MidiEvent::Type::ControlChange, .tick = tick, .data1 = 7, .data2 = value, .ramp = true};
    };
    MidiSequence seq;
    const TrackId id = seq.addTrack(trackWith({}, {point(0, 127), point(1920, 127), point(1920, 0)})).getId();
    RecordTakeAction action(&seq, Take{{id, {{}, {ccAt(960, 0)}}}});

    action.perform();
    CHECK(expandControllerRamps(eventsOf(seq.getTrack(0))) ==
          std::vector<MidiEvent>{ccAt(0, 127), ccAt(960, 0), ccAt(1920, 0)});
}

TEST_CASE("RecordTakeAction grows the clip to hold recorded notes past its end", "[undo][record]")
{
    MidiSequence seq;
    const TrackId id = seq.addTrack().getId();
    RecordTakeAction action(&seq, Take{{id, {{{64, 90, 5000, 240}}, {}, {1}}}});

    action.perform();
    CHECK(onlyClip(seq.getTrack(0)).getLength() == 5760);
    CHECK(ClipFlattening::playedNotes(seq.getTrack(0).getClips()).front().startTick == 5000);
}
