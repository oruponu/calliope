#include "edit/event/NoteLegato.h"
#include "support/MidiNoteTestHelpers.h"
#include "support/NoteEditStringMaker.h"
#include <catch2/catch_test_macros.hpp>
#include <limits>
#include <utility>
#include <vector>

using Notes = std::vector<std::pair<NoteRef, MidiNote>>;
using Edits = std::vector<NoteEdit>;

namespace
{
Edits bothWithin(const Notes& notes, int overlap)
{
    return NoteLegato::edits(notes, notes, LegatoMode::Both, overlap);
}
} // namespace

TEST_CASE("notes are extended to the start of the next note", "[note][legato]")
{
    const Notes notes{{{0, ClipId{}, 0}, {60, 100, 0, 120}},
                      {{0, ClipId{}, 1}, {62, 100, 480, 120}},
                      {{0, ClipId{}, 2}, {64, 100, 960, 120}}};
    CHECK(bothWithin(notes, 0) == Edits{{{0, ClipId{}, 0}, {.endTick = 480}}, {{0, ClipId{}, 1}, {.endTick = 960}}});
}

TEST_CASE("notes reaching past the next note are cut at its start", "[note][legato]")
{
    const Notes notes{{{0, ClipId{}, 0}, {60, 100, 0, 960}}, {{0, ClipId{}, 1}, {62, 100, 480, 120}}};
    CHECK(bothWithin(notes, 0) == Edits{{{0, ClipId{}, 0}, {.endTick = 480}}});
}

TEST_CASE("notes starting together all end at the next start", "[note][legato]")
{
    const Notes notes{{{0, ClipId{}, 0}, {60, 100, 0, 120}},
                      {{0, ClipId{}, 1}, {64, 100, 0, 240}},
                      {{0, ClipId{}, 2}, {67, 100, 0, 960}},
                      {{0, ClipId{}, 3}, {65, 100, 480, 120}}};
    CHECK(bothWithin(notes, 0) == Edits{{{0, ClipId{}, 0}, {.endTick = 480}},
                                        {{0, ClipId{}, 1}, {.endTick = 480}},
                                        {{0, ClipId{}, 2}, {.endTick = 480}}});
}

TEST_CASE("the next note is looked for on the same track only", "[note][legato]")
{
    const Notes notes{{{0, ClipId{}, 0}, {60, 100, 0, 120}},
                      {{1, ClipId{}, 0}, {48, 100, 240, 120}},
                      {{0, ClipId{}, 1}, {62, 100, 960, 120}}};
    CHECK(bothWithin(notes, 0) == Edits{{{0, ClipId{}, 0}, {.endTick = 960}}});
}

TEST_CASE("notes given out of time order are handled by their starts", "[note][legato]")
{
    const Notes notes{{{0, ClipId{}, 2}, {64, 100, 960, 120}},
                      {{0, ClipId{}, 0}, {60, 100, 0, 120}},
                      {{0, ClipId{}, 1}, {62, 100, 480, 120}}};
    CHECK(bothWithin(notes, 0) == Edits{{{0, ClipId{}, 0}, {.endTick = 480}}, {{0, ClipId{}, 1}, {.endTick = 960}}});
}

TEST_CASE("recorded notes count as notes of their track", "[note][legato]")
{
    const Notes notes{{{0, ClipId{}, 0}, {60, 100, 0, 120}},
                      {{0, ClipId{}, 5, NoteLayer::Recording}, {62, 100, 480, 120}},
                      {{0, ClipId{}, 6, NoteLayer::Recording}, {64, 100, 960, 120}}};
    CHECK(bothWithin(notes, 0) ==
          Edits{{{0, ClipId{}, 0}, {.endTick = 480}}, {{0, ClipId{}, 5, NoteLayer::Recording}, {.endTick = 960}}});
}

TEST_CASE("a positive overlap makes notes overlap the next note", "[note][legato]")
{
    const Notes notes{{{0, ClipId{}, 0}, {60, 100, 0, 120}}, {{0, ClipId{}, 1}, {62, 100, 480, 120}}};
    CHECK(bothWithin(notes, 120) == Edits{{{0, ClipId{}, 0}, {.endTick = 600}}});
}

