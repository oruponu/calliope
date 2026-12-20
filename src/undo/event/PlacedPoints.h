#pragma once

#include "model/clip/ClipId.h"
#include <map>
#include <set>
#include <vector>

struct PlacedPoints
{
    // The clip each tick with points went in, in time order.
    std::vector<ClipId> landed;
    // The placed points' indices in each clip's events.
    std::map<ClipId, std::set<int>> selected;
};
