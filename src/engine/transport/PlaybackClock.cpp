#include "engine/transport/PlaybackClock.h"
#include <algorithm>
#include <cmath>

namespace
{
struct Located
{
    int pass;
    double tick;
};

Located locateExact(const PlaybackClock& clock, double timeMs)
{
    double tick = clock.tick + (timeMs - clock.timeMs) * clock.ticksPerMs;
    int pass = clock.pass;
    const int loopLength = clock.loop.end - clock.loop.start;

    if (clock.loop.enabled && loopLength > 0 && clock.tick < clock.loop.end && tick >= clock.loop.end)
    {
        tick -= loopLength;
        if (tick >= clock.loop.end)
            tick = clock.loop.start;
        ++pass;
    }
    else if (tick < clock.passStartTick)
    {
        if (clock.passStartedByLoop && loopLength > 0)
        {
            tick += loopLength;
            --pass;
        }
        else
        {
            tick = clock.passStartTick;
        }
    }
    return {pass, std::max(0.0, tick)};
}
} // namespace

ClockPosition locate(const PlaybackClock& clock, double timeMs)
{
    const auto [pass, tick] = locateExact(clock, timeMs);
    return {pass, static_cast<int>(std::floor(tick))};
}

double locateTick(const PlaybackClock& clock, double timeMs)
{
    return locateExact(clock, timeMs).tick;
}
