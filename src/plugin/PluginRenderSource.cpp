#include "plugin/PluginRenderSource.h"
#include "engine/playhead/ToPositionInfo.h"
#include <algorithm>

PluginRenderSource::PluginRenderSource(juce::AudioProcessor& processorRef) : processor(processorRef)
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

void PluginRenderSource::process(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi,
                                 const PlayheadPosition& position)
{
    positionInfo = toPositionInfo(position);
    const juce::ScopedLock lock(processor.getCallbackLock());
    processor.processBlock(buffer, midi);
}

juce::Optional<juce::AudioPlayHead::PositionInfo> PluginRenderSource::getPosition() const
{
    return positionInfo;
}
