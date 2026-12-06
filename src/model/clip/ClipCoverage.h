#pragma once

#include "model/clip/MidiClip.h"
#include "model/timeline/TimelineMap.h"

namespace ClipCoverage
{
// The clip's length grown to reach the end of the bar holding its last content (a note's last sounding tick, an
// event's tick), or the end of the bar holding its start when empty. Never shorter than the current length.
int coveringLength(const MidiClip& clip, const TimelineMap& timeline);
} // namespace ClipCoverage
