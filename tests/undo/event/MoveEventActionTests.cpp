#include "model/controller/ControllerKind.h"
#include "support/MidiEventTestHelpers.h"
#include "undo/event/MoveEventAction.h"
#include <catch2/catch_test_macros.hpp>
#include <utility>
#include <vector>

namespace
{
const ControllerKind program = ControllerKind::programChange();

ClipId addClip(MidiSequence& seq, int start, int length, std::vector<MidiEvent> contentEvents = {})
{
    return seq.addClip(0, MidiClip{start, length, 0, {{}, std::move(contentEvents)}});
}
} // namespace

TEST_CASE("An event moved into another clip leaves its own", "[undo][clip][move-event]")
{
    MidiSequence seq;
    seq.addTrack();
    const auto a = addClip(seq, 0, 1920, {program.point(960, 5)});
    const auto b = addClip(seq, 3840, 1920);
    MoveEventAction move(&seq, a, 0, 4000);
    REQUIRE(move.perform());
    CHECK(seq.getClip(a).songEvents().empty());
    CHECK(seq.getClip(b).songEvents() == std::vector<MidiEvent>{program.point(4000, 5)});
    CHECK(move.getClip() == b);
    CHECK(move.getIndex() == 0);
}

TEST_CASE("A controller event moved into another clip stays a step", "[undo][clip][move-event]")
{
    const auto cc7 = ControllerKind::controlChange(7);
    MidiSequence seq;
    seq.addTrack();
    const auto a = addClip(seq, 0, 1920, {cc7.point(0, 10), cc7.point(960, 10), cc7.point(960, 20)});
    const auto b = addClip(seq, 3840, 1920, {cc7.point(0, 50)});
    MoveEventAction move(&seq, a, 2, 4000);
    REQUIRE(move.perform());
    CHECK(seq.getClip(a).songEvents() == std::vector<MidiEvent>{cc7.point(0, 10)});
    CHECK(seq.getClip(b).songEvents() ==
          std::vector<MidiEvent>{cc7.point(3840, 50), cc7.point(4000, 50), cc7.point(4000, 20)});
    CHECK(move.getClip() == b);
    CHECK(move.getIndex() == 2);
}

TEST_CASE("A program change moves without its bank selects", "[undo][clip][move-event]")
{
    MidiSequence seq;
    seq.addTrack();
    const std::vector<MidiEvent> banks{ControllerKind::controlChange(0).point(960, 8),
                                       ControllerKind::controlChange(32).point(960, 1)};
    const auto a = addClip(seq, 0, 1920, {banks[0], banks[1], program.point(960, 5)});
    const auto b = addClip(seq, 3840, 1920);
    MoveEventAction move(&seq, a, 2, 4000);
    REQUIRE(move.perform());
    CHECK(seq.getClip(a).songEvents() == banks);
    CHECK(seq.getClip(b).songEvents() == std::vector<MidiEvent>{program.point(4000, 5)});
}

TEST_CASE("An event moved next to its clip extends it", "[undo][clip][move-event]")
{
    MidiSequence seq;
    seq.addTrack();
    const auto a = addClip(seq, 0, 1920, {program.point(960, 5)});
    addClip(seq, 3840, 1920);
    MoveEventAction move(&seq, a, 0, 2000);
    REQUIRE(move.perform());
    CHECK(seq.getClip(a).getStart() == 0);
    CHECK(seq.getClip(a).getEnd() == 3840);
    CHECK(seq.getClip(a).songEvents() == std::vector<MidiEvent>{program.point(2000, 5)});
    CHECK(move.getClip() == a);
    CHECK(move.getIndex() == 0);
}

TEST_CASE("Undoing and redoing an event move puts the clips back whole", "[undo][clip][move-event]")
{
    MidiSequence seq;
    seq.addTrack();
    const auto a = addClip(seq, 0, 1920, {program.point(960, 5)});
    const auto b = addClip(seq, 3840, 1920);
    const auto beforeA = seq.getClip(a);
    const auto beforeB = seq.getClip(b);
    MoveEventAction move(&seq, a, 0, 4000);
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

TEST_CASE("An event of a clip that is gone does not move", "[undo][clip][move-event]")
{
    MidiSequence seq;
    seq.addTrack();
    const auto a = addClip(seq, 0, 1920, {program.point(960, 5)});
    MoveEventAction move(&seq, a, 0, 480);
    seq.removeClip(a);
    CHECK_FALSE(move.perform());
}

TEST_CASE("An event moved past another clip gets a clip of its own", "[undo][clip][move-event]")
{
    MidiSequence seq;
    seq.addTrack();
    const auto a = addClip(seq, 0, 1920, {program.point(960, 5)});
    addClip(seq, 3840, 1920);
    MoveEventAction move(&seq, a, 0, 9600);
    REQUIRE(move.perform());
    REQUIRE(seq.getTrack(0).getClips().size() == 3);
    const auto made = move.getClip();
    CHECK(seq.getClip(made).getStart() == 9600);
    CHECK(seq.getClip(made).getEnd() == 11520);
    CHECK(seq.getClip(made).songEvents() == std::vector<MidiEvent>{program.point(9600, 5)});

    REQUIRE(move.undo());
    CHECK(seq.getTrack(0).getClips().size() == 2);
    CHECK(seq.getClip(a).songEvents() == std::vector<MidiEvent>{program.point(960, 5)});
    REQUIRE(move.perform());
    CHECK(seq.getTrack(0).getClips().size() == 3);
    CHECK(seq.locate(made).has_value());
}
