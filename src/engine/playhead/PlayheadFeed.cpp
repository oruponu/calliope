#include "engine/playhead/PlayheadFeed.h"

void PlayheadFeed::publishState(const TransportState& state)
{
    const std::scoped_lock lock(stateWriteMutex);
    stateLock.write(state);
}

void PlayheadFeed::publishSnapshot(std::shared_ptr<const PlaybackSnapshot> snapshot)
{
    snapshotHandoff.publish(std::move(snapshot));
}

std::optional<TransportState> PlayheadFeed::readState() const
{
    return stateLock.tryRead();
}

const PlaybackSnapshot* PlayheadFeed::acquireSnapshot()
{
    return snapshotHandoff.acquire();
}
