#include "engine/PlaybackEngine.h"
#include "engine/chase/Chase.h"
#include "engine/metronome/MetronomeClicks.h"
#include <algorithm>
#include <utility>

namespace
{
class FanOut : public PlaybackListener
{
public:
    explicit FanOut(const std::vector<PlaybackListener*>& l, ChaseTracker* sentState = nullptr)
        : listeners(l), sent(sentState)
    {
    }
    void onNoteOn(const PlaybackTrackContext& c, const MidiNote& n) override
    {
        for (auto* x : listeners)
            x->onNoteOn(c, n);
    }
    void onNoteOff(const PlaybackTrackContext& c, const MidiNote& n) override
    {
        for (auto* x : listeners)
            x->onNoteOff(c, n);
    }
    void onMidiEvent(const PlaybackTrackContext& c, const MidiEvent& e) override
    {
        if (sent != nullptr)
            sent->record(c, e);
        for (auto* x : listeners)
            x->onMidiEvent(c, e);
    }
    void onSysEx(const PlaybackTrackContext& c, const SysExEvent& s) override
    {
        for (auto* x : listeners)
            x->onSysEx(c, s);
    }

private:
    const std::vector<PlaybackListener*>& listeners;
    ChaseTracker* sent;
};

std::uint64_t packLoop(int startTick, int endTick)
{
    return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(startTick)) << 32) |
           static_cast<std::uint64_t>(static_cast<std::uint32_t>(endTick));
}
int loopStartOf(std::uint64_t packed)
{
    return static_cast<int>(static_cast<std::uint32_t>(packed >> 32));
}
int loopEndOf(std::uint64_t packed)
{
    return static_cast<int>(static_cast<std::uint32_t>(packed & 0xffffffffULL));
}

double ticksPerMsAt(const PlaybackSnapshot& snap, int tick)
{
    return snap.getTempoAt(tick) * snap.ticksPerQuarterNote / 60000.0;
}
} // namespace

PlaybackEngine::ScopedPause::ScopedPause(PlaybackEngine& engineRef) : engine(engineRef)
{
    if (engine.pauseDepth++ > 0)
        return;

    engine.resumeTimerAfterPause = engine.isTimerRunning();
    if (!engine.resumeTimerAfterPause)
        return;
    engine.stopTimer();
    engine.pausedAtMs = juce::Time::getMillisecondCounterHiRes();
    if (auto* inbox = engine.recordingInbox.load())
        inbox->clockHalted();
    // Holds the position while paused, so that plugins do not see it run ahead of the timer.
    if (engine.playing && !engine.countingIn)
        engine.publishPlaying(engine.pausedAtMs, engine.tickPosition.load(), 0.0);
}

PlaybackEngine::ScopedPause::~ScopedPause()
{
    if (--engine.pauseDepth > 0)
        return;

    if (!std::exchange(engine.resumeTimerAfterPause, false) || !engine.playing)
        return;

    engine.rebuildSnapshot();
    engine.lastSeenSnapshot.reset();
    const double now = juce::Time::getMillisecondCounterHiRes();
    engine.lastCallbackTimeMs = now;
    auto* inbox = engine.recordingInbox.load();
    if (engine.countingIn)
    {
        // The count-in resumes where it paused, so the clicks keep their spacing.
        const double pausedMs = now - engine.pausedAtMs;
        engine.countInStartMs += pausedMs;
        engine.countInEndMs += pausedMs;
        if (inbox != nullptr)
            inbox->countInDelayed(engine.countInEndMs);
    }
    else
    {
        const double tick = engine.tickPosition.load();
        const double ticksPerMs = ticksPerMsAt(*engine.currentOwner, static_cast<int>(tick));
        if (inbox != nullptr)
            inbox->updateClock(engine.lastCallbackTimeMs, tick, ticksPerMs, engine.currentLoop());
        // Anchors the published clock at the resume time, so that the first audio block does not locate before the
        // position held during the pause.
        engine.passStartTick = static_cast<int>(tick);
        engine.passStartedByLoop = false;
        engine.publishPlaying(engine.lastCallbackTimeMs, tick, ticksPerMs);
    }
    engine.startTimer(1);
}

PlaybackEngine::PlaybackEngine() = default;

PlaybackEngine::~PlaybackEngine()
{
    stop();
}

void PlaybackEngine::setSequence(const MidiSequence* seq)
{
    sequence = seq;
    if (sequence == nullptr)
    {
        if (isTimerRunning())
            stopTimer();
        playing = false;
        countingIn = false;
        FanOut sink(listeners);
        processor.sendAllNoteOffs(sink);
        snapshot.store(nullptr);
        currentOwner.reset();
        lastSeenSnapshot.reset();
        pendingSeekTick.store(-1);
        playheadFeed.publishSnapshot(nullptr);
        publishStopped();
        return;
    }
    rebuildSnapshot();
}

