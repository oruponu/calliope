#include "plugin/PluginRenderSource.h"
#include <algorithm>

PluginRenderSource::PluginRenderSource(juce::AudioProcessor& processorRef)
    : processor(processorRef), sampleRate(processor.getSampleRate())
{
    processor.setPlayHead(this);
}

PluginRenderSource::~PluginRenderSource()
{
    processor.setPlayHead(nullptr);
}

int PluginRenderSource::getLatencySamples() const
{
    return processor.getLatencySamples();
}

int PluginRenderSource::getNumBufferChannels() const
{
    return std::max(processor.getTotalNumInputChannels(), processor.getTotalNumOutputChannels());
}

int PluginRenderSource::getNumMixedChannels() const
{
    return std::min(processor.getMainBusNumOutputChannels(), 2);
}

void PluginRenderSource::process(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    const juce::ScopedLock lock(processor.getCallbackLock());
    processor.processBlock(buffer, midi);
    samplePosition += buffer.getNumSamples();
}

juce::Optional<juce::AudioPlayHead::PositionInfo> PluginRenderSource::getPosition() const
{
    PositionInfo info;
    info.setTimeInSamples(samplePosition);
    info.setTimeInSeconds(sampleRate > 0.0 ? static_cast<double>(samplePosition) / sampleRate : 0.0);
    return info;
}
