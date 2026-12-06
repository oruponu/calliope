#include "support/NoteRefStringMaker.h"
#include "ui/pianoroll/NoteMenuSelection.h"
#include <catch2/catch_test_macros.hpp>
#include <set>

TEST_CASE("right-clicking an unselected note selects only that note", "[ui][pianoroll]")
{
    const std::set<NoteRef> selected{{0, ClipId{}, 1}, {0, ClipId{}, 2}};
    CHECK(NoteMenuSelection::afterRightClick(selected, {0, ClipId{}, 3}) == std::set<NoteRef>{{0, ClipId{}, 3}});
}

TEST_CASE("right-clicking a selected note keeps the selection", "[ui][pianoroll]")
{
    const std::set<NoteRef> selected{{0, ClipId{}, 1}, {0, ClipId{}, 2}};
    CHECK(NoteMenuSelection::afterRightClick(selected, {0, ClipId{}, 2}) == selected);
}

TEST_CASE("right-clicking a note with nothing selected selects it", "[ui][pianoroll]")
{
    CHECK(NoteMenuSelection::afterRightClick({}, {1, ClipId{}, 0}) == std::set<NoteRef>{{1, ClipId{}, 0}});
}

TEST_CASE("a recorded note is told apart from a sequence note with the same index", "[ui][pianoroll]")
{
    const std::set<NoteRef> selected{{0, ClipId{}, 4}};
    const NoteRef recorded{0, ClipId{}, 4, NoteLayer::Recording};
    CHECK(NoteMenuSelection::afterRightClick(selected, recorded) == std::set<NoteRef>{recorded});
}
