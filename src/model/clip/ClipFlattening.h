#pragma once

#include "model/clip/MidiClip.h"
#include "model/event/MidiEvent.h"
#include "model/event/MidiNote.h"
#include <vector>

namespace ClipFlattening
{
// Song-tick notes that play: start inside the clip's window, end cut at the window's end. Sorted by start tick, ties
// in clip order.
std::vector<MidiNote> playedNotes(const std::vector<MidiClip>& clips);
// Song-tick channel events that play, with every ramp already turned into steps inside its own clip, so no result
// event ramps and none ramps from another clip's point. Sorted by tick, ties in clip order.
std::vector<MidiEvent> playedEvents(const std::vector<MidiClip>& clips);
} // namespace ClipFlattening
