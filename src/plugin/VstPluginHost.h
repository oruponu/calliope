#pragma once

#include "engine/playback/PlaybackListener.h"
#include "engine/thru/LiveMidiSink.h"
#include "model/MidiSequence.h"
#include "model/track/PluginAssignment.h"
#include "model/track/TrackId.h"
#include "plugin/PluginStateChangeWatcher.h"
#include "plugin/RetiredStateStore.h"
#include <cstddef>
#include <functional>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <memory>
#include <mutex>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class PlaybackEngine;

class VstPluginHost : public PlaybackListener, public LiveMidiSink, public MidiSequence::Listener
{
public:
    explicit VstPluginHost(PluginStateChangeWatcher& watcher);
    ~VstPluginHost() override;

    void prepare(juce::AudioProcessorGraph& graph, juce::AudioProcessorGraph::NodeID audioOutNodeId);
    void setSequence(MidiSequence* sequence);
    void setPlaybackEngine(PlaybackEngine* engine);

    std::optional<juce::PluginDescription> describePluginFile(const juce::File& file);
    bool attachPlugin(TrackId trackId, const juce::PluginDescription& description);
    void detachPlugin(TrackId trackId);

    juce::String getPluginName(TrackId trackId) const;
    juce::AudioProcessor* getPluginProcessor(TrackId trackId) const;
    std::optional<std::vector<std::byte>> getPluginState(TrackId trackId) const;
    const std::unordered_set<TrackId>& getFailedTracks() const { return failedIds; }

    // Suspends the graph and switches every loaded plugin to offline processing, cleared of any sound. Message
    // thread; playback must be stopped.
    std::unordered_map<TrackId, juce::AudioProcessor*> beginOfflineRender();
    // Switches the plugins back to real-time processing, drops the MIDI queued for them meanwhile, and resumes the
    // graph.
    void endOfflineRender();
    double getSampleRate() const;
    int getBlockSize() const;

    juce::AudioPluginFormatManager& getFormatManager() { return formatManager; }

    void onNoteOn(const PlaybackTrackContext& ctx, const MidiNote& note) override;
    void onNoteOff(const PlaybackTrackContext& ctx, const MidiNote& note) override;
    void onSysEx(const PlaybackTrackContext& ctx, const SysExEvent& sysEx) override;
    void onMidiEvent(const PlaybackTrackContext& ctx, const MidiEvent& event) override;
    void sendLive(const PlaybackTrackContext& ctx, const juce::MidiMessage& message) override;

    void flushPendingStateChanges();

    std::function<void(TrackId)> onPluginDetached;
    std::function<void()> onPluginStateChanged;

private:
    struct Instance
    {
        juce::AudioProcessorGraph::NodeID pluginNode;
        juce::AudioProcessorGraph::NodeID sourceNode;
        juce::MidiMessageCollector* collector = nullptr;
        std::weak_ptr<const PluginAssignment> owner;
    };

    void tracksChanged() override;
    void sequenceReset() override;
    void syncWithSequence();
    bool createInstance(TrackId trackId, const juce::PluginDescription& description, const juce::MemoryBlock* state);
    void destroyInstance(TrackId trackId);
    juce::MidiMessageCollector* resolveCollector(const PlaybackTrackContext& ctx) const;

    juce::AudioPluginFormatManager formatManager;
    juce::AudioProcessorGraph* graph = nullptr;
    juce::AudioProcessorGraph::NodeID audioOutNodeId;
    MidiSequence* sequence = nullptr;
    PlaybackEngine* playbackEngine = nullptr;
    // The playback timer is kept out of `instances` by pausing the engine, which does not stop the MIDI
    // input thread. sendLive holds this while it uses a collector, so a node can be removed as soon as its
    // entry has been erased under this lock.
    std::mutex liveMutex;
    std::unordered_map<TrackId, Instance> instances;
    RetiredStateStore<juce::MemoryBlock> retiredStates;
    std::unordered_set<TrackId> failedIds;
    PluginStateChangeWatcher& stateWatcher;
};
