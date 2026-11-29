#pragma once

#include "engine/transport/PlaybackClock.h"
#include <type_traits>

struct TransportState
{
    enum class Mode
    {
        Stopped,
        CountingIn,
        Playing
    };

    Mode mode = Mode::Stopped;
    bool recording = false;
    // Playing: the anchor that locateTick extrapolates from. Stopped: clock.tick is the cursor. CountingIn: clock.tick
    // is where playback will start. clock.loop is the loop range in every mode.
    PlaybackClock clock;
};

static_assert(std::is_trivially_copyable_v<TransportState>);
