#include "model/MidiSequence.h"
#include "model/clip/ClipCoverage.h"
#include <algorithm>
#include <cassert>
#include <iterator>
#include <map>
#include <utility>

MidiSequence::ChangeBatch::ChangeBatch(MidiSequence& sequenceRef) : sequence(sequenceRef)
{
    ++sequence.batchDepth;
}

MidiSequence::ChangeBatch::~ChangeBatch()
{
    if (--sequence.batchDepth == 0)
        sequence.flushPendingNotifications();
}

void MidiSequence::addListener(Listener* listener)
{
    if (listener != nullptr && !std::ranges::contains(listeners, listener))
        listeners.push_back(listener);
}

void MidiSequence::removeListener(Listener* listener)
{
    listeners.erase(std::remove(listeners.begin(), listeners.end(), listener), listeners.end());
}

void MidiSequence::replaceContents(SequenceContents contents)
{
    // Issue ids from this sequence's counter so that ids are never reused across documents.
    std::map<TrackId, TrackId> renumbered;
    for (auto& track : contents.tracks)
    {
        const TrackId fresh{nextTrackId++};
        if (track.id != TrackId{})
        {
            assert(!renumbered.contains(track.id));
            renumbered[track.id] = fresh;
        }
        track.id = fresh;
    }
    for (auto& track : contents.tracks)
    {
        if (!track.routeTarget)
            continue;
        auto it = renumbered.find(*track.routeTarget);
        track.routeTarget = it != renumbered.end() ? std::optional<TrackId>{it->second} : std::nullopt;
    }

    tracks = std::move(contents.tracks);
    timeline = std::move(contents.timeline);
    // Measured after the timeline is in, so the lengths follow the new time signatures.
    for (auto& track : tracks)
        adoptClips(track);
    keySignatureChanges = std::move(contents.keySignatureChanges);
    chordChanges = std::move(contents.chordChanges);
    metaEvents = std::move(contents.metaEvents);
    notifySequenceReset();
}

const MidiTrack& MidiSequence::addTrack(MidiTrack track)
{
    return addTrackAt(getNumTracks(), std::move(track));
}

const MidiTrack& MidiSequence::addTrackAt(int index, MidiTrack track)
{
    track.id = TrackId{nextTrackId++};
    adoptClips(track);
    tracks.insert(tracks.begin() + index, std::move(track));
    notifyTrackStructureChanged();
    return tracks[index];
}

void MidiSequence::insertTrack(int index, const MidiTrack& track)
{
    assert(indexOf(track.getId()) < 0);
    tracks.insert(tracks.begin() + index, track);
    notifyTrackStructureChanged();
}

void MidiSequence::removeTrack(int index)
{
    tracks.erase(tracks.begin() + index);
    notifyTrackStructureChanged();
}

void MidiSequence::reorderTracks(const std::vector<int>& order)
{
    assert(order.size() == tracks.size());
    std::vector<MidiTrack> reordered;
    reordered.reserve(tracks.size());
    for (int index : order)
        reordered.push_back(std::move(tracks[index]));
    tracks = std::move(reordered);
    notifyTrackStructureChanged();
}

const MidiTrack& MidiSequence::getTrack(int index) const
{
    return tracks[index];
}

int MidiSequence::getNumTracks() const
{
    return static_cast<int>(tracks.size());
}

bool MidiSequence::isAnySolo() const
{
    return std::ranges::any_of(tracks, [](const MidiTrack& track) { return track.isSolo(); });
}

int MidiSequence::indexOf(TrackId id) const
{
    auto it = std::ranges::find(tracks, id, &MidiTrack::getId);
    return it == tracks.end() ? -1 : static_cast<int>(std::distance(tracks.begin(), it));
}

TrackId MidiSequence::resolveRouteTarget(int index) const
{
    const auto& track = tracks[index];
    if (const auto& target = track.getRouteTarget(); target && indexOf(*target) >= 0)
        return *target;
    return track.getId();
}

void MidiSequence::setTrackMuted(int index, bool muted)
{
    if (tracks[index].isMuted() == muted)
        return;
    tracks[index].setMuted(muted);
    notifyTracksChanged();
}

