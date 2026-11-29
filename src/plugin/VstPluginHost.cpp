#include "plugin/VstPluginHost.h"
#include "engine/PlaybackEngine.h"
#include "engine/playback/MidiMessages.h"
#include "model/track/MidiTrack.h"
#include "plugin/PluginAssignmentCodec.h"
#include "plugin/PluginSyncPlan.h"
#include <optional>
#include <ranges>

namespace
{
class MidiSourceProcessor : public juce::AudioProcessor
{
public:
    MidiSourceProcessor() : AudioProcessor(BusesProperties()) {}

    const juce::String getName() const override { return "MIDI Source"; }

    void prepareToPlay(double sampleRate, int) override { collector.reset(sampleRate); }
    void releaseResources() override {}

    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override
    {
        midi.clear();
        collector.removeNextBlockOfMessages(midi, buffer.getNumSamples());
    }

    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 0.0; }
    bool hasEditor() const override { return false; }
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override {}
    void setStateInformation(const void*, int) override {}

    juce::MidiMessageCollector collector;
};
} // namespace

VstPluginHost::VstPluginHost(PluginStateChangeWatcher& watcher) : stateWatcher(watcher)
{
    juce::addDefaultFormatsToManager(formatManager);
    stateWatcher.onChanged = [this]
    {
        if (onPluginStateChanged)
            onPluginStateChanged();
    };
}

VstPluginHost::~VstPluginHost()
{
    for (const auto& [trackId, _] : instances)
        if (auto* processor = getPluginProcessor(trackId))
            stateWatcher.unwatch(*processor);
    // The watcher outlives the host, so a report still pending must not call back into it.
    stateWatcher.onChanged = nullptr;
    if (sequence != nullptr)
        sequence->removeListener(this);
}

void VstPluginHost::prepare(juce::AudioProcessorGraph& g, juce::AudioProcessorGraph::NodeID audioOut)
{
    graph = &g;
    audioOutNodeId = audioOut;
}

void VstPluginHost::setSequence(MidiSequence* seq)
{
    if (sequence != nullptr)
        sequence->removeListener(this);
    sequence = seq;
    if (sequence != nullptr)
        sequence->addListener(this);
}

void VstPluginHost::setPlaybackEngine(PlaybackEngine* engine)
{
    playbackEngine = engine;
}

std::optional<juce::PluginDescription> VstPluginHost::describePluginFile(const juce::File& file)
{
    juce::OwnedArray<juce::PluginDescription> descriptions;
    for (int i = 0; i < formatManager.getNumFormats(); ++i)
        formatManager.getFormat(i)->findAllTypesForFile(descriptions, file.getFullPathName());

    if (descriptions.isEmpty())
        return std::nullopt;

    return *descriptions[0];
}

bool VstPluginHost::attachPlugin(TrackId trackId, const juce::PluginDescription& description)
{
    const auto built = buildInstance(description, nullptr);
    if (!built)
        return false;

    releaseInstance(trackId);
    std::optional<Instance> replaced;
    withPlaybackPaused(
        [&]
        {
            replaced = unlinkInstance(trackId);
            linkInstance(trackId, *built);
        });
    if (auto* processor = processorOf(*built))
        stateWatcher.watch(*processor);
    if (replaced)
        removeFromGraph(*replaced);
    failedIds.erase(trackId);
    return true;
}

void VstPluginHost::detachPlugin(TrackId trackId)
{
    releaseInstance(trackId);
    std::optional<Instance> removed;
    withPlaybackPaused([&] { removed = unlinkInstance(trackId); });
    if (removed)
        removeFromGraph(*removed);
    failedIds.erase(trackId);
}

juce::String VstPluginHost::getPluginName(TrackId trackId) const
{
    if (auto* processor = getPluginProcessor(trackId))
        return processor->getName();
    return {};
}

juce::AudioProcessor* VstPluginHost::getPluginProcessor(TrackId trackId) const
{
    if (graph == nullptr)
        return nullptr;

    auto it = instances.find(trackId);
    return it != instances.end() ? processorOf(it->second) : nullptr;
}

std::optional<std::vector<std::byte>> VstPluginHost::getPluginState(TrackId trackId) const
{
    auto* processor = getPluginProcessor(trackId);
    if (processor == nullptr)
        return std::nullopt;

    juce::MemoryBlock state;
    processor->getStateInformation(state);
    return PluginAssignmentCodec::toBytes(state);
}

std::unordered_map<TrackId, juce::AudioProcessor*> VstPluginHost::beginOfflineRender()
{
    std::unordered_map<TrackId, juce::AudioProcessor*> processors;
    if (graph == nullptr)
        return processors;

    graph->suspendProcessing(true);
    const double sampleRate = graph->getSampleRate();
    const int blockSize = graph->getBlockSize();
    processors.reserve(instances.size());
    for (const auto& [trackId, _] : instances)
    {
        auto* processor = getPluginProcessor(trackId);
        if (processor == nullptr)
            continue;

        processor->releaseResources();
        processor->setNonRealtime(true);
        processor->prepareToPlay(sampleRate, blockSize);
        processor->reset();
        processors.emplace(trackId, processor);
    }
    return processors;
}

