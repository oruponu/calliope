#pragma once

#include "engine/playback/PlaybackSnapshot.h"
#include "engine/playhead/SeqLock.h"
#include "engine/playhead/SingleReaderHandoff.h"
#include "engine/playhead/TransportState.h"
#include <memory>
#include <mutex>
#include <optional>

class PlayheadFeed
{
public:
    // Timer and message threads; serialised by a mutex the audio thread never takes.
    void publishState(const TransportState& state);
    // Message thread.
    void publishSnapshot(std::shared_ptr<const PlaybackSnapshot> snapshot);
    // The audio thread. nullopt as SeqLock::tryRead.
    std::optional<TransportState> readState() const;
    const PlaybackSnapshot* acquireSnapshot();

private:
    std::mutex stateWriteMutex;
    SeqLock<TransportState> stateLock;
    SingleReaderHandoff<PlaybackSnapshot> snapshotHandoff;
};
