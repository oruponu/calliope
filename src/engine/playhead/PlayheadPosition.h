#pragma once

#include "engine/playback/PlaybackSnapshot.h"
#include "engine/transport/LoopRange.h"
#include <cstdint>
#include <optional>

struct PlayheadLoopPoints
{
    double startPpq = 0.0;
    double endPpq = 0.0;
    bool operator==(const PlayheadLoopPoints&) const = default;
};

struct TransportFlags
{
    bool playing = false;
    bool recording = false;
    bool looping = false;
};

struct PlayheadPosition
{
    double ppq = 0.0;
    double barStartPpq = 0.0;
    double bpm = 120.0;
    int numerator = 4;
    int denominator = 4;
    double seconds = 0.0;
    std::int64_t timeInSamples = 0;
    bool playing = false;
    bool recording = false;
    bool looping = false;
    std::optional<PlayheadLoopPoints> loopPoints;
};

// tick may be fractional or negative. Before tick 0 the tempo and time signature of tick 0 run backwards, so seconds
// and timeInSamples are negative and bars count back from 0.
PlayheadPosition playheadPositionAt(const PlaybackSnapshot& snapshot, double tick, double sampleRate,
                                    TransportFlags flags, LoopRange loop);
