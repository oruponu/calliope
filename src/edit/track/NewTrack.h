#pragma once

#include "model/clip/MidiClip.h"
#include "model/track/MidiTrack.h"
#include <string>

namespace NewTrack
{
// Named after the row it is added at, so the name stays with the track when the tracks are reordered.
inline MidiTrack make(int index)
{
    MidiTrack track;
    track.setName("Track " + std::to_string(index + 1));
    track.addClip(MidiClip{0, 0, 0, {}});
    return track;
}
} // namespace NewTrack
