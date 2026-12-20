#include "edit/clip/ClipPlacement.h"
#include "edit/controller/ControllerPointEdits.h"
#include "edit/controller/ProgramChangeEdits.h"
#include "support/MidiEventTestHelpers.h"
#include "undo/event/MovePointsAction.h"
#include "undo/event/PastePointsAction.h"
#include <catch2/catch_test_macros.hpp>
#include <map>
#include <set>
#include <utility>
#include <vector>

namespace
{
const ControllerKind cc7 = ControllerKind::controlChange(7);

ClipId addClip(MidiSequence& seq, int start, int length, std::vector<MidiEvent> contentEvents = {})
{
    return seq.addClip(0, MidiClip{start, length, 0, {{}, std::move(contentEvents)}});
}

ControllerPointEditResult moved(const MidiSequence& seq, ClipId clip, const std::set<int>& points, int anchor, int tick)
{
    const auto events = seq.getClip(clip).songEvents();
    return ControllerPointEdits::move(events, cc7, points, anchor, tick,
                                      cc7.valueOf(events[static_cast<size_t>(anchor)]));
}
} // namespace

TEST_CASE("A point moved into another clip leaves its own", "[undo][clip][points]")
{
    MidiSequence seq;
    seq.addTrack();
    const auto a = addClip(seq, 0, 1920, {cc7.point(0, 10), cc7.point(960, 20)});
    const auto b = addClip(seq, 3840, 1920);
    MovePointsAction move(&seq, a, cc7, moved(seq, a, {1}, 1, 4000), &ClipPlacement::placeMoved);
    REQUIRE(move.perform());
    CHECK(seq.getClip(a).songEvents() == std::vector<MidiEvent>{cc7.point(0, 10)});
    CHECK(seq.getClip(a).getEnd() == 1920);
    CHECK(seq.getClip(b).songEvents() == std::vector<MidiEvent>{cc7.point(4000, 20)});
    CHECK(move.getPlaced().selected == std::map<ClipId, std::set<int>>{{b, {0}}});
    CHECK(move.getPlaced().landed == std::vector<ClipId>{b});
}

TEST_CASE("Points moved across a clip boundary split", "[undo][clip][points]")
{
    MidiSequence seq;
    seq.addTrack();
    const auto a = addClip(seq, 0, 1920, {cc7.point(0, 10), cc7.point(960, 20)});
    const auto b = addClip(seq, 3840, 1920);
    MovePointsAction move(&seq, a, cc7, moved(seq, a, {0, 1}, 0, 3000), &ClipPlacement::placeMoved);
    REQUIRE(move.perform());
    CHECK(seq.getClip(a).songEvents() == std::vector<MidiEvent>{cc7.point(3000, 10)});
    CHECK(seq.getClip(a).getStart() == 0);
    CHECK(seq.getClip(a).getEnd() == 3840);
    CHECK(seq.getClip(b).songEvents() == std::vector<MidiEvent>{cc7.point(3960, 20)});
    CHECK(move.getPlaced().selected == std::map<ClipId, std::set<int>>{{a, {0}}, {b, {0}}});
    CHECK(move.getPlaced().landed == std::vector<ClipId>{a, b});
}

TEST_CASE("Points moved into another clip keep the points between them", "[undo][clip][points]")
{
    MidiSequence seq;
    seq.addTrack();
    const auto a = addClip(seq, 0, 1920, {cc7.point(0, 10), cc7.point(960, 20)});
    const auto b = addClip(seq, 3840, 1920, {cc7.point(160, 70), cc7.point(660, 80), cc7.point(1120, 90)});
    MovePointsAction move(&seq, a, cc7, moved(seq, a, {0, 1}, 0, 4000), &ClipPlacement::placeMoved);
    REQUIRE(move.perform());
    CHECK(seq.getClip(a).songEvents().empty());
    CHECK(seq.getClip(b).songEvents() ==
          std::vector<MidiEvent>{cc7.point(4000, 10), cc7.point(4500, 80), cc7.point(4960, 20)});
    CHECK(move.getPlaced().selected == std::map<ClipId, std::set<int>>{{b, {0, 2}}});
}

TEST_CASE("The points left in the clip stay selected at their new indices", "[undo][clip][points]")
{
    MidiSequence seq;
    seq.addTrack();
    const auto a = addClip(seq, 3840, 1920, {cc7.point(0, 10), cc7.point(960, 20)});
    const auto b = addClip(seq, 0, 1920);
    MovePointsAction move(&seq, a, cc7, moved(seq, a, {0, 1}, 1, 1900 + 960), &ClipPlacement::placeMoved);
    REQUIRE(move.perform());
    CHECK(seq.getClip(b).songEvents() == std::vector<MidiEvent>{cc7.point(1900, 10)});
    CHECK(seq.getClip(a).songEvents() == std::vector<MidiEvent>{cc7.point(2860, 20)});
    CHECK(move.getPlaced().selected == std::map<ClipId, std::set<int>>{{a, {0}}, {b, {0}}});
}

TEST_CASE("A program change moves with its bank selects", "[undo][clip][points]")
{
    MidiSequence seq;
    seq.addTrack();
    const auto bankAt = [](int tick, int number, int value)
    { return ControllerKind::controlChange(number).point(tick, value); };
    const auto program = ControllerKind::programChange();
    const auto a = addClip(seq, 0, 1920, {bankAt(960, 0, 8), bankAt(960, 32, 1), program.point(960, 5)});
    const auto b = addClip(seq, 3840, 1920);
    MovePointsAction move(&seq, a, program, ProgramChangeEdits::move(seq.getClip(a).songEvents(), {2}, 2, 4000),
                          &ClipPlacement::placeMoved);
    REQUIRE(move.perform());
    CHECK(seq.getClip(a).songEvents().empty());
    CHECK(seq.getClip(b).songEvents() ==
          std::vector<MidiEvent>{bankAt(4000, 0, 8), bankAt(4000, 32, 1), program.point(4000, 5)});
    CHECK(move.getPlaced().selected == std::map<ClipId, std::set<int>>{{b, {2}}});
}

