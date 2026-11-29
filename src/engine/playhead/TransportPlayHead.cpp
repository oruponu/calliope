#include "engine/playhead/TransportPlayHead.h"
#include "engine/playhead/ToPositionInfo.h"

TransportPlayHead::TransportPlayHead(PlayheadFeed& feedRef) : feed(feedRef) {}

void TransportPlayHead::beginBlock(double callbackTimeMs, double sampleRate)
{
    // MidiMessageCollector spreads what arrived since the previous callback over this block, so the block's first
    // sample carries what playback sent at the previous callback's time.
    const double timeMs = hasPreviousCallback ? previousCallbackTimeMs : callbackTimeMs;
    previousCallbackTimeMs = callbackTimeMs;
    hasPreviousCallback = true;

    if (const auto state = feed.readState())
        lastState = *state;

    const auto* snapshot = feed.acquireSnapshot();
    if (snapshot == nullptr)
    {
        position = {};
        return;
    }

    const auto& clock = lastState.clock;
    const bool playing = lastState.mode == TransportState::Mode::Playing;
    const double tick = playing ? locateTick(clock, timeMs) : clock.tick;
    const TransportFlags flags{playing, playing && lastState.recording,
                               playing && clock.loop.enabled && clock.loop.end > clock.loop.start};
    position = toPositionInfo(playheadPositionAt(*snapshot, tick, sampleRate, flags, clock.loop));
}

void TransportPlayHead::reset()
{
    hasPreviousCallback = false;
}

juce::Optional<juce::AudioPlayHead::PositionInfo> TransportPlayHead::getPosition() const
{
    return position;
}
