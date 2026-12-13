#include "edit/controller/ControllerPointEdits.h"
#include "model/MidiSequence.h"
#include "model/clip/MidiClip.h"
#include "support/ControllerPointTestHelpers.h"
#include "support/OnlyClip.h"
#include "support/TrackContentTestHelpers.h"
#include "undo/event/ReplaceEventsAction.h"
#include <catch2/catch_test_macros.hpp>

using TrackContentTest::eventsOf;

using namespace ControllerPointTest;

namespace
{
MidiTrack trackWith(const Events& events)
{
    MidiTrack track;
    track.addClip(MidiClip{0, 0, 0, {{}, events}});
    return track;
}
} // namespace

TEST_CASE("replacing events is undone and redone", "[undo][controller]")
{
    const Events before{p(0, 0), other(240)};
    const Events after{p(0, 0), p(480, 64), other(240)};
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    const auto id = onlyClip(seq.addTrack(trackWith(before))).getId();
    ReplaceEventsAction action(&seq, id, after);

    action.perform();
    CHECK(eventsOf(seq.getTrack(1)) == after);

    action.undo();
    CHECK(eventsOf(seq.getTrack(1)) == before);

    action.perform();
    CHECK(eventsOf(seq.getTrack(1)) == after);
}

TEST_CASE("undo brings back the points a move deleted", "[undo][controller]")
{
    const Events before{p(0, 0), p(480, 40), p(960, 80), p(1440, 40)};
    const Events after = ControllerPointEdits::move(before, cc1, {1}, 1, 1200, 40).events;
    MidiSequence seq;
    const auto id = onlyClip(seq.addTrack(trackWith(before))).getId();
    ReplaceEventsAction action(&seq, id, after);

    action.perform();
    action.undo();

    CHECK(eventsOf(seq.getTrack(0)) == before);
}

TEST_CASE("ReplaceEventsAction replaces a clip's events and puts them back", "[undo][controller]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    const auto id = onlyClip(seq.getTrack(0)).getId();
    const std::vector<MidiEvent> after{{.tick = 0, .data1 = 7, .data2 = 90}};
    ReplaceEventsAction action(&seq, id, after);
    action.perform();
    CHECK(seq.getClip(id).getContent().events == after);
    action.undo();
    CHECK(seq.getClip(id).getContent().events.empty());
}

TEST_CASE("Undoing an event edit that grew the clip puts back the clip's range", "[undo][controller]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    const auto id = onlyClip(seq.getTrack(0)).getId();
    ReplaceEventsAction action(&seq, id, {{.tick = 4000, .data1 = 7, .data2 = 90}});
    action.perform();
    CHECK(seq.getClip(id).getLength() == 5760);
    action.undo();
    CHECK(seq.getClip(id).getLength() == 1920);
}
