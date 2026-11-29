#include "app/PlayheadDeviceCallback.h"

PlayheadDeviceCallback::PlayheadDeviceCallback(juce::AudioIODeviceCallback& innerRef, TransportPlayHead& playHeadRef)
    : inner(innerRef), playHead(playHeadRef)
{
}

void PlayheadDeviceCallback::audioDeviceIOCallbackWithContext(const float* const* inputChannelData,
                                                              int numInputChannels, float* const* outputChannelData,
                                                              int numOutputChannels, int numSamples,
                                                              const juce::AudioIODeviceCallbackContext& context)
{
    playHead.beginBlock(juce::Time::getMillisecondCounterHiRes(), sampleRate);
    inner.audioDeviceIOCallbackWithContext(inputChannelData, numInputChannels, outputChannelData, numOutputChannels,
                                           numSamples, context);
}

void PlayheadDeviceCallback::audioDeviceAboutToStart(juce::AudioIODevice* device)
{
    sampleRate = device->getCurrentSampleRate();
    playHead.reset();
    inner.audioDeviceAboutToStart(device);
}

void PlayheadDeviceCallback::audioDeviceStopped()
{
    inner.audioDeviceStopped();
}

void PlayheadDeviceCallback::audioDeviceError(const juce::String& errorMessage)
{
    inner.audioDeviceError(errorMessage);
}