TEST_CASE("a negative overlap leaves a gap down to one tick", "[note][legato]")
{
    CHECK(bothWithin({{{0, ClipId{}, 0}, {60, 100, 0, 120}}, {{0, ClipId{}, 1}, {62, 100, 480, 120}}}, -120) ==
          Edits{{{0, ClipId{}, 0}, {.endTick = 360}}});
    CHECK(bothWithin({{{0, ClipId{}, 0}, {60, 100, 0, 120}}, {{0, ClipId{}, 1}, {62, 100, 60, 120}}}, -120) ==
          Edits{{{0, ClipId{}, 0}, {.endTick = 1}}});
}

TEST_CASE("an overlap never reaches a later note of the same pitch", "[note][legato]")
{
    CHECK(bothWithin({{{0, ClipId{}, 0}, {60, 100, 0, 120}}, {{0, ClipId{}, 1}, {60, 100, 480, 120}}}, 120) ==
          Edits{{{0, ClipId{}, 0}, {.endTick = 480}}});
    CHECK(bothWithin({{{0, ClipId{}, 0}, {60, 100, 0, 60}},
                      {{0, ClipId{}, 1}, {64, 100, 120, 60}},
                      {{0, ClipId{}, 2}, {60, 100, 240, 60}}},
                     240) == Edits{{{0, ClipId{}, 0}, {.endTick = 240}}, {{0, ClipId{}, 1}, {.endTick = 480}}});
}

TEST_CASE("notes already reaching the next note get no edit", "[note][legato]")
{
    CHECK(bothWithin({{{0, ClipId{}, 0}, {60, 100, 0, 480}}, {{0, ClipId{}, 1}, {62, 100, 480, 120}}}, 0).empty());
    CHECK(bothWithin({{{0, ClipId{}, 0}, {60, 100, 0, 120}}}, 0).empty());
}

TEST_CASE("legato ends are capped at the maximum int", "[note][legato]")
{
    const int intMax = std::numeric_limits<int>::max();
    const Notes notes{{{0, ClipId{}, 0}, {60, 100, intMax - 10, 1}}, {{0, ClipId{}, 1}, {62, 100, intMax - 5, 1}}};
    CHECK(bothWithin(notes, 480) == Edits{{{0, ClipId{}, 0}, {.endTick = intMax}}});
}

TEST_CASE("an unselected note is the next note", "[note][legato]")
{
    const Notes track{{{0, ClipId{}, 0}, {60, 100, 0, 120}}, {{0, ClipId{}, 1}, {62, 100, 480, 120}}};
    CHECK(NoteLegato::edits({track[0]}, track, LegatoMode::Both, 0) == Edits{{{0, ClipId{}, 0}, {.endTick = 480}}});
}

TEST_CASE("unselected notes of the same pitch stop a positive overlap", "[note][legato]")
{
    const Notes track{{{0, ClipId{}, 0}, {60, 100, 0, 120}},
                      {{0, ClipId{}, 1}, {64, 100, 480, 120}},
                      {{0, ClipId{}, 2}, {60, 100, 540, 120}}};
    CHECK(NoteLegato::edits({track[0]}, track, LegatoMode::Both, 120) == Edits{{{0, ClipId{}, 0}, {.endTick = 540}}});
}

TEST_CASE("legato mode only extends notes", "[note][legato]")
{
    const Notes notes{{{0, ClipId{}, 0}, {60, 100, 0, 120}},
                      {{0, ClipId{}, 1}, {62, 100, 480, 960}},
                      {{0, ClipId{}, 2}, {64, 100, 960, 120}}};
    CHECK(NoteLegato::edits(notes, notes, LegatoMode::Legato, 0) == Edits{{{0, ClipId{}, 0}, {.endTick = 480}}});
}

TEST_CASE("fix overlaps mode only shortens notes", "[note][legato]")
{
    const Notes notes{{{0, ClipId{}, 0}, {60, 100, 0, 120}},
                      {{0, ClipId{}, 1}, {62, 100, 480, 960}},
                      {{0, ClipId{}, 2}, {64, 100, 960, 120}}};
    CHECK(NoteLegato::edits(notes, notes, LegatoMode::FixOverlaps, 0) == Edits{{{0, ClipId{}, 1}, {.endTick = 960}}});
}

TEST_CASE("fix overlaps mode keeps overlaps up to the overlap value", "[note][legato]")
{
    const Notes notes{{{0, ClipId{}, 0}, {60, 100, 0, 500}},
                      {{0, ClipId{}, 1}, {62, 100, 480, 1000}},
                      {{0, ClipId{}, 2}, {64, 100, 960, 120}}};
    CHECK(NoteLegato::edits(notes, notes, LegatoMode::FixOverlaps, 30) == Edits{{{0, ClipId{}, 1}, {.endTick = 990}}});
}
