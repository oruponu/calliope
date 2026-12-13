#pragma once

#include "model/clip/ClipRange.h"
#include "model/clip/MidiClip.h"
#include "model/timeline/TimelineMap.h"

namespace ClipCoverage
{
// The clip's range grown on either side to the bar boundaries around its content (a note's last sounding tick, an
// event's tick), or to the end of the bar holding its start when empty. Never smaller than now.
ClipRange covering(const MidiClip& clip, const TimelineMap& timeline);
} // namespace ClipCoverage
