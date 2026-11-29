#pragma once

#include "engine/render/RenderSource.h"
#include <cstdint>
#include <juce_audio_processors/juce_audio_processors.h>

class PluginRenderSource : public RenderSource, private juce::AudioPlayHead
{
public:
    explicit PluginRenderSource(juce::AudioProcessor& processorRef);
    ~PluginRenderSource() override;

    int getLatencySamples() const override;
    int getNumBufferChannels() const override;
    int getNumMixedChannels() const override;
    void process(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override;

private:
    juce::Optional<PositionInfo> getPosition() const override;

    juce::AudioProcessor& processor;
    double sampleRate;
    std::int64_t samplePosition = 0;
};
