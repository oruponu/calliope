#pragma once

#include "engine/chase/ChaseTracker.h"
#include "engine/metronome/CountIn.h"
#include "engine/metronome/MetronomeListener.h"
#include "engine/playback/PlaybackListener.h"
#include "engine/playback/PlaybackProcessor.h"
#include "engine/playback/PlaybackSnapshot.h"
#include "engine/playhead/PlayheadFeed.h"
#include "engine/recording/RecordingInbox.h"
#include "engine/recording/RecordingLayer.h"
#include "engine/transport/LoopRange.h"
#include "model/MidiSequence.h"
#include <atomic>
#include <cstdint>
#include <functional>
#include <juce_events/juce_events.h>
#include <memory>
#include <vector>

class PlaybackEngine : private juce::HighResolutionTimer
{
public:
    // While alive, no timer callback is running. Nestable; message thread only.
    class ScopedPause
    {
    public:
        explicit ScopedPause(PlaybackEngine& engineRef);
        ~ScopedPause();

        ScopedPause(const ScopedPause&) = delete;
        ScopedPause& operator=(const ScopedPause&) = delete;

    private:
        PlaybackEngine& engine;
    };

    PlaybackEngine();
    ~PlaybackEngine() override;

    void setSequence(const MidiSequence* seq);
    void rebuildSnapshot();

    void play();
    void stop();
    // Moves the playhead back to the start of its bar, clicks `bars` bars of the time signature there, whether or not
    // the metronome is on, then plays from it. A seek during the count-in moves where playback starts. Plays at once
    // from the playhead when bars is 0 or less.
    void playWithCountIn(int bars);
    bool isCountingIn() const;
    bool isPlaying() const;

    double getCurrentTick() const;
    void setPositionInTicks(int tick);

    void setLoopEnabled(bool enabled);
    bool isLoopEnabled() const;
    void setLoopRange(int startTick, int endTick);
    int getLoopStartTick() const;
    int getLoopEndTick() const;

    void addListener(PlaybackListener* listener);
    void removeListener(PlaybackListener* listener);

    void setMetronomeListener(MetronomeListener* listener);
    void setMetronomeEnabled(bool enabled);
    bool isMetronomeEnabled() const;

    void releaseActiveNotesForTrack(TrackId trackId);
    // Offs the notes sounding on the plugin of pluginTrack, from whichever track they came.
    void releaseActiveNotesOnPlugin(TrackId pluginTrack);

    // The plugin on pluginTrack is a new instrument: playback sends every target on it its entire chased state.
    // Message thread, while paused.
    void resendChaseToPlugin(TrackId pluginTrack);

    bool isPaused() const;

    // Read on the timer thread, so replace or clear it only while playback is stopped, and keep it alive until it
    // is cleared.
    void setRecordingInbox(RecordingInbox* inbox);

    // Mixed into every snapshot built after this call. Message thread.
    void setRecordingLayer(const RecordingLayer* layer);

    // What the plugins in the audio graph see as the transport. Published to by the message and timer threads.
    PlayheadFeed& getPlayheadFeed();

    // Message thread. The timer publishes it from its next callback.
    void setRecordingActive(bool active);

    // Called on the message thread.
    std::function<void()> onStopped;

private:
    LoopRange currentLoop() const;
    // Message thread, while playback is stopped.
    void publishStopped();
    // Timer thread, or the message thread while the timer is stopped.
    void publishCountingIn(int startTick);
    void publishPlaying(double timeMs, double tick, double ticksPerMs);

    const RecordingLayer* recordingLayer = nullptr;

    std::atomic<RecordingInbox*> recordingInbox{nullptr};

    void hiResTimerCallback() override;
    void processRange(const PlaybackSnapshot& snap, int fromTick, int toTick, PlaybackListener& sink);
    // Returns whether the count-in ended, so that the callback goes on to play from its end.
    bool advanceCountIn(const PlaybackSnapshot& snap, RecordingInbox* inbox, PlaybackListener& sink);
    void chaseAll(const PlaybackSnapshot& snap, int tick, PlaybackListener& sink);
    void chaseChangesSince(const PlaybackSnapshot& snap, int tick, PlaybackListener& sink);

    const MidiSequence* sequence = nullptr;

    std::atomic<bool> playing{false};
    std::atomic<double> tickPosition{0.0};
    std::atomic<int> pendingSeekTick{-1};

    std::atomic<bool> loopEnabled{false};
    std::atomic<std::uint64_t> loopRange{0};
    std::atomic<MetronomeListener*> metronomeListener{nullptr};
    std::atomic<bool> metronomeEnabled{false};

    double lastCallbackTimeMs = 0.0;
    std::shared_ptr<const PlaybackSnapshot> lastSeenSnapshot;

    std::shared_ptr<const PlaybackSnapshot> currentOwner;
    std::atomic<std::shared_ptr<const PlaybackSnapshot>> snapshot;

    std::atomic<bool> countingIn{false};
    // Set on the message thread while the timer is stopped; otherwise used by the timer thread only.
    CountIn countIn;
    double countInStartMs = 0.0;
    double countInEndMs = 0.0;
    // The tempo at the playhead when the count-in started, which the whole count-in keeps.
    double countInTicksPerMs = 0.0;
    int countInSentTick = 0;
    double pausedAtMs = 0.0;

    PlayheadFeed playheadFeed;
    std::atomic<bool> recordingActive{false};
    // Where the current pass of playback began, for the published clock. Used by the timer thread only, except on
    // the message thread while the timer is stopped.
    int passStartTick = 0;
    bool passStartedByLoop = false;

    // These three are used by the timer thread only, except that needsFullChase and sentState are reset on the message
    // thread while the timer is stopped.
    bool needsFullChase = false;
    // The events sent since playback started, so that a snapshot change is compared with what the instruments have
    // rather than with the events as edited since.
    ChaseTracker sentState;
    // The audible tracks in the last snapshot examined for chase changes.
    std::vector<PlaybackTrackContext> chasedContexts;

    int pauseDepth = 0;
    bool resumeTimerAfterPause = false;

    PlaybackProcessor processor;
    std::vector<PlaybackListener*> listeners;
};
