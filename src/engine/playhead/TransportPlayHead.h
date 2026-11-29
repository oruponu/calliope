#pragma once

#include "engine/playhead/PlayheadFeed.h"
#include <juce_audio_basics/juce_audio_basics.h>

class TransportPlayHead : public juce::AudioPlayHead
{
public:
    explicit TransportPlayHead(PlayheadFeed& feedRef);

    // Audio thread, once at the start of every audio callback before the graph runs. callbackTimeMs is on the
    // Time::getMillisecondCounterHiRes() clock, like MidiMessageCollector's.
    void beginBlock(double callbackTimeMs, double sampleRate);
    // When the device (re)starts, so that the first block has no previous callback.
    void reset();

    juce::Optional<PositionInfo> getPosition() const override;

private:
    PlayheadFeed& feed;
    TransportState lastState;
    double previousCallbackTimeMs = 0.0;
    bool hasPreviousCallback = false;
    juce::Optional<PositionInfo> position;
};
