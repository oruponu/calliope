#include "model/event/MidiNote.h"
#include "ui/arrangement/LaneOverview.h"
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <vector>

TEST_CASE("no notes give no pitch range or span", "[ui][arrangement]")
{
    CHECK_FALSE(pitchRange({}).has_value());
    CHECK_FALSE(noteSpan({}).has_value());
}

TEST_CASE("the pitch range spans the lowest and highest notes", "[ui][arrangement]")
{
    const std::vector<MidiNote> notes{{64, 100, 0, 120}, {48, 100, 240, 120}, {72, 100, 480, 120}};
    CHECK(pitchRange(notes) == PitchRange{48, 72});
}

TEST_CASE("the span ends at the latest note end, not the last note's", "[ui][arrangement]")
{
    const std::vector<MidiNote> notes{{60, 100, 0, 1920}, {62, 100, 480, 120}};
    CHECK(noteSpan(notes) == TickSpan{0, 1920});
}

TEST_CASE("the highest note sits at the top padding and the lowest at the bottom", "[ui][arrangement]")
{
    const PitchRange range{48, 72};
    CHECK(laneNoteCentreY(72, range, 48.0f, 6.0f) == Catch::Approx(6.0f));
    CHECK(laneNoteCentreY(48, range, 48.0f, 6.0f) == Catch::Approx(42.0f));
    CHECK(laneNoteCentreY(60, range, 48.0f, 6.0f) == Catch::Approx(24.0f));
}

TEST_CASE("a single pitch sits in the middle of the row", "[ui][arrangement]")
{
    CHECK(laneNoteCentreY(60, {60, 60}, 48.0f, 6.0f) == Catch::Approx(24.0f));
}

TEST_CASE("note thickness stays between 1.5 and 4 pixels", "[ui][arrangement]")
{
    CHECK(laneNoteThickness({60, 60}, 48.0f, 6.0f) == Catch::Approx(4.0f));
    CHECK(laneNoteThickness({0, 127}, 48.0f, 6.0f) == Catch::Approx(1.5f));
    CHECK(laneNoteThickness({60, 71}, 48.0f, 6.0f) == Catch::Approx(3.0f));
}