void PlaybackEngine::setRecordingLayer(const RecordingLayer* layer)
{
    recordingLayer = layer;
}

void PlaybackEngine::rebuildSnapshot()
{
    if (sequence == nullptr)
        return;
    auto fresh = std::make_shared<const PlaybackSnapshot>(
        PlaybackSnapshot::build(*sequence, recordingLayer != nullptr ? &recordingLayer->getTake() : nullptr));
    currentOwner = fresh;
    snapshot.store(fresh);
    playheadFeed.publishSnapshot(fresh);
}

void PlaybackEngine::play()
{
    if (sequence == nullptr || playing)
        return;
    rebuildSnapshot();

    playing = true;
    needsFullChase = true;
    sentState.clear();
    lastSeenSnapshot.reset();
    lastCallbackTimeMs = juce::Time::getMillisecondCounterHiRes();
    const int tick = static_cast<int>(tickPosition.load());
    passStartTick = tick;
    passStartedByLoop = false;
    if (auto* inbox = recordingInbox.load())
        inbox->playbackStarted(lastCallbackTimeMs, tick, ticksPerMsAt(*currentOwner, tick), currentLoop());
    publishPlaying(lastCallbackTimeMs, tick, ticksPerMsAt(*currentOwner, tick));
    startTimer(1);
}

void PlaybackEngine::playWithCountIn(int bars)
{
    if (bars <= 0)
    {
        play();
        return;
    }
    if (sequence == nullptr || playing)
        return;
    rebuildSnapshot();

    const int tick = barStartAtOrBefore(currentOwner->timeSignatureChanges, currentOwner->ticksPerQuarterNote,
                                        static_cast<int>(tickPosition.load()));
    tickPosition.store(static_cast<double>(tick));
    countIn = makeCountIn(currentOwner->timeSignatureChanges, currentOwner->ticksPerQuarterNote, tick, bars);
    countInTicksPerMs = ticksPerMsAt(*currentOwner, tick);
    countInStartMs = juce::Time::getMillisecondCounterHiRes();
    countInEndMs = countInStartMs + countIn.lengthTicks / countInTicksPerMs;
    countInSentTick = 0;
    countingIn = true;

    playing = true;
    needsFullChase = true;
    sentState.clear();
    lastSeenSnapshot.reset();
    lastCallbackTimeMs = countInStartMs;
    if (auto* inbox = recordingInbox.load())
        inbox->countInStarted(countInEndMs, tick, countInTicksPerMs, currentLoop());
    publishCountingIn(tick);
    startTimer(1);
}

bool PlaybackEngine::isCountingIn() const
{
    return countingIn.load();
}

void PlaybackEngine::stop()
{
    if (!playing)
        return;

    stopTimer();
    playing = false;
    countingIn = false;
    if (auto* inbox = recordingInbox.load())
        inbox->clockHalted();

    FanOut sink(listeners);
    processor.sendAllNoteOffs(sink);

    const int seek = pendingSeekTick.exchange(-1);
    if (seek >= 0)
        tickPosition.store((double)seek);
    publishStopped();

    if (onStopped)
        onStopped();
}

bool PlaybackEngine::isPlaying() const
{
    return playing;
}

double PlaybackEngine::getCurrentTick() const
{
    return tickPosition.load();
}

void PlaybackEngine::setPositionInTicks(int tick)
{
    if (playing)
    {
        pendingSeekTick.store(tick);
    }
    else
    {
        FanOut sink(listeners);
        processor.sendAllNoteOffs(sink);
        tickPosition.store((double)tick);
        pendingSeekTick.store(-1);
        publishStopped();
    }
}

void PlaybackEngine::setLoopEnabled(bool enabled)
{
    loopEnabled.store(enabled);
    if (!playing)
        publishStopped();
}
bool PlaybackEngine::isLoopEnabled() const
{
    return loopEnabled.load();
}
void PlaybackEngine::setLoopRange(int startTick, int endTick)
{
    loopRange.store(packLoop(startTick, endTick));
    if (!playing)
        publishStopped();
}
int PlaybackEngine::getLoopStartTick() const
{
    return loopStartOf(loopRange.load());
}
int PlaybackEngine::getLoopEndTick() const
{
    return loopEndOf(loopRange.load());
}

