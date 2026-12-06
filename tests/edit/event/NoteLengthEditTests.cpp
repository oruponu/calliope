#include "edit/event/NoteLengthEdit.h"
#include "support/MidiNoteTestHelpers.h"
#include "support/NoteEditStringMaker.h"
#include <catch2/catch_test_macros.hpp>
#include <limits>
#include <utility>
#include <vector>

TEST_CASE("note lengths are set to one value", "[note][length]")
{
    const std::vector<std::pair<NoteRef, MidiNote>> notes{{{0, ClipId{}, 0}, {60, 100, 480, 480}},
                                                          {{0, ClipId{}, 1}, {62, 100, 960, 240}}};

    const auto edits = NoteLengthEdit::edits(notes, LengthEditMode::SetTo, 240);

    CHECK(edits == std::vector<NoteEdit>{{{0, ClipId{}, 0}, {.endTick = 720}}});
}

TEST_CASE("values are added to and subtracted from note lengths", "[note][length]")
{
    const std::vector<std::pair<NoteRef, MidiNote>> notes{{{0, ClipId{}, 0}, {60, 100, 480, 480}}};

    CHECK(NoteLengthEdit::edits(notes, LengthEditMode::Add, 120) ==
          std::vector<NoteEdit>{{{0, ClipId{}, 0}, {.endTick = 1080}}});
    CHECK(NoteLengthEdit::edits(notes, LengthEditMode::Subtract, 120) ==
          std::vector<NoteEdit>{{{0, ClipId{}, 0}, {.endTick = 840}}});
    CHECK(NoteLengthEdit::edits(notes, LengthEditMode::Subtract, 1000) ==
          std::vector<NoteEdit>{{{0, ClipId{}, 0}, {.endTick = 481}}});
}

TEST_CASE("note lengths are scaled with half values rounded up", "[note][length]")
{
    CHECK(NoteLengthEdit::edits({{{0, ClipId{}, 0}, {60, 100, 480, 101}}}, LengthEditMode::Scale, 50) ==
          std::vector<NoteEdit>{{{0, ClipId{}, 0}, {.endTick = 531}}});
    CHECK(NoteLengthEdit::edits({{{0, ClipId{}, 0}, {60, 100, 480, 10}}}, LengthEditMode::Scale, 1) ==
          std::vector<NoteEdit>{{{0, ClipId{}, 0}, {.endTick = 481}}});
    CHECK(NoteLengthEdit::edits({{{0, ClipId{}, 0}, {60, 100, 480, 480}}}, LengthEditMode::Scale, 100).empty());
}

TEST_CASE("note ends are capped at the maximum int", "[note][length]")
{
    const int intMax = std::numeric_limits<int>::max();
    const std::vector<std::pair<NoteRef, MidiNote>> notes{{{0, ClipId{}, 0}, {60, 100, intMax - 10, 5}}};

    const auto edits = NoteLengthEdit::edits(notes, LengthEditMode::Add, 100);

    CHECK(edits == std::vector<NoteEdit>{{{0, ClipId{}, 0}, {.endTick = intMax}}});
}

TEST_CASE("length edits keep recorded note references", "[note][length]")
{
    const NoteRef recorded{0, ClipId{}, 5, NoteLayer::Recording};

    const auto edits = NoteLengthEdit::edits({{recorded, {60, 100, 480, 480}}}, LengthEditMode::Add, 120);

    CHECK(edits == std::vector<NoteEdit>{{recorded, {.endTick = 1080}}});
}