void MidiSequence::setTrackSolo(int index, bool solo)
{
    if (tracks[index].isSolo() == solo)
        return;
    tracks[index].setSolo(solo);
    notifyTracksChanged();
}

void MidiSequence::setTrackName(int index, const std::string& name)
{
    if (tracks[index].getName() == name)
        return;
    tracks[index].setName(name);
    notifyTracksChanged();
}

void MidiSequence::setTrackChannel(int index, int channel)
{
    if (tracks[index].getChannel() == channel)
        return;
    tracks[index].setChannel(channel);
    notifyTracksChanged();
}

void MidiSequence::setTrackOutputDestination(int index, MidiTrack::OutputDestination destination)
{
    if (tracks[index].getOutputDestination() == destination)
        return;
    tracks[index].setOutputDestination(destination);
    notifyTracksChanged();
}

void MidiSequence::setTrackRouteTarget(int index, std::optional<TrackId> target)
{
    if (tracks[index].getRouteTarget() == target)
        return;
    tracks[index].setRouteTarget(target);
    notifyTracksChanged();
}

void MidiSequence::setTrackPluginAssignment(int index, std::shared_ptr<const PluginAssignment> assignment)
{
    if (tracks[index].getPluginAssignment() == assignment)
        return;
    tracks[index].setPluginAssignment(std::move(assignment));
    notifyTracksChanged();
}

std::optional<MidiSequence::ClipLocation> MidiSequence::locate(ClipId id) const
{
    for (int t = 0; t < getNumTracks(); ++t)
        if (const int c = tracks[t].indexOfClip(id); c >= 0)
            return ClipLocation{t, c};
    return std::nullopt;
}

const MidiClip& MidiSequence::getClip(ClipId id) const
{
    const auto location = locate(id);
    assert(location.has_value());
    return tracks[location->trackIndex].clips[location->clipIndex];
}

// The edit receives the clip so that it can turn song ticks into content ticks before the range moves.
template <typename Edit> void MidiSequence::editClip(ClipId id, Edit edit)
{
    const auto location = locate(id);
    assert(location.has_value());
    auto& track = tracks[location->trackIndex];
    auto& clip = track.clips[location->clipIndex];
    edit(clip, clip.editContent());
    cover(clip, ClipCoverage::limitsFor(clip, track.clips));
    sortClips(track);
    notifyNotesChanged(location->trackIndex);
}

int MidiSequence::addNote(ClipId clip, const MidiNote& note)
{
    int index = -1;
    editClip(clip,
             [&](const MidiClip& c, ClipContent& content)
             {
                 content.notes.push_back(c.toContentNote(note));
                 index = static_cast<int>(content.notes.size()) - 1;
             });
    return index;
}

void MidiSequence::insertNote(ClipId clip, int noteIndex, const MidiNote& note)
{
    editClip(clip, [&](const MidiClip& c, ClipContent& content)
             { content.notes.insert(content.notes.begin() + noteIndex, c.toContentNote(note)); });
}

void MidiSequence::removeNote(ClipId clip, int noteIndex)
{
    editClip(clip,
             [&](const MidiClip&, ClipContent& content) { content.notes.erase(content.notes.begin() + noteIndex); });
}

void MidiSequence::setNote(ClipId clip, int noteIndex, const MidiNote& note)
{
    editClip(clip, [&](const MidiClip& c, ClipContent& content) { content.notes[noteIndex] = c.toContentNote(note); });
}

void MidiSequence::insertEvent(ClipId clip, int eventIndex, const MidiEvent& event)
{
    editClip(clip, [&](const MidiClip& c, ClipContent& content)
             { content.events.insert(content.events.begin() + eventIndex, c.toContentEvent(event)); });
}

void MidiSequence::removeEvent(ClipId clip, int eventIndex)
{
    editClip(clip,
             [&](const MidiClip&, ClipContent& content) { content.events.erase(content.events.begin() + eventIndex); });
}

void MidiSequence::setEvents(ClipId clip, std::vector<MidiEvent> events)
{
    editClip(clip, [&](const MidiClip& c, ClipContent& content) { content.events = c.toContentEvents(events); });
}

