#pragma once

#include "model/clip/ClipId.h"
#include <juce_graphics/juce_graphics.h>
#include <set>

// A rubber band in the lanes. The selection is the clips it meets added to base.
struct ClipBand
{
    juce::Point<int> start;
    juce::Rectangle<int> rect;
    std::set<ClipId> base;
};
