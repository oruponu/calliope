#include "model/track/MidiTrack.h"
#include <algorithm>
#include <iterator>
#include <utility>

MidiTrack::MidiTrack(TrackId provisionalId) : id(provisionalId) {}

TrackId MidiTrack::getId() const
{
    return id;
}

const std::vector<MidiClip>& MidiTrack::getClips() const
{
    return clips;
}

void MidiTrack::addClip(MidiClip clip)
{
    clips.push_back(std::move(clip));
}

int MidiTrack::indexOfClip(ClipId clipId) const
{
    const auto it = std::ranges::find(clips, clipId, &MidiClip::getId);
    return it == clips.end() ? -1 : static_cast<int>(std::distance(clips.begin(), it));
}

void MidiTrack::addSysEx(const SysExEvent& sysEx)
{
    sysExEvents.push_back(sysEx);
}

const std::vector<SysExEvent>& MidiTrack::getSysExEvents() const
{
    return sysExEvents;
}

void MidiTrack::addMetaEvent(const MetaEvent& event)
{
    metaEvents.push_back(event);
}

const std::vector<MetaEvent>& MidiTrack::getMetaEvents() const
{
    return metaEvents;
}

bool MidiTrack::isMuted() const
{
    return muted;
}
void MidiTrack::setMuted(bool m)
{
    muted = m;
}

bool MidiTrack::isSolo() const
{
    return solo;
}
void MidiTrack::setSolo(bool s)
{
    solo = s;
}

const std::string& MidiTrack::getName() const
{
    return name;
}

void MidiTrack::setName(const std::string& n)
{
    name = n;
}

int MidiTrack::getChannel() const
{
    return channel;
}

void MidiTrack::setChannel(int c)
{
    channel = c;
}

MidiTrack::OutputDestination MidiTrack::getOutputDestination() const
{
    return outputDestination;
}

void MidiTrack::setOutputDestination(OutputDestination dest)
{
    outputDestination = dest;
}

const std::optional<TrackId>& MidiTrack::getRouteTarget() const
{
    return routeTarget;
}

void MidiTrack::setRouteTarget(std::optional<TrackId> target)
{
    routeTarget = target;
}

const std::shared_ptr<const PluginAssignment>& MidiTrack::getPluginAssignment() const
{
    return pluginAssignment;
}

void MidiTrack::setPluginAssignment(std::shared_ptr<const PluginAssignment> assignment)
{
    pluginAssignment = std::move(assignment);
}
