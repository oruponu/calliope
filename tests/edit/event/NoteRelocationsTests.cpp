#include "edit/event/NoteRelocations.h"
#include "support/NoteRefStringMaker.h"
#include <catch2/catch_test_macros.hpp>

namespace
{
constexpr ClipId a{1};
constexpr ClipId b{2};
} // namespace

TEST_CASE("Notes left behind close up over the ones that went", "[edit][note-relocations]")
{
    NoteRelocations relocations;
    relocations.add(a, 1, b, 0);
    CHECK(relocations.after({0, a, 0}) == NoteRef{0, a, 0});
    CHECK(relocations.after({0, a, 1}) == NoteRef{0, b, 0});
    CHECK(relocations.after({0, a, 2}) == NoteRef{0, a, 1});
}

TEST_CASE("A note landing in a clip that loses notes counts them", "[edit][note-relocations]")
{
    NoteRelocations relocations;
    relocations.add(a, 0, b, 3);
    relocations.add(b, 1, a, 2);
    CHECK(relocations.after({0, a, 0}) == NoteRef{0, b, 2});
    CHECK(relocations.after({0, b, 1}) == NoteRef{0, a, 1});
}

TEST_CASE("A recorded note keeps its reference", "[edit][note-relocations]")
{
    NoteRelocations relocations;
    relocations.add(ClipId{}, 0, b, 0);
    const NoteRef recorded{0, ClipId{}, 2, NoteLayer::Recording};
    CHECK(relocations.after(recorded) == recorded);
}
