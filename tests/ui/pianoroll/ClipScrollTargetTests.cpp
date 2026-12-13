#include "ui/pianoroll/ClipScrollTarget.h"
#include <catch2/catch_test_macros.hpp>
#include <vector>

TEST_CASE("A clip wholly in view leaves the view where it is", "[ui][pianoroll]")
{
    CHECK(clipViewX(300, 500, 0, 800, 72) == 0);
}

TEST_CASE("A clip cut off on the left brings its start to the notes' left edge", "[ui][pianoroll]")
{
    CHECK(clipViewX(1000, 1400, 1100, 800, 72) == 928);
}

TEST_CASE("A clip running past the right edge brings its start to the notes' left edge", "[ui][pianoroll]")
{
    CHECK(clipViewX(600, 1200, 0, 800, 72) == 528);
}

TEST_CASE("Showing a clip never scrolls left of the song start", "[ui][pianoroll]")
{
    CHECK(clipViewX(50, 300, 400, 800, 72) == 0);
}

TEST_CASE("Notes with one in view leave the view where it is", "[ui][pianoroll]")
{
    CHECK(notesViewY({100, 900}, 10, 0, 300, 20) == 0);
}

TEST_CASE("Notes all out of view come to the middle of the view", "[ui][pianoroll]")
{
    CHECK(notesViewY({1000, 1100}, 10, 0, 300, 20) == 895);
}

TEST_CASE("Notes spanning more than the view bring the note nearest their middle to the middle", "[ui][pianoroll]")
{
    CHECK(notesViewY({100, 300, 900}, 10, 400, 300, 20) == 145);
}

TEST_CASE("A note under the ruler does not count as in view", "[ui][pianoroll]")
{
    CHECK(notesViewY({500}, 10, 490, 300, 20) == 345);
}

TEST_CASE("Without notes the view stays where it is", "[ui][pianoroll]")
{
    CHECK(notesViewY({}, 10, 400, 300, 20) == 400);
}
