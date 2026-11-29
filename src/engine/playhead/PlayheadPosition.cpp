#include "engine/playhead/PlayheadPosition.h"
#include "engine/metronome/CountIn.h"
#include <algorithm>
#include <cmath>

PlayheadPosition playheadPositionAt(const PlaybackSnapshot& snapshot, double tick, double sampleRate,
                                    TransportFlags flags, LoopRange loop)
{
    const double ticksPerQuarterNote = snapshot.ticksPerQuarterNote;
    const int wholeTick = static_cast<int>(std::floor(tick));
    const auto signature = timeSignatureAt(snapshot.timeSignatureChanges, wholeTick);

    PlayheadPosition position;
    position.ppq = tick / ticksPerQuarterNote;
    position.barStartPpq = barStartAtOrBefore(snapshot.timeSignatureChanges, snapshot.ticksPerQuarterNote, wholeTick) /
                           ticksPerQuarterNote;
    position.bpm = snapshot.getTempoAt(std::max(0, wholeTick));
    position.numerator = signature.numerator;
    position.denominator = signature.denominator;
    position.seconds = tick >= 0.0 ? snapshot.msBetween(0.0, tick) / 1000.0
                                   : tick / (snapshot.getTempoAt(0) * ticksPerQuarterNote / 60.0);
    position.timeInSamples = std::llround(position.seconds * sampleRate);
    position.playing = flags.playing;
    position.recording = flags.recording;
    position.looping = flags.looping;
    if (loop.end > loop.start)
        position.loopPoints = PlayheadLoopPoints{loop.start / ticksPerQuarterNote, loop.end / ticksPerQuarterNote};
    return position;
}
