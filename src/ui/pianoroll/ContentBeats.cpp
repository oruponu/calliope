#include "ui/pianoroll/ContentBeats.h"
#include <algorithm>

int initialContentBeats(const MidiSequence* sequence)
{
    constexpr int minimumBeats = 16;
    if (sequence == nullptr || sequence->getNumTracks() == 0)
        return minimumBeats;

    int lastTick = 0;
    for (int t = 0; t < sequence->getNumTracks(); ++t)
    {
        const auto& track = sequence->getTrack(t);
        for (int i = 0; i < track.getNumNotes(); ++i)
            lastTick = std::max(lastTick, track.getNote(i).endTick());
    }
    return std::max(minimumBeats, lastTick / sequence->getTimeline().getTicksPerQuarterNote() + 4);
}