ClipId MidiSequence::addClip(int trackIndex, MidiClip clip)
{
    clip.id = ClipId{nextClipId++};
    cover(clip, {});
    const auto id = clip.id;
    auto& track = tracks[trackIndex];
    track.clips.push_back(std::move(clip));
    sortClips(track);
    notifyNotesChanged(trackIndex);
    return id;
}

void MidiSequence::insertClip(int trackIndex, const MidiClip& clip)
{
    assert(clip.id != ClipId{} && !locate(clip.id).has_value());
    auto& track = tracks[trackIndex];
    track.clips.push_back(clip);
    sortClips(track);
    notifyNotesChanged(trackIndex);
}

MidiClip MidiSequence::removeClip(ClipId id)
{
    const auto location = locate(id);
    assert(location.has_value());
    auto& clips = tracks[location->trackIndex].clips;
    auto removed = std::move(clips[location->clipIndex]);
    clips.erase(clips.begin() + location->clipIndex);
    notifyNotesChanged(location->trackIndex);
    return removed;
}

void MidiSequence::restoreClip(const MidiClip& clip)
{
    const auto location = locate(clip.id);
    assert(location.has_value());
    auto& track = tracks[location->trackIndex];
    track.clips[location->clipIndex] = clip;
    sortClips(track);
    notifyNotesChanged(location->trackIndex);
}

void MidiSequence::adoptClips(MidiTrack& track)
{
    for (auto& clip : track.clips)
        clip.id = ClipId{nextClipId++};
    coverClips(track);
}

void MidiSequence::coverClips(MidiTrack& track)
{
    for (auto& clip : track.clips)
        cover(clip, ClipCoverage::limitsFor(clip, track.clips));
    sortClips(track);
}

void MidiSequence::cover(MidiClip& clip, const ClipLimits& limits) const
{
    const auto range = ClipCoverage::covering(clip, timeline, limits);
    if (range.contentShift != 0)
    {
        auto& content = clip.editContent();
        for (auto& note : content.notes)
            note.startTick += range.contentShift;
        for (auto& event : content.events)
            event.tick += range.contentShift;
    }
    clip.start = range.start;
    clip.length = range.length;
    clip.contentOffset = range.contentOffset;
}

void MidiSequence::sortClips(MidiTrack& track)
{
    std::ranges::sort(track.clips, [](const MidiClip& a, const MidiClip& b)
                      { return std::pair{a.getStart(), a.getId()} < std::pair{b.getStart(), b.getId()}; });
}

const TimelineMap& MidiSequence::getTimeline() const
{
    return timeline;
}

void MidiSequence::setTempoChanges(std::vector<TempoChange> changes)
{
    timeline.setTempoChanges(std::move(changes));
    notifyTempoChanged();
}

void MidiSequence::setTimeSignatureChanges(std::vector<TimeSignatureChange> changes)
{
    timeline.setTimeSignatureChanges(std::move(changes));
    notifyTimelineMetadataChanged();
}

KeySignatureChange MidiSequence::getKeySignatureAt(int tick) const
{
    auto found = std::ranges::find_last_if(keySignatureChanges,
                                           [tick](const KeySignatureChange& ks) { return ks.tick <= tick; });
    return found.empty() ? KeySignatureChange{0, 0, false} : found.front();
}

const std::vector<KeySignatureChange>& MidiSequence::getKeySignatureChanges() const
{
    return keySignatureChanges;
}

void MidiSequence::setKeySignatureChanges(std::vector<KeySignatureChange> changes)
{
    keySignatureChanges = std::move(changes);
    notifyTimelineMetadataChanged();
}

const std::vector<ChordChange>& MidiSequence::getChordChanges() const
{
    return chordChanges;
}

void MidiSequence::setChordChanges(std::vector<ChordChange> changes)
{
    chordChanges = std::move(changes);
    notifyTimelineMetadataChanged();
}

const std::vector<MetaEvent>& MidiSequence::getMetaEvents() const
{
    return metaEvents;
}

TimedContents MidiSequence::getTimedContents() const
{
    TimedContents contents;
    contents.ticksPerQuarterNote = timeline.getTicksPerQuarterNote();
    contents.tempoChanges = timeline.getTempoChanges();
    contents.timeSignatureChanges = timeline.getTimeSignatureChanges();
    contents.keySignatureChanges = keySignatureChanges;
    contents.chordChanges = chordChanges;
    contents.metaEvents = metaEvents;
    contents.tracks.reserve(tracks.size());
    for (const auto& track : tracks)
        contents.tracks.push_back({track.id, track.clips, track.sysExEvents, track.metaEvents});
    return contents;
}

