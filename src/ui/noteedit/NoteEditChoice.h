#pragma once

#include <vector>

struct NoteEditChoice
{
    int mode = 0;
    std::vector<int> values;

    bool operator==(const NoteEditChoice&) const = default;
};