void VstPluginHost::endOfflineRender()
{
    if (graph == nullptr)
        return;

    const double sampleRate = graph->getSampleRate();
    const int blockSize = graph->getBlockSize();
    for (const auto& [trackId, _] : instances)
    {
        auto* processor = getPluginProcessor(trackId);
        if (processor == nullptr)
            continue;

        processor->releaseResources();
        processor->setNonRealtime(false);
        processor->prepareToPlay(sampleRate, blockSize);
        processor->reset();
    }

    {
        std::lock_guard<std::mutex> lock(liveMutex);
        for (const auto& instance : instances | std::views::values)
            instance.collector->reset(sampleRate);
    }
    graph->suspendProcessing(false);
}

double VstPluginHost::getSampleRate() const
{
    return graph != nullptr ? graph->getSampleRate() : 0.0;
}

int VstPluginHost::getBlockSize() const
{
    return graph != nullptr ? graph->getBlockSize() : 0;
}

void VstPluginHost::onNoteOn(const PlaybackTrackContext& ctx, const MidiNote& note)
{
    auto* collector = resolveCollector(ctx);
    if (collector == nullptr)
        return;
    collector->addMessageToQueue(MidiMessages::stampedNow(MidiMessages::noteOn(ctx.channel, note)));
}

void VstPluginHost::onNoteOff(const PlaybackTrackContext& ctx, const MidiNote& note)
{
    auto* collector = resolveCollector(ctx);
    if (collector == nullptr)
        return;
    collector->addMessageToQueue(MidiMessages::stampedNow(MidiMessages::noteOff(ctx.channel, note)));
}

void VstPluginHost::onSysEx(const PlaybackTrackContext& ctx, const SysExEvent& sysEx)
{
    auto* collector = resolveCollector(ctx);
    if (collector == nullptr)
        return;
    collector->addMessageToQueue(MidiMessages::stampedNow(MidiMessages::sysEx(sysEx)));
}

void VstPluginHost::onMidiEvent(const PlaybackTrackContext& ctx, const MidiEvent& event)
{
    auto* collector = resolveCollector(ctx);
    if (collector == nullptr)
        return;

    collector->addMessageToQueue(MidiMessages::stampedNow(MidiMessages::event(ctx.channel, event)));
}

void VstPluginHost::sendLive(const PlaybackTrackContext& ctx, const juce::MidiMessage& message)
{
    std::lock_guard<std::mutex> lock(liveMutex);
    if (auto* collector = resolveCollector(ctx))
        collector->addMessageToQueue(message);
}

void VstPluginHost::flushPendingStateChanges()
{
    stateWatcher.flush();
}

void VstPluginHost::tracksChanged()
{
    syncWithSequence();
}

void VstPluginHost::sequenceReset()
{
    const auto trackIds = instances | std::views::keys | std::ranges::to<std::vector>();
    for (TrackId trackId : trackIds)
        releaseInstance(trackId);
    std::vector<Instance> removed;
    if (!trackIds.empty())
        withPlaybackPaused(
            [&]
            {
                for (TrackId trackId : trackIds)
                    if (auto instance = unlinkInstance(trackId))
                        removed.push_back(*instance);
            });
    for (const auto& instance : removed)
        removeFromGraph(instance);

    retiredStates.clear();
    failedIds.clear();
    stateWatcher.discardPending();
    syncWithSequence();
}

void VstPluginHost::syncWithSequence()
{
    if (sequence == nullptr)
        return;

    const auto liveIds = instances | std::views::keys | std::ranges::to<std::vector>();

    const auto plan = planPluginSync(*sequence, liveIds, failedIds);

    for (TrackId trackId : plan.toRetire)
    {
        if (auto* processor = getPluginProcessor(trackId))
        {
            juce::MemoryBlock state;
            processor->getStateInformation(state);
            retiredStates.put(trackId, instances.at(trackId).owner, std::move(state));
        }
    }

    for (auto& [trackId, instance] : instances)
        if (const int index = sequence->indexOf(trackId); index >= 0)
            instance.owner = sequence->getTrack(index).getPluginAssignment();

    std::vector<std::pair<TrackId, Instance>> built;
    for (TrackId trackId : plan.toCreate)
    {
        const auto assignment = sequence->getTrack(sequence->indexOf(trackId)).getPluginAssignment();
        const auto description = PluginAssignmentCodec::fromXml(assignment->descriptionXml);

        auto retired = retiredStates.take(trackId);
        std::optional<juce::MemoryBlock> state = retired;
        if (!state && !assignment->state.empty())
            state = PluginAssignmentCodec::toMemoryBlock(assignment->state);

        if (auto instance = description ? buildInstance(*description, state ? &*state : nullptr) : std::nullopt)
        {
            instance->owner = assignment;
            built.emplace_back(trackId, *instance);
            continue;
        }

        failedIds.insert(trackId);
        if (retired)
            retiredStates.put(trackId, assignment, std::move(*retired));
    }

    auto leaving = plan.toRetire;
    leaving.insert(leaving.end(), plan.toDestroy.begin(), plan.toDestroy.end());
    for (TrackId trackId : leaving)
        releaseInstance(trackId);

    std::vector<Instance> removed;
    if (!(leaving.empty() && built.empty()))
        withPlaybackPaused(
            [&]
            {
                for (TrackId trackId : leaving)
                    if (auto instance = unlinkInstance(trackId))
                        removed.push_back(*instance);
                for (const auto& [trackId, instance] : built)
                    linkInstance(trackId, instance);
            });
    for (const auto& instance : built | std::views::values)
        if (auto* processor = processorOf(instance))
            stateWatcher.watch(*processor);
    for (const auto& instance : removed)
        removeFromGraph(instance);

    retiredStates.collectExpired();
}