void PlaybackEngine::addListener(PlaybackListener* listener)
{
    listeners.push_back(listener);
}
void PlaybackEngine::removeListener(PlaybackListener* listener)
{
    std::erase(listeners, listener);
}

void PlaybackEngine::setMetronomeListener(MetronomeListener* listener)
{
    metronomeListener.store(listener);
}
void PlaybackEngine::setMetronomeEnabled(bool enabled)
{
    metronomeEnabled.store(enabled);
}
bool PlaybackEngine::isMetronomeEnabled() const
{
    return metronomeEnabled.load();
}

void PlaybackEngine::releaseActiveNotesForTrack(TrackId trackId)
{
    FanOut sink(listeners);
    processor.releaseActiveNotesForTrack(trackId, sink);
}

void PlaybackEngine::releaseActiveNotesOnPlugin(TrackId pluginTrack)
{
    FanOut sink(listeners);
    processor.releaseActiveNotesOnPlugin(pluginTrack, sink);
}

void PlaybackEngine::resendChaseToPlugin(TrackId pluginTrack)
{
    jassert(isPaused());
    forgetPluginInstrument(sentState, chasedContexts, pluginTrack);
    lastSeenSnapshot.reset();
}

bool PlaybackEngine::isPaused() const
{
    return pauseDepth > 0;
}

void PlaybackEngine::setRecordingInbox(RecordingInbox* inbox)
{
    recordingInbox.store(inbox);
}

LoopRange PlaybackEngine::currentLoop() const
{
    const std::uint64_t packed = loopRange.load();
    return {loopEnabled.load(), loopStartOf(packed), loopEndOf(packed)};
}

void PlaybackEngine::setRecordingActive(bool active)
{
    recordingActive.store(active);
}

PlayheadFeed& PlaybackEngine::getPlayheadFeed()
{
    return playheadFeed;
}

void PlaybackEngine::publishStopped()
{
    TransportState state;
    state.mode = TransportState::Mode::Stopped;
    state.clock.tick = tickPosition.load();
    state.clock.loop = currentLoop();
    playheadFeed.publishState(state);
}

void PlaybackEngine::publishCountingIn(int startTick)
{
    TransportState state;
    state.mode = TransportState::Mode::CountingIn;
    state.recording = recordingActive.load();
    state.clock.tick = static_cast<double>(startTick);
    state.clock.loop = currentLoop();
    playheadFeed.publishState(state);
}

void PlaybackEngine::publishPlaying(double timeMs, double tick, double ticksPerMs)
{
    TransportState state;
    state.mode = TransportState::Mode::Playing;
    state.recording = recordingActive.load();
    state.clock.timeMs = timeMs;
    state.clock.tick = tick;
    state.clock.ticksPerMs = ticksPerMs;
    state.clock.loop = currentLoop();
    state.clock.passStartTick = passStartTick;
    state.clock.passStartedByLoop = passStartedByLoop;
    playheadFeed.publishState(state);
}

void PlaybackEngine::hiResTimerCallback()
{
    if (!playing)
        return;

    auto snap = snapshot.load();
    if (!snap)
        return;

    FanOut sink(listeners, &sentState);
    auto* inbox = recordingInbox.load();

    if (countingIn.load() && !advanceCountIn(*snap, inbox, sink))
        return;

    if (snap != lastSeenSnapshot)
    {
        const int tick = (int)tickPosition.load();
        processor.resetCursors(*snap, tick);
        if (needsFullChase)
            chaseAll(*snap, tick, sink);
        else
            chaseChangesSince(*snap, tick, sink);
        lastSeenSnapshot = snap;
    }

    int seek = pendingSeekTick.exchange(-1);
    if (seek >= 0)
    {
        const int fromTick = static_cast<int>(tickPosition.load());
        processor.sendAllNoteOffs(sink);
        tickPosition.store((double)seek);
        passStartTick = seek;
        passStartedByLoop = false;
        processor.resetCursors(*snap, seek);
        chaseAll(*snap, seek, sink);
        // The seek lands at the previous callback's time; this callback then advances from there.
        if (inbox != nullptr)
            inbox->jumped(lastCallbackTimeMs, fromTick, seek, ticksPerMsAt(*snap, seek), currentLoop());
    }

    const double now = juce::Time::getMillisecondCounterHiRes();
    const double elapsedMs = now - lastCallbackTimeMs;
    lastCallbackTimeMs = now;

    const double previousPos = tickPosition.load();
    const int previousTick = (int)previousPos;
    const double newPos = snap->tickAfter(previousPos, elapsedMs);

    const std::uint64_t lr = loopRange.load();
    const int ls = loopStartOf(lr);
    const int le = loopEndOf(lr);
    if (loopEnabled.load() && le > ls && newPos >= le)
    {
        processRange(*snap, previousTick, le, sink);
        processor.sendAllNoteOffs(sink);

        // The time left after reaching the loop end plays on from the loop start, at the tempo there.
        const double msToLoopEnd = previousPos < le ? snap->msBetween(previousPos, le) : 0.0;
        double wrapped = snap->tickAfter(ls, std::max(0.0, elapsedMs - msToLoopEnd));
        if (wrapped > (double)le)
            wrapped = (double)ls;
        tickPosition.store(wrapped);
        processor.resetCursors(*snap, ls);
        chaseAll(*snap, ls, sink);

        const int headEnd = (int)wrapped;
        if (headEnd > ls)
            processRange(*snap, ls, headEnd, sink);
        passStartTick = ls;
        passStartedByLoop = true;
        if (inbox != nullptr)
            inbox->loopWrapped(now, wrapped, ticksPerMsAt(*snap, headEnd), {true, ls, le});
        publishPlaying(now, wrapped, ticksPerMsAt(*snap, headEnd));
        return;
    }

    tickPosition.store(newPos);
    const int currentTick = (int)newPos;
    if (currentTick > previousTick)
        processRange(*snap, previousTick, currentTick, sink);
    if (inbox != nullptr)
        inbox->updateClock(now, newPos, ticksPerMsAt(*snap, currentTick), currentLoop());
    publishPlaying(now, newPos, ticksPerMsAt(*snap, currentTick));
}

