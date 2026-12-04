#include "ui/noteedit/NoteEditValueText.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("note edit values are kept inside their mode range", "[noteedit][value]")
{
    CHECK(NoteEditValueText::keptInside(70, -64, 64) == 64);
    CHECK(NoteEditValueText::keptInside(-70, -64, 64) == -64);
    CHECK(NoteEditValueText::keptInside(3, 1, 127) == 3);
}

TEST_CASE("note edit value text parses signed integers", "[noteedit][value]")
{
    CHECK(NoteEditValueText::parse(" 12 ") == 12);
    CHECK(NoteEditValueText::parse("+7") == 7);
    CHECK(NoteEditValueText::parse("-64") == -64);
}

TEST_CASE("note edit value text rejects anything but an int", "[noteedit][value]")
{
    CHECK_FALSE(NoteEditValueText::parse("abc"));
    CHECK_FALSE(NoteEditValueText::parse(""));
    CHECK_FALSE(NoteEditValueText::parse("1.5"));
    CHECK_FALSE(NoteEditValueText::parse("99999999999"));
}

TEST_CASE("note edit values show an optional positive sign", "[noteedit][value]")
{
    CHECK(NoteEditValueText::format(12, true) == "+12");
    CHECK(NoteEditValueText::format(-3, true) == "-3");
    CHECK(NoteEditValueText::format(0, true) == "0");
    CHECK(NoteEditValueText::format(12, false) == "12");
}