void VstPluginHost::withPlaybackPaused(const std::function<void()>& change)
{
    std::optional<PlaybackEngine::ScopedPause> pause;
    if (playbackEngine != nullptr)
        pause.emplace(*playbackEngine);
    change();
}

std::optional<VstPluginHost::Instance> VstPluginHost::buildInstance(const juce::PluginDescription& description,
                                                                    const juce::MemoryBlock* state)
{
    if (graph == nullptr)
        return std::nullopt;

    juce::String errorMessage;
    auto pluginInstance =
        formatManager.createPluginInstance(description, graph->getSampleRate(), graph->getBlockSize(), errorMessage);

    if (pluginInstance == nullptr)
        return std::nullopt;

    if (state != nullptr)
        pluginInstance->setStateInformation(state->getData(), static_cast<int>(state->getSize()));

    auto midiSourceProcessor = std::make_unique<MidiSourceProcessor>();
    auto* collectorPtr = &midiSourceProcessor->collector;
    auto midiSourceNode = graph->addNode(std::move(midiSourceProcessor));
    auto pluginNode = graph->addNode(std::move(pluginInstance));

    graph->addConnection({{midiSourceNode->nodeID, juce::AudioProcessorGraph::midiChannelIndex},
                          {pluginNode->nodeID, juce::AudioProcessorGraph::midiChannelIndex}});

    const int numOutputChannels = pluginNode->getProcessor()->getMainBusNumOutputChannels();
    const int channelsToConnect = juce::jmin(numOutputChannels, 2);
    for (int ch = 0; ch < channelsToConnect; ++ch)
        graph->addConnection({{pluginNode->nodeID, ch}, {audioOutNodeId, ch}});

    return Instance{pluginNode->nodeID, midiSourceNode->nodeID, collectorPtr, {}};
}

void VstPluginHost::releaseInstance(TrackId trackId)
{
    if (!instances.contains(trackId))
        return;

    if (auto* processor = getPluginProcessor(trackId))
        stateWatcher.unwatch(*processor);

    if (onPluginDetached)
        onPluginDetached(trackId);
}

std::optional<VstPluginHost::Instance> VstPluginHost::unlinkInstance(TrackId trackId)
{
    jassert(playbackEngine == nullptr || playbackEngine->isPaused());

    auto it = instances.find(trackId);
    if (it == instances.end())
        return std::nullopt;

    // Sent while the instance is still reached, so that no note-off is left for a plugin replacing it.
    if (playbackEngine != nullptr)
        playbackEngine->releaseActiveNotesOnPlugin(trackId);

    const Instance instance = it->second;
    std::lock_guard<std::mutex> lock(liveMutex);
    instances.erase(it);
    return instance;
}

void VstPluginHost::linkInstance(TrackId trackId, const Instance& instance)
{
    jassert(playbackEngine == nullptr || playbackEngine->isPaused());
    jassert(!instances.contains(trackId));

    {
        std::lock_guard<std::mutex> lock(liveMutex);
        instances.emplace(trackId, instance);
    }
    if (playbackEngine != nullptr)
        playbackEngine->resendChaseToPlugin(trackId);
}

void VstPluginHost::removeFromGraph(const Instance& instance)
{
    graph->removeNode(instance.sourceNode);
    graph->removeNode(instance.pluginNode);
}

juce::AudioProcessor* VstPluginHost::processorOf(const Instance& instance) const
{
    if (graph == nullptr)
        return nullptr;

    auto* node = graph->getNodeForId(instance.pluginNode);
    return node != nullptr ? node->getProcessor() : nullptr;
}

juce::MidiMessageCollector* VstPluginHost::resolveCollector(const PlaybackTrackContext& ctx) const
{
    if (ctx.destination != MidiTrack::OutputDestination::Plugin)
        return nullptr;

    auto it = instances.find(ctx.routeTarget);
    return it != instances.end() ? it->second.collector : nullptr;
}
