#pragma once

#include "model/clip/ClipLimits.h"
#include "model/clip/ClipRange.h"
#include "model/clip/MidiClip.h"
#include "model/timeline/TimelineMap.h"
#include <vector>

namespace ClipCoverage
{
// The clip's range grown on a side only where its content (a note's last sounding tick, an event's tick) lies outside
// it, to the bar boundary around that content. An empty clip of no length grows to the end of the bar holding its
// start. Growing stops at the limits, which may leave content outside. Never smaller than now.
ClipRange covering(const MidiClip& clip, const TimelineMap& timeline, const ClipLimits& limits = {});
// Up to the clips of the track that come after the clip's end and before its start; those overlapping it don't count.
ClipLimits limitsFor(const MidiClip& clip, const std::vector<MidiClip>& trackClips);
} // namespace ClipCoverage
