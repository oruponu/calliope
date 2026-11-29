#include "engine/render/TailTracker.h"

TailTracker::TailTracker(double sampleRate) : sampleRate(sampleRate) {}

bool TailTracker::feed(float peak, int numSamples)
{
    totalSamples += numSamples;
    if (peak < silenceThreshold)
        silentSamples += numSamples;
    else
        silentSamples = 0;

    return static_cast<double>(silentSamples) >= sampleRate * silentSeconds ||
           static_cast<double>(totalSamples) >= sampleRate * maxSeconds;
}
