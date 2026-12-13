#pragma once

#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include "model/track/MidiTrack.h"
#include <optional>
#include <set>

// The clip drawn on top at the tick: the last in clip order whose range holds it.
std::optional<ClipId> clipAt(const MidiTrack& track, int tick);
// The clips on rows firstRow to lastRow whose range meets [startTick, endTick]. Both ends count, so that a band of
// no width still picks the clip under it. Rows past the last track are ignored.
std::set<ClipId> clipsInArea(const MidiSequence& sequence, int firstRow, int lastRow, int startTick, int endTick);
