#pragma once

#include "model/clip/MidiClip.h"
#include "model/track/MidiTrack.h"
#include <cassert>

inline const MidiClip& onlyClip(const MidiTrack& track)
{
    assert(track.getClips().size() == 1);
    return track.getClips().front();
}
