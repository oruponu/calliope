#include "edit/event/NoteVelocityEdit.h"
#include "support/MidiNoteTestHelpers.h"
#include "support/NoteEditStringMaker.h"
#include <catch2/catch_test_macros.hpp>
#include <utility>
#include <vector>

TEST_CASE("note velocities are set to one value", "[note][velocity]")
{
    const std::vector<std::pair<NoteRef, MidiNote>> notes{{{0, ClipId{}, 0}, {60, 64, 0, 240}},
                                                          {{0, ClipId{}, 1}, {62, 100, 240, 240}}};

    const auto edits = NoteVelocityEdit::edits(notes, VelocityEditMode::SetTo, 100);

    CHECK(edits == std::vector<NoteEdit>{{{0, ClipId{}, 0}, {.velocity = 100}}});
}

TEST_CASE("values are added to note velocities and clamped", "[note][velocity]")
{
    const std::vector<std::pair<NoteRef, MidiNote>> notes{{{0, ClipId{}, 0}, {60, 64, 0, 240}}};

    CHECK(NoteVelocityEdit::edits(notes, VelocityEditMode::Add, 10) ==
          std::vector<NoteEdit>{{{0, ClipId{}, 0}, {.velocity = 74}}});
    CHECK(NoteVelocityEdit::edits(notes, VelocityEditMode::Add, 100) ==
          std::vector<NoteEdit>{{{0, ClipId{}, 0}, {.velocity = 127}}});
    CHECK(NoteVelocityEdit::edits(notes, VelocityEditMode::Add, -127) ==
          std::vector<NoteEdit>{{{0, ClipId{}, 0}, {.velocity = 1}}});
}

TEST_CASE("note velocities are scaled with half values rounded up", "[note][velocity]")
{
    const std::vector<std::pair<NoteRef, MidiNote>> notes{{{0, ClipId{}, 0}, {60, 64, 0, 240}},
                                                          {{0, ClipId{}, 1}, {62, 100, 240, 240}}};

    CHECK(NoteVelocityEdit::edits(notes, VelocityEditMode::Scale, 150) ==
          std::vector<NoteEdit>{{{0, ClipId{}, 0}, {.velocity = 96}}, {{0, ClipId{}, 1}, {.velocity = 127}}});
    CHECK(NoteVelocityEdit::edits({{{0, ClipId{}, 0}, {60, 85, 0, 240}}}, VelocityEditMode::Scale, 50) ==
          std::vector<NoteEdit>{{{0, ClipId{}, 0}, {.velocity = 43}}});
    CHECK(NoteVelocityEdit::edits({{{0, ClipId{}, 0}, {60, 3, 0, 240}}}, VelocityEditMode::Scale, 10) ==
          std::vector<NoteEdit>{{{0, ClipId{}, 0}, {.velocity = 1}}});
    CHECK(NoteVelocityEdit::edits(notes, VelocityEditMode::Scale, 100).empty());
}

TEST_CASE("velocity edits keep recorded note references", "[note][velocity]")
{
    const NoteRef recorded{0, ClipId{}, 5, NoteLayer::Recording};

    const auto edits = NoteVelocityEdit::edits({{recorded, {60, 64, 0, 240}}}, VelocityEditMode::Add, 10);

    CHECK(edits == std::vector<NoteEdit>{{recorded, {.velocity = 74}}});
}
