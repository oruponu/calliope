#pragma once

#include <limits>

// How far a clip may grow on each side.
struct ClipLimits
{
    int earliestStart = 0;
    int latestEnd = std::numeric_limits<int>::max();
};
