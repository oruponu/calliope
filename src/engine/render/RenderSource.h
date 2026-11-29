#pragma once

#include "engine/playhead/PlayheadPosition.h"
#include <juce_audio_basics/juce_audio_basics.h>

class RenderSource
{
public:
    virtual ~RenderSource() = default;
    virtual int getLatencySamples() const = 0;
    // Channels of the buffer passed to process.
    virtual int getNumBufferChannels() const = 0;
    // Leading channels of that buffer mixed into left and right: 0, 1 (left only) or 2.
    virtual int getNumMixedChannels() const = 0;
    // The buffer arrives cleared.
    virtual void process(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi,
                         const PlayheadPosition& position) = 0;
};
