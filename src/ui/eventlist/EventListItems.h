#pragma once

#include "edit/event/NoteRef.h"
#include "engine/recording/RecordingLayer.h"
#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include "model/controller/ControllerKind.h"
#include "ui/drag/NoteDragPreview.h"
#include <cstdint>
#include <optional>
#include <set>
#include <vector>

struct EventListItem
{
    enum Kind
    {
        Meta,
        SysEx,
        Note,
        ControlChange,
        ProgramChange,
        PitchBend,
        ChannelPressure,
        KeyPressure
    };

    Kind kind = Note;
    int tick = 0;
    int trackIndex = 0;
    // The clip a sequence note or channel event is in; empty for other rows.
    ClipId clip{};
    // The note or channel event index in its clip, the meta or SysEx event index on the track, or the recorded note
    // id for a recorded note.
    int sourceIndex = 0;
    int noteNumber = 0;
    int duration = 0;
    int velocity = 0;
    // The first MIDI data byte, or the meta event type.
    int data1 = 0;
    int data2 = 0;
    std::vector<std::uint8_t> metaData;
    std::vector<std::uint8_t> sysExData;
    bool isRecording = false;
    // The note being drawn, not yet in the sequence; it has no note ref.
    bool isDraft = false;
};

namespace EventListItems
{
// The active track's clips' shown notes and events with its SysEx and meta events, then the recording layer's notes
// and events for the track, by tick, then kind, then clip order. Held notes are left out. Whether a note or event
// shows is decided by where the sequence holds it, so a note dragged past its clip's end stays listed. A note the
// preview changes is listed as the preview shows it, and the preview's draft note is added when it is on the track.
// When the preview drags the track's points, its events are listed in place of the active clip's.
std::vector<EventListItem> build(const MidiSequence& sequence, int activeTrack, ClipId activeClip,
                                 const RecordingLayer* layer, const NoteDragPreview& preview = {});
// The grabbed point's row while dragging points, or the first dragged row when that is not listed; the draft row while
// drawing; otherwise the focus note's row.
std::optional<int> focusRow(const std::vector<EventListItem>& items, const NoteDragPreview& preview, ClipId activeClip);
NoteRef noteRefOf(const EventListItem& item);
// The first row at the tick when one is there, otherwise the last row before it, or the first row; -1 for no rows.
int playheadRow(const std::vector<EventListItem>& items, double tick);
// Whether b is the event row a was before a rebuild. Event indices shift when events are added or removed, so the
// values decide, not the index.
bool isSameEvent(const EventListItem& a, const EventListItem& b);
// The rows of after, in order, that hold what the selected rows of before held: a note by its ref, an event by its
// values and its place among the equal events.
std::vector<int> reselectedRows(const std::vector<EventListItem>& before, const std::vector<int>& selected,
                                const std::vector<EventListItem>& after);
// The rows, in order, of the clip's non-recorded channel events whose indices are given; while points are dragged,
// the indices are into the drag's events.
std::vector<int> eventRows(const std::vector<EventListItem>& items, ClipId clip, const std::set<int>& eventIndices);
// The rows, in order, of the points the preview drags, which are the active clip's; none when it drags no points.
std::vector<int> draggedRows(const std::vector<EventListItem>& items, const NoteDragPreview& preview,
                             ClipId activeClip);
// The row of a note in the sequence by its ref, or of an event in the sequence by its index.
std::optional<int> rowOf(const std::vector<EventListItem>& items, const EventListItem& item);
// The items with the item's row moved to the row, or to the end past the last row; the others keep their order.
// Unchanged when the item is not listed.
std::vector<EventListItem> withRowAt(std::vector<EventListItem> items, const EventListItem& item, int row);
// The controller of a control change or pitch bend row in the sequence; none for other rows and recorded ones.
std::optional<ControllerKind> controllerOf(const EventListItem& item);
// The event indices of the selected rows that hold the clicked row's controller in its clip.
std::set<int> sameControllerEvents(const std::vector<EventListItem>& items, const std::vector<int>& selectedRows,
                                   int clickedRow);
// The given rows that are the clip's or no clip's (meta, SysEx, recorded and draft rows), in order.
std::vector<int> rowsOfClip(const std::vector<EventListItem>& items, const std::vector<int>& rows, ClipId clip);
// The clip a selection goes to when the row was the last one touched: the row's clip, or the active clip for a row
// of no clip or no row.
ClipId clipOfRow(const std::vector<EventListItem>& items, int row, ClipId activeClip);
// Every row that is the clip's or no clip's, which Select All picks so that it does not switch the clip.
std::vector<int> allRowsOfClip(const std::vector<EventListItem>& items, ClipId clip);
} // namespace EventListItems
