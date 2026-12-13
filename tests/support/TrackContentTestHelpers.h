#pragma once

#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include "model/clip/MidiClip.h"
#include "model/event/MidiEvent.h"
#include "model/event/MidiNote.h"
#include "model/track/MidiTrack.h"
#include "support/OnlyClip.h"
#include <utility>
#include <vector>

namespace TrackContentTest
{
inline MidiTrack trackWith(std::vector<MidiNote> notes, std::vector<MidiEvent> events = {})
{
    MidiTrack track;
    track.addClip(MidiClip{0, 0, 0, {std::move(notes), std::move(events)}});
    return track;
}

inline MidiTrack trackWithEmptyClip()
{
    return trackWith({});
}

inline ClipId clipOf(const MidiSequence& sequence, int trackIndex)
{
    return onlyClip(sequence.getTrack(trackIndex)).getId();
}

inline const std::vector<MidiNote>& notesOf(const MidiTrack& track)
{
    return onlyClip(track).getContent().notes;
}

inline const std::vector<MidiEvent>& eventsOf(const MidiTrack& track)
{
    return onlyClip(track).getContent().events;
}
} // namespace TrackContentTest
