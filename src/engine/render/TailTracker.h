#pragma once

#include <cstdint>

class TailTracker
{
public:
    static constexpr float silenceThreshold = 3.1622777e-5f; // -90 dBFS
    static constexpr double silentSeconds = 0.5;
    static constexpr double maxSeconds = 10.0;

    explicit TailTracker(double sampleRate);
    // Feeds the peak of the next numSamples samples after the end of the range. Returns whether the tail is over.
    bool feed(float peak, int numSamples);

private:
    double sampleRate;
    std::int64_t silentSamples = 0;
    std::int64_t totalSamples = 0;
};
