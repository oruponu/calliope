#pragma once

#include "edit/event/NoteRef.h"
#include "engine/recording/RecordingLayer.h"
#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include <optional>
#include <utility>
#include <vector>

// Reads the notes the editors work on: a clip's notes in the sequence and, while recording, the recording layer's
// notes for the clip's track. A held note ends at the playhead.
class EditableNotes
{
public:
    EditableNotes(const MidiSequence& sequence, const RecordingLayer* layer, int playheadTick);

    std::optional<MidiNote> find(const NoteRef& ref) const;
    // A recorded note whose key is still down.
    bool isHeld(const NoteRef& ref) const;
    // The clip's notes in index order, then the track's recorded notes in take order, then its held notes. A clip
    // the track does not have, such as an empty id, gives only the recorded and held notes.
    std::vector<std::pair<NoteRef, MidiNote>> inClip(int trackIndex, ClipId clip) const;
    // By start tick, then note number, then ref.
    std::vector<NoteRef> inTimeOrder(int trackIndex, ClipId clip) const;

private:
    const MidiSequence& sequence;
    const RecordingLayer* layer;
    int playheadTick;
};
