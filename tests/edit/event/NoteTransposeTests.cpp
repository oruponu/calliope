#include "edit/event/NoteTranspose.h"
#include "support/MidiNoteTestHelpers.h"
#include "support/NoteEditStringMaker.h"
#include <catch2/catch_test_macros.hpp>
#include <utility>
#include <vector>

TEST_CASE("notes transpose by a number of semitones", "[note][transpose]")
{
    const std::vector<std::pair<NoteRef, MidiNote>> notes{{{0, ClipId{}, 0}, {60, 100, 0, 240}}};

    const auto up = NoteTranspose::bySemitones(notes, 12);
    REQUIRE(up);
    CHECK(*up == std::vector<NoteEdit>{{{0, ClipId{}, 0}, {.noteNumber = 72}}});

    const auto down = NoteTranspose::bySemitones(notes, -5);
    REQUIRE(down);
    CHECK(*down == std::vector<NoteEdit>{{{0, ClipId{}, 0}, {.noteNumber = 55}}});
}

TEST_CASE("notes may transpose exactly to the MIDI range boundaries", "[note][transpose]")
{
    const auto highest = NoteTranspose::bySemitones({{{0, ClipId{}, 0}, {115, 100, 0, 240}}}, 12);
    REQUIRE(highest);
    CHECK(*highest == std::vector<NoteEdit>{{{0, ClipId{}, 0}, {.noteNumber = 127}}});

    const auto lowest = NoteTranspose::bySemitones({{{0, ClipId{}, 1}, {12, 100, 0, 240}}}, -12);
    REQUIRE(lowest);
    CHECK(*lowest == std::vector<NoteEdit>{{{0, ClipId{}, 1}, {.noteNumber = 0}}});
}

TEST_CASE("one note outside the MIDI range prevents every transpose edit", "[note][transpose]")
{
    const std::vector<std::pair<NoteRef, MidiNote>> up{{{0, ClipId{}, 0}, {60, 100, 0, 240}},
                                                       {{0, ClipId{}, 1}, {116, 100, 240, 240}}};
    CHECK_FALSE(NoteTranspose::bySemitones(up, 12));

    const std::vector<std::pair<NoteRef, MidiNote>> down{{{0, ClipId{}, 0}, {60, 100, 0, 240}},
                                                         {{0, ClipId{}, 1}, {11, 100, 240, 240}}};
    CHECK_FALSE(NoteTranspose::bySemitones(down, -12));
}

TEST_CASE("zero semitones give an empty edit list", "[note][transpose]")
{
    const auto edits = NoteTranspose::bySemitones({{{0, ClipId{}, 0}, {60, 100, 0, 240}}}, 0);
    REQUIRE(edits);
    CHECK(edits->empty());
}

TEST_CASE("transpose edits keep recorded note references", "[note][transpose]")
{
    const NoteRef recorded{0, ClipId{}, 5, NoteLayer::Recording};
    const auto edits = NoteTranspose::bySemitones({{recorded, {60, 100, 0, 240}}}, 12);
    REQUIRE(edits);
    CHECK(*edits == std::vector<NoteEdit>{{recorded, {.noteNumber = 72}}});
}
