#pragma once

#include "model/MidiSequence.h"
#include "model/SequenceContents.h"
#include "model/TimedContents.h"
#include "model/TrackTimedContents.h"
#include "model/clip/MidiClip.h"
#include "model/event/MidiEvent.h"
#include "model/event/MidiNote.h"
#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

namespace TimedContentsTest
{
inline SequenceContents toSequenceContents(const TimedContents& timed)
{
    SequenceContents contents;
    contents.timeline.setTicksPerQuarterNote(timed.ticksPerQuarterNote);
    contents.timeline.setTempoChanges(timed.tempoChanges);
    contents.timeline.setTimeSignatureChanges(timed.timeSignatureChanges);
    contents.keySignatureChanges = timed.keySignatureChanges;
    contents.chordChanges = timed.chordChanges;
    contents.metaEvents = timed.metaEvents;
    for (const auto& source : timed.tracks)
    {
        MidiTrack track;
        for (const auto& clip : source.clips)
            track.addClip(clip);
        for (const auto& sysEx : source.sysExEvents)
            track.addSysEx(sysEx);
        for (const auto& meta : source.metaEvents)
            track.addMetaEvent(meta);
        contents.tracks.push_back(std::move(track));
    }
    return contents;
}

inline MidiClip& firstClip(TrackTimedContents& track)
{
    if (track.clips.empty())
        track.clips.push_back(MidiClip{0, 0, 0, {}});
    return track.clips.front();
}

inline void setContent(TrackTimedContents& track, ClipContent content)
{
    auto& clip = firstClip(track);
    int end = clip.getEnd();
    for (const auto& note : content.notes)
        end = std::max(end, clip.toSongTick(note.endTick()));
    for (const auto& event : content.events)
        end = std::max(end, clip.toSongTick(event.tick) + 1);
    clip =
        clip.withContent(std::move(content)).withRange(clip.getStart(), end - clip.getStart(), clip.getContentOffset());
}

inline void setNotes(TrackTimedContents& track, std::vector<MidiNote> notes)
{
    setContent(track, {std::move(notes), firstClip(track).getContent().events});
}

inline void setEvents(TrackTimedContents& track, std::vector<MidiEvent> events)
{
    setContent(track, {firstClip(track).getContent().notes, std::move(events)});
}

inline std::vector<MidiClip> withIds(const std::vector<MidiClip>& clips)
{
    SequenceContents contents;
    MidiTrack track;
    for (std::size_t i = 0; i < clips.size(); ++i)
        track.addClip(MidiClip{});
    contents.tracks.push_back(std::move(track));
    MidiSequence sequence;
    sequence.replaceContents(std::move(contents));
    std::vector<MidiClip> identified;
    for (std::size_t i = 0; i < clips.size(); ++i)
        identified.push_back(sequence.getTrack(0)
                                 .getClips()[i]
                                 .withRange(clips[i].getStart(), clips[i].getLength(), clips[i].getContentOffset())
                                 .withContent(clips[i].getContent()));
    return identified;
}

inline std::vector<MidiNote> songNotesOf(const TrackTimedContents& track)
{
    std::vector<MidiNote> notes;
    for (const auto& clip : track.clips)
        for (const auto& note : clip.getContent().notes)
            notes.push_back(clip.toSongNote(note));
    return notes;
}

inline std::vector<MidiEvent> songEventsOf(const TrackTimedContents& track)
{
    std::vector<MidiEvent> events;
    for (const auto& clip : track.clips)
        for (const auto& event : clip.songEvents())
            events.push_back(event);
    return events;
}
} // namespace TimedContentsTest
