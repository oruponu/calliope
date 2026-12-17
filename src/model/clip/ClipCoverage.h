#pragma once

#include "model/clip/ClipRange.h"
#include "model/clip/MidiClip.h"
#include "model/timeline/TimelineMap.h"

namespace ClipCoverage
{
// The clip's range grown on a side only where its content (a note's last sounding tick, an event's tick) lies outside
// it, to the bar boundary around that content. An empty clip of no length grows to the end of the bar holding its
// start. Never smaller than now.
ClipRange covering(const MidiClip& clip, const TimelineMap& timeline);
} // namespace ClipCoverage
