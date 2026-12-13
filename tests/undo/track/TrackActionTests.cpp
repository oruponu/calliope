#include "model/MidiSequence.h"
#include "model/clip/MidiClip.h"
#include "model/event/MidiNote.h"
#include "model/track/MidiTrack.h"
#include "model/track/TrackId.h"
#include "support/MidiNoteTestHelpers.h"
#include "support/TrackContentTestHelpers.h"
#include "undo/track/ChannelChangeAction.h"
#include "undo/track/TrackAddAction.h"
#include "undo/track/TrackMoveAction.h"
#include "undo/track/TrackRemoveAction.h"
#include <catch2/catch_test_macros.hpp>
#include <utility>
#include <vector>

using TrackContentTest::clipOf;
using TrackContentTest::notesOf;

TEST_CASE("redoing a track addition restores the same id", "[undo][track]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    TrackAddAction action(&seq, seq.getNumTracks());
    action.perform();
    REQUIRE(action.getAddedIndex() == 1);
    const TrackId added = seq.getTrack(1).getId();

    action.undo();
    CHECK(seq.getNumTracks() == 1);
    CHECK(seq.indexOf(added) == -1);

    action.perform();
    CHECK(seq.getNumTracks() == 2);
    CHECK(seq.getTrack(1).getId() == added);
}

TEST_CASE("undoing and redoing a track addition in the middle keeps its index and id", "[undo][track]")
{
    MidiSequence seq;
    const TrackId first = seq.addTrack(TrackContentTest::trackWithEmptyClip()).getId();
    const TrackId second = seq.addTrack(TrackContentTest::trackWithEmptyClip()).getId();
    TrackAddAction action(&seq, 1);
    action.perform();
    const TrackId added = seq.getTrack(1).getId();
    CHECK(seq.indexOf(first) == 0);
    CHECK(seq.indexOf(second) == 2);

    action.undo();
    CHECK(seq.indexOf(added) == -1);
    CHECK(seq.indexOf(second) == 1);

    action.perform();
    CHECK(seq.indexOf(added) == 1);
    CHECK(seq.indexOf(second) == 2);
}

TEST_CASE("redoing a track addition makes routes to it resolve again", "[undo][track]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    TrackAddAction action(&seq, seq.getNumTracks());
    action.perform();
    const TrackId added = seq.getTrack(1).getId();
    seq.setTrackRouteTarget(0, added);

    action.undo();
    CHECK(seq.resolveRouteTarget(0) == seq.getTrack(0).getId());

    action.perform();
    CHECK(seq.resolveRouteTarget(0) == added);
}

TEST_CASE("redoing the addition of a given track restores its contents and id", "[undo][track]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    MidiTrack track;
    track.setName("Bass");
    track.addClip(MidiClip{0, 0, 0, {{{40, 90, 0, 480}}, {}}});
    TrackAddAction action(&seq, 0, track);
    action.perform();
    const TrackId added = seq.getTrack(0).getId();
    CHECK(seq.getTrack(0).getName() == "Bass");

    action.undo();
    action.perform();
    CHECK(seq.getTrack(0).getId() == added);
    CHECK(notesOf(seq.getTrack(0)) == std::vector<MidiNote>{{40, 90, 0, 480}});
}

TEST_CASE("undoing a track move restores the previous order", "[undo][track]")
{
    MidiSequence seq;
    const TrackId first = seq.addTrack(TrackContentTest::trackWithEmptyClip()).getId();
    const TrackId second = seq.addTrack(TrackContentTest::trackWithEmptyClip()).getId();
    const TrackId third = seq.addTrack(TrackContentTest::trackWithEmptyClip()).getId();
    TrackMoveAction action(&seq, {1, 2, 0});
    action.perform();
    CHECK(seq.indexOf(first) == 2);

    action.undo();
    CHECK(seq.indexOf(first) == 0);
    CHECK(seq.indexOf(second) == 1);
    CHECK(seq.indexOf(third) == 2);
}

TEST_CASE("undoing a track removal restores the track at its index with its id", "[undo][track]")
{
    MidiSequence seq;
    const TrackId first = seq.addTrack(TrackContentTest::trackWithEmptyClip()).getId();
    const TrackId second = seq.addTrack(TrackContentTest::trackWithEmptyClip()).getId();
    const TrackId third = seq.addTrack(TrackContentTest::trackWithEmptyClip()).getId();
    TrackRemoveAction action(&seq, 1);
    action.perform();
    CHECK(seq.getNumTracks() == 2);
    CHECK(seq.indexOf(second) == -1);

    action.undo();
    CHECK(seq.indexOf(first) == 0);
    CHECK(seq.indexOf(second) == 1);
    CHECK(seq.indexOf(third) == 2);
}

TEST_CASE("undoing a track removal restores its contents", "[undo][track]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.setTrackName(1, "Bass");
    seq.setTrackChannel(1, 2);
    seq.addNote(clipOf(seq, 1), {40, 90, 0, 480});
    seq.addNote(clipOf(seq, 1), {43, 80, 480, 240});
    TrackRemoveAction action(&seq, 1);
    action.perform();
    action.undo();

    const MidiTrack& restored = seq.getTrack(1);
    CHECK(restored.getName() == "Bass");
    CHECK(restored.getChannel() == 2);
    CHECK(notesOf(restored) == std::vector<MidiNote>{{40, 90, 0, 480}, {43, 80, 480, 240}});
}

TEST_CASE("undoing a track removal makes routes to it resolve again", "[undo][track]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    const TrackId target = seq.addTrack(TrackContentTest::trackWithEmptyClip()).getId();
    seq.setTrackRouteTarget(0, target);
    TrackRemoveAction action(&seq, 1);
    action.perform();
    CHECK(seq.resolveRouteTarget(0) == seq.getTrack(0).getId());

    action.undo();
    CHECK(seq.resolveRouteTarget(0) == target);
}

TEST_CASE("a channel change reports the track before changing its channel", "[undo][track]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    std::vector<std::pair<int, int>> reports;
    ChannelChangeAction action(&seq, 1, 1, 5,
                               [&](int index) { reports.emplace_back(index, seq.getTrack(index).getChannel()); });

    action.perform();
    CHECK(seq.getTrack(1).getChannel() == 5);
    action.undo();
    CHECK(seq.getTrack(1).getChannel() == 1);
    CHECK(reports == std::vector<std::pair<int, int>>{{1, 1}, {1, 5}});
}