TEST_CASE("A move that stays in the clip keeps the edited events as they are", "[undo][clip][points]")
{
    MidiSequence seq;
    seq.addTrack();
    const auto a = addClip(seq, 0, 1920, {cc7.point(0, 10), cc7.point(480, 20), cc7.point(960, 30)});
    const auto edit = moved(seq, a, {0}, 0, 1200);
    MovePointsAction move(&seq, a, cc7, edit, &ClipPlacement::placeMoved);
    REQUIRE(move.perform());
    CHECK(seq.getClip(a).songEvents() == edit.events);
    CHECK(move.getPlaced().selected == std::map<ClipId, std::set<int>>{{a, edit.selected}});
    CHECK(move.getPlaced().landed == std::vector<ClipId>{a});
}

TEST_CASE("A far move extends the clip and a far added point makes one", "[undo][clip][points]")
{
    MidiSequence seq;
    seq.addTrack();
    const auto a = addClip(seq, 0, 1920, {cc7.point(0, 10), cc7.point(960, 20)});
    const auto edit = moved(seq, a, {1}, 1, 9600);

    SECTION("moved")
    {
        MovePointsAction move(&seq, a, cc7, edit, &ClipPlacement::placeMoved);
        REQUIRE(move.perform());
        CHECK(seq.getTrack(0).getClips().size() == 1);
        CHECK(seq.getClip(a).getEnd() == 11520);
        CHECK(seq.getClip(a).songEvents() == edit.events);
    }
    SECTION("added")
    {
        MovePointsAction add(&seq, a, cc7, edit, &ClipPlacement::place);
        REQUIRE(add.perform());
        REQUIRE(seq.getTrack(0).getClips().size() == 2);
        CHECK(seq.getClip(a).getEnd() == 1920);
        const auto& made = seq.getTrack(0).getClips()[1];
        CHECK(made.getStart() == 9600);
        CHECK(made.getEnd() == 11520);
        CHECK(made.songEvents() == std::vector<MidiEvent>{cc7.point(9600, 20)});
        CHECK(add.getPlaced().landed == std::vector<ClipId>{made.getId()});
    }
}

TEST_CASE("Pasted points go to the clips they land in", "[undo][clip][points]")
{
    MidiSequence seq;
    const auto track = seq.addTrack().getId();
    const auto a = addClip(seq, 0, 1920);
    const auto b = addClip(seq, 3840, 1920, {cc7.point(160, 70), cc7.point(660, 80)});
    PastePointsAction paste(&seq, track, a, {cc7, {{0, 10, true}, {3000, 20, true}}}, 1000);
    REQUIRE(paste.perform());
    CHECK(seq.getClip(a).songEvents() == std::vector<MidiEvent>{cc7.point(1000, 10)});
    CHECK(seq.getClip(b).songEvents() == std::vector<MidiEvent>{cc7.point(4000, 20), cc7.point(4500, 80)});
    CHECK(paste.getPlaced().landed == std::vector<ClipId>{a, b});
    CHECK(paste.getPlaced().selected == std::map<ClipId, std::set<int>>{{a, {0}}, {b, {0}}});

    REQUIRE(paste.undo());
    CHECK(seq.getClip(a).songEvents().empty());
    CHECK(seq.getClip(b).songEvents() == std::vector<MidiEvent>{cc7.point(4000, 70), cc7.point(4500, 80)});
}

TEST_CASE("Undoing and redoing a point move puts the clips back whole", "[undo][clip][points]")
{
    MidiSequence seq;
    seq.addTrack();
    const auto a = addClip(seq, 0, 1920, {cc7.point(0, 10), cc7.point(960, 20)});
    const auto b = addClip(seq, 3840, 1920);
    const auto beforeA = seq.getClip(a);
    const auto beforeB = seq.getClip(b);
    MovePointsAction move(&seq, a, cc7, moved(seq, a, {1}, 1, 4000), &ClipPlacement::placeMoved);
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

TEST_CASE("A point moved past another clip gets a clip of its own", "[undo][clip][points]")
{
    MidiSequence seq;
    seq.addTrack();
    const auto a = addClip(seq, 0, 1920, {cc7.point(960, 20)});
    addClip(seq, 3840, 1920);
    MovePointsAction move(&seq, a, cc7, moved(seq, a, {0}, 0, 9600), &ClipPlacement::placeMoved);
    REQUIRE(move.perform());
    REQUIRE(seq.getTrack(0).getClips().size() == 3);
    REQUIRE(move.getPlaced().landed.size() == 1);
    const auto made = move.getPlaced().landed.front();
    CHECK(seq.getClip(made).getStart() == 9600);
    CHECK(seq.getClip(made).getEnd() == 11520);
    CHECK(seq.getClip(made).songEvents() == std::vector<MidiEvent>{cc7.point(9600, 20)});

    REQUIRE(move.undo());
    CHECK(seq.getTrack(0).getClips().size() == 2);
    CHECK(seq.getClip(a).songEvents() == std::vector<MidiEvent>{cc7.point(960, 20)});
    REQUIRE(move.perform());
    CHECK(seq.getTrack(0).getClips().size() == 3);
    CHECK(seq.locate(made).has_value());
}
