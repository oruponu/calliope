#pragma once

#include "model/clip/ClipId.h"
#include "model/track/MidiTrack.h"
#include <optional>

// The clip drawn on top at the tick: the last in clip order whose range holds it.
std::optional<ClipId> clipAt(const MidiTrack& track, int tick);
