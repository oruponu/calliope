#pragma once

#include "edit/controller/ControllerPointEditResult.h"
#include "model/event/MidiEvent.h"
#include <optional>
#include <vector>

namespace ChannelEventEdits
{
// Moves one event of a track's event list in tick order, as the event list moves it: the event alone, after the events
// already on the tick, with no points passed over deleted. Hold points are made again around the move. The moved event
// is selected in the result; a hold point or an index out of range leaves the events as they are with nothing
// selected.
ControllerPointEditResult moveTo(const std::vector<MidiEvent>& before, int index, int tick);
// The event as remove takes it out and insert takes it: without the line a hold point before it gave it. None for a
// hold point or an index out of range.
std::optional<MidiEvent> asStep(const std::vector<MidiEvent>& events, int index);
// The events without one of them, hold points made again; a hold point or an index out of range leaves them as they
// are.
std::vector<MidiEvent> remove(const std::vector<MidiEvent>& before, int index);
// Adds the event after the others on its tick, hold points made again, and selects it in the result.
ControllerPointEditResult insert(const std::vector<MidiEvent>& before, const MidiEvent& event);
// Sets the value of one event: data2 for a control change or a key pressure, data1 for the others, with a pitch bend's
// as its 14-bit value. Hold points are made again around it, and it is selected in the result as moveTo selects; a
// value that would make it a hold point is not set.
ControllerPointEditResult setValue(const std::vector<MidiEvent>& before, int index, int value);
// Sets the controller number of one control change, which moves it to that controller's points. Hold points are made
// again around it, and it is selected in the result as moveTo selects; another kind of event, or a number that would
// make it a hold point, leaves the events as they are with nothing selected.
ControllerPointEditResult setControllerNumber(const std::vector<MidiEvent>& before, int index, int number);
// Sets the note number of one key pressure, selected in the result as moveTo selects; another kind of event leaves the
// events as they are with nothing selected.
ControllerPointEditResult setNoteNumber(const std::vector<MidiEvent>& before, int index, int number);
} // namespace ChannelEventEdits
