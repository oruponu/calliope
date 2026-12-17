#pragma once

#include "edit/clip/ClipPlacement.h"
#include "model/clip/MidiClip.h"
#include "model/timeline/TimelineMap.h"
#include <vector>

namespace ClipCreation
{
// The part of the bar holding tick that no clip covers around it: from the latest clip end at or before tick to the
// earliest clip start after it, kept inside the bar. tick is at least 0 and no clip's range holds it.
ClipPlacement::NewClip freeBarPart(const std::vector<MidiClip>& clips, int tick, const TimelineMap& timeline);
} // namespace ClipCreation