void MidiSequence::setTimedContents(const TimedContents& contents)
{
    replaceTimedContents(contents,
                         [this](MidiTrack& track, const std::vector<MidiClip>& clips)
                         {
                             const auto previous = std::exchange(track.clips, clips);
                             for (auto& clip : track.clips)
                             {
                                 // A clip cut short by a neighbour must not grow just because the neighbour moved.
                                 if (std::ranges::contains(previous, clip))
                                     continue;
                                 if (clip.id == ClipId{})
                                     clip.id = ClipId{nextClipId++};
                                 cover(clip, ClipCoverage::limitsFor(clip, track.clips));
                             }
                             sortClips(track);
                         });
}

void MidiSequence::restoreTimedContents(const TimedContents& contents)
{
    replaceTimedContents(contents, [](MidiTrack& track, const std::vector<MidiClip>& clips) { track.clips = clips; });
}

template <typename ReplaceClips>
void MidiSequence::replaceTimedContents(const TimedContents& contents, ReplaceClips replaceClips)
{
    ChangeBatch batch(*this);
    timeline.setTempoChanges(contents.tempoChanges);
    notifyTempoChanged();
    timeline.setTimeSignatureChanges(contents.timeSignatureChanges);
    keySignatureChanges = contents.keySignatureChanges;
    chordChanges = contents.chordChanges;
    metaEvents = contents.metaEvents;
    notifyTimelineMetadataChanged();
    for (const auto& source : contents.tracks)
    {
        const int index = indexOf(source.track);
        if (index < 0)
            continue;
        auto& track = tracks[index];
        replaceClips(track, source.clips);
        track.sysExEvents = source.sysExEvents;
        track.metaEvents = source.metaEvents;
        notifyNotesChanged(index);
    }
}

template <typename Callback> void MidiSequence::forEachListener(Callback callback)
{
    const auto snapshot = listeners;
    for (auto* l : snapshot)
        callback(*l);
}

void MidiSequence::notifyNotesChanged(int trackIndex)
{
    if (batchDepth > 0)
    {
        pending.noteTracks.insert(trackIndex);
        return;
    }
    forEachListener([trackIndex](Listener& l) { l.notesChanged(trackIndex); });
}

void MidiSequence::notifyTracksChanged()
{
    if (batchDepth > 0)
    {
        pending.tracks = true;
        return;
    }
    forEachListener([](Listener& l) { l.tracksChanged(); });
}

void MidiSequence::notifyTempoChanged()
{
    if (batchDepth > 0)
    {
        pending.tempo = true;
        return;
    }
    forEachListener([](Listener& l) { l.tempoChanged(); });
}

void MidiSequence::notifyTimelineMetadataChanged()
{
    if (batchDepth > 0)
    {
        pending.timelineMetadata = true;
        return;
    }
    forEachListener([](Listener& l) { l.timelineMetadataChanged(); });
}

void MidiSequence::notifySequenceReset()
{
    if (batchDepth > 0)
    {
        pending.reset = true;
        return;
    }
    forEachListener([](Listener& l) { l.sequenceReset(); });
}

void MidiSequence::notifyTrackStructureChanged()
{
    if (batchDepth > 0)
        pending.trackStructure = true;
    notifyTracksChanged();
}

void MidiSequence::flushPendingNotifications()
{
    const auto flushed = std::exchange(pending, {});
    if (flushed.reset)
    {
        notifySequenceReset();
        return;
    }

    if (flushed.tracks)
        notifyTracksChanged();
    if (!flushed.noteTracks.empty())
    {
        // A structural change inside the batch may have shifted the recorded track indices.
        const bool single = flushed.noteTracks.size() == 1 && !flushed.trackStructure;
        notifyNotesChanged(single ? *flushed.noteTracks.begin() : -1);
    }
    if (flushed.tempo)
        notifyTempoChanged();
    if (flushed.timelineMetadata)
        notifyTimelineMetadataChanged();
}
