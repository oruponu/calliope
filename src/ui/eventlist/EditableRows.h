#pragma once

#include "model/clip/ClipId.h"
#include "ui/eventlist/EditedCell.h"
#include "ui/eventlist/EventListItems.h"
#include <optional>
#include <vector>

namespace EditableRows
{
// Notes and channel events of the active clip in the sequence.
bool isEditable(const EventListItem& item, ClipId activeClip);
// Whether the row's event column can be edited: a note's or a key pressure's, for its note number, or a control
// change's, for its controller number.
bool isEventEditable(const EventListItem& item, ClipId activeClip);
// Whether the row's length can be edited: only a note's.
bool isLengthEditable(const EventListItem& item, ClipId activeClip);
// Whether the row's value can be edited: a note's velocity or a channel event's value.
bool isValueEditable(const EventListItem& item, ClipId activeClip);
// The editable cell after the cell (before it, when backwards), going through a row's position, event, length and
// value; none past the last one. Rows of every clip count, as their clip becomes active when Tab reaches them.
std::optional<EditedCell> next(const std::vector<EventListItem>& items, EditedCell cell, bool backwards);
} // namespace EditableRows
