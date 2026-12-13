#pragma once

#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include "model/track/TrackId.h"
#include <map>

class ActiveClips
{
public:
    // Remembers the clip for the track holding it; a clip the sequence no longer has is ignored.
    void remember(const MidiSequence& sequence, ClipId clip);
    // The remembered clip while the track still has it; otherwise the clip holding the playhead, else the one nearest
    // to it (the earlier on a tie), which is then remembered. Empty when the track has no clip.
    ClipId resolve(const MidiSequence& sequence, int trackIndex, int playheadTick);

private:
    std::map<TrackId, ClipId> remembered;
};
