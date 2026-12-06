#pragma once

#include "model/clip/MidiClip.h"
#include "model/track/MidiTrack.h"
#include <cassert>

// Every track in a sequence holds exactly one clip for now; callers move to the active clip once tracks hold several.
inline const MidiClip& onlyClip(const MidiTrack& track)
{
    assert(track.getClips().size() == 1);
    return track.getClips().front();
}
