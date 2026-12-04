#include "ui/noteedit/NoteEditDialogSetup.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("default choice selects the first mode with each mode's default value", "[noteedit]")
{
    const NoteEditDialogSetup setup{"Velocity",
                                    {{"Set to", "Value", 1, 127, 100, ""},
                                     {"Add", "Value", -127, 127, 0, "", true},
                                     {"Scale", "Value", 1, 200, 100, "%"}},
                                    {}};
    CHECK(setup.defaultChoice() == NoteEditChoice{0, {100, 0, 100}});
}
