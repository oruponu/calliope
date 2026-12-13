#pragma once

#include "model/clip/MidiClip.h"

// Cutting a clip at a song tick inside its window for the time edits. The content on the cut side is dropped; the
// content beyond the far end of the window stays.
namespace ClipCuts
{
// The part before cut, with the clip's id. A note across cut ends there. A line across cut ends in a point on the
// last tick before cut with the line's value at cut, so that the line keeps its shape up to the window's end.
MidiClip before(const MidiClip& clip, int cut);
// The part from cut on, with the clip's id. A line across cut restarts at the part's start with its value there.
MidiClip from(const MidiClip& clip, int cut);
// The same clip without an id, to be added as a new one.
MidiClip asNew(const MidiClip& clip);
} // namespace ClipCuts
