#include "ui/pianoroll/ContentBeats.h"
#include "model/clip/ClipFlattening.h"
#include <algorithm>

int initialContentBeats(const MidiSequence* sequence)
{
    constexpr int minimumBeats = 16;
    if (sequence == nullptr || sequence->getNumTracks() == 0)
        return minimumBeats;

    int lastTick = 0;
    for (int t = 0; t < sequence->getNumTracks(); ++t)
        for (const auto& note : ClipFlattening::playedNotes(sequence->getTrack(t).getClips()))
            lastTick = std::max(lastTick, note.endTick());
    return std::max(minimumBeats, lastTick / sequence->getTimeline().getTicksPerQuarterNote() + 4);
}
