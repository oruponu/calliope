#pragma once

#include "engine/playhead/TransportPlayHead.h"
#include <juce_audio_devices/juce_audio_devices.h>

// Runs the play head's per-block step before the player, so that every plugin in the block sees the same position.
class PlayheadDeviceCallback : public juce::AudioIODeviceCallback
{
public:
    PlayheadDeviceCallback(juce::AudioIODeviceCallback& innerRef, TransportPlayHead& playHeadRef);

    void audioDeviceIOCallbackWithContext(const float* const* inputChannelData, int numInputChannels,
                                          float* const* outputChannelData, int numOutputChannels, int numSamples,
                                          const juce::AudioIODeviceCallbackContext& context) override;
    void audioDeviceAboutToStart(juce::AudioIODevice* device) override;
    void audioDeviceStopped() override;
    void audioDeviceError(const juce::String& errorMessage) override;

private:
    juce::AudioIODeviceCallback& inner;
    TransportPlayHead& playHead;
    double sampleRate = 0.0;
};
