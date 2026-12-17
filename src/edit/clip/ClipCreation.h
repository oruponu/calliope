#pragma once

#include "edit/clip/ClipPlacement.h"
#include "model/clip/MidiClip.h"
#include "model/grid/TimelineGrid.h"
#include "model/timeline/TimelineMap.h"
#include <vector>

namespace ClipCreation
{
// The part of the bar holding tick that no clip covers around it: from the latest clip end at or before tick to the
// earliest clip start after it, kept inside the bar. tick is at least 0 and no clip's range holds it.
ClipPlacement::NewClip freeBarPart(const std::vector<MidiClip>& clips, int tick, const TimelineMap& timeline);
// Every grid cell a drag from pressTick to currentTick touches, from tick 0 on. A tick on a line touches the cell after
// it.
ClipPlacement::NewClip draggedRange(int pressTick, int currentTick, const TimelineGrid& grid);
} // namespace ClipCreation