bool PlaybackEngine::advanceCountIn(const PlaybackSnapshot& snap, RecordingInbox* inbox, PlaybackListener& sink)
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    const int seek = pendingSeekTick.exchange(-1);
    const int startTick = seek >= 0 ? seek : static_cast<int>(tickPosition.load());
    // Keeps the inbox's clock on the tempo and loop that playback will start with, like updateClock does while playing.
    const bool updated =
        inbox == nullptr || inbox->countInUpdated(startTick, ticksPerMsAt(snap, startTick), currentLoop());
    if (seek >= 0)
    {
        if (updated)
        {
            tickPosition.store(static_cast<double>(seek));
        }
        else
        {
            // Input stamped past the end has already started recording at the old start, so the seek becomes an
            // ordinary jump from there once playback starts below. A newer seek requested meanwhile wins.
            int none = -1;
            pendingSeekTick.compare_exchange_strong(none, seek);
        }
    }
    publishCountingIn(startTick);
    // Sent at the start of the count-in, so that the instruments are ready for the first note. A rejected seek is
    // chased as the jump it becomes.
    if (updated && (needsFullChase || seek >= 0))
        chaseAll(snap, startTick, sink);

    const bool ended = !updated || now >= countInEndMs;
    const int reached =
        ended ? countIn.lengthTicks
              : std::min(countIn.lengthTicks, static_cast<int>((now - countInStartMs) * countInTicksPerMs));
    if (auto* listener = metronomeListener.load())
        for (const auto& click : countInClicksInRange(countIn, countInSentTick, reached))
            listener->onMetronomeClick(click.accent);
    countInSentTick = reached;
    if (!ended)
        return false;

    countingIn = false;
    passStartTick = startTick;
    passStartedByLoop = false;
    // Playback starts at the end of the count-in, where the inbox already anchors its clock.
    lastCallbackTimeMs = countInEndMs;
    lastSeenSnapshot.reset();
    if (inbox != nullptr)
        inbox->countInEnded();
    return true;
}

void PlaybackEngine::chaseAll(const PlaybackSnapshot& snap, int tick, PlaybackListener& sink)
{
    for (const auto& se : chaseEvents(snap, tick))
        sink.onMidiEvent(se.ctx, se.event);
    chasedContexts = snap.contexts;
    needsFullChase = false;
}

void PlaybackEngine::chaseChangesSince(const PlaybackSnapshot& snap, int tick, PlaybackListener& sink)
{
    for (const auto& se : chaseChanges(sentState, chasedContexts, snap, tick))
        sink.onMidiEvent(se.ctx, se.event);
    chasedContexts = snap.contexts;
}

void PlaybackEngine::processRange(const PlaybackSnapshot& snap, int fromTick, int toTick, PlaybackListener& sink)
{
    processor.process(snap, fromTick, toTick, sink);

    auto* listener = metronomeListener.load();
    if (listener == nullptr || !metronomeEnabled.load())
        return;
    for (const auto& click :
         metronomeClicksInRange(snap.timeSignatureChanges, snap.ticksPerQuarterNote, fromTick, toTick))
        listener->onMetronomeClick(click.accent);
}
