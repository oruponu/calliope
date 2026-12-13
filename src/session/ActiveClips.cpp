#include "session/ActiveClips.h"
#include "model/clip/MidiClip.h"
#include <cstdint>
#include <limits>

namespace
{
std::int64_t distanceTo(const MidiClip& clip, int playheadTick)
{
    if (playheadTick < clip.getStart())
        return static_cast<std::int64_t>(clip.getStart()) - playheadTick;
    if (playheadTick < clip.getEnd())
        return 0;
    return static_cast<std::int64_t>(playheadTick) - (clip.getEnd() - 1);
}
} // namespace

void ActiveClips::remember(const MidiSequence& sequence, ClipId clip)
{
    if (const auto location = sequence.locate(clip))
        remembered[sequence.getTrack(location->trackIndex).getId()] = clip;
}

ClipId ActiveClips::resolve(const MidiSequence& sequence, int trackIndex, int playheadTick)
{
    const auto& track = sequence.getTrack(trackIndex);
    if (const auto it = remembered.find(track.getId()); it != remembered.end() && track.indexOfClip(it->second) >= 0)
        return it->second;

    const MidiClip* nearest = nullptr;
    auto best = std::numeric_limits<std::int64_t>::max();
    for (const auto& clip : track.getClips())
        if (const auto distance = distanceTo(clip, playheadTick); distance < best)
        {
            nearest = &clip;
            best = distance;
        }
    if (nearest == nullptr)
    {
        remembered.erase(track.getId());
        return {};
    }
    remembered[track.getId()] = nearest->getId();
    return nearest->getId();
}
