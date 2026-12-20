#pragma once

#include "edit/clip/ClipPlacement.h"
#include "edit/controller/ChannelEventEdits.h"
#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include "undo/event/ClipChangeRecord.h"
#include <algorithm>
#include <juce_data_structures/juce_data_structures.h>

// Moves one channel event alone, as ChannelEventEdits::moveTo does, to the clip that ClipPlacement::placeMoved gives.
class MoveEventAction : public juce::UndoableAction
{
public:
    // The index is into the clip's events and the tick is a song tick.
    MoveEventAction(MidiSequence* seq, ClipId clipId, int eventIndex, int toTick)
        : sequence(seq), clip(clipId), index(eventIndex), tick(std::max(0, toTick))
    {
    }

    bool perform() override
    {
        if (performed)
            return record.redo(*sequence);
        const auto location = sequence->locate(clip);
        if (!location)
            return false;
        const auto events = sequence->getClip(clip).songEvents();
        auto event = ChannelEventEdits::asStep(events, index);
        if (!event)
            return false;
        event->tick = tick;

        MidiSequence::ChangeBatch batch(*sequence);
        record.willChange(*sequence, clip);
        movedClip = record.open(*sequence, location->trackIndex,
                                ClipPlacement::placeMoved(sequence->getTrack(location->trackIndex).getClips(), clip,
                                                          tick, tick, sequence->getTimeline()));
        if (movedClip != clip)
            sequence->setEvents(clip, ChannelEventEdits::remove(events, index));
        const auto result = movedClip == clip
                                ? ChannelEventEdits::moveTo(events, index, tick)
                                : ChannelEventEdits::insert(sequence->getClip(movedClip).songEvents(), *event);
        sequence->setEvents(movedClip, result.events);
        movedIndex = *result.selected.begin();
        record.finish(*sequence);
        performed = true;
        return true;
    }

    bool undo() override { return record.undo(*sequence); }

    int getSizeInUnits() override { return 1; }

    // Where the event went. Valid after the first perform.
    ClipId getClip() const { return movedClip; }
    int getIndex() const { return movedIndex; }

private:
    MidiSequence* sequence;
    ClipId clip;
    int index;
    int tick;
    ClipChangeRecord record;
    ClipId movedClip{};
    int movedIndex = -1;
    bool performed = false;
};
