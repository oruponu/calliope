#include "ui/noteedit/NoteLengthPresets.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("note length presets are rounded to the nearest tick", "[noteedit][length]")
{
    CHECK(NoteLengthPresets::ticks(480, 32) == 60);
    CHECK(NoteLengthPresets::ticks(480, 8) == 240);
    CHECK(NoteLengthPresets::ticks(480, 2) == 960);
    CHECK(NoteLengthPresets::ticks(96, 32) == 12);
    CHECK(NoteLengthPresets::ticks(30, 32) == 4);
    CHECK(NoteLengthPresets::ticks(100, 32) == 13);
    CHECK(NoteLengthPresets::ticks(1, 32) == 1);
}
