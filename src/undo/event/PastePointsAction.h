#pragma once

#include "edit/clip/ClipPlacement.h"
#include "edit/controller/ControllerPointEditResult.h"
#include "edit/controller/ControllerPointEdits.h"
#include "edit/controller/CopiedControllerPoints.h"
#include "edit/controller/ProgramChangeEdits.h"
#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include "model/event/MidiEvent.h"
#include "model/track/TrackId.h"
#include "undo/event/ClipChangeRecord.h"
#include "undo/event/PlacedPoints.h"
#include <juce_data_structures/juce_data_structures.h>
#include <map>
#include <utility>
#include <vector>

// Pastes the points tick by tick, each tick in the clip that ClipPlacement::place gives once the ticks before it are
// in. In each clip they replace the points of their kind from the first pasted there to the last.
class PastePointsAction : public juce::UndoableAction
{
public:
    // atTick is the song tick of the first point.
    PastePointsAction(MidiSequence* seq, TrackId trackId, ClipId activeClip, CopiedControllerPoints copied, int atTick)
        : sequence(seq), track(trackId), active(activeClip), copied(std::move(copied)), atTick(atTick)
    {
    }

    bool perform() override
    {
        if (performed)
            return record.redo(*sequence);
        const int trackIndex = sequence->indexOf(track);
        if (trackIndex < 0)
            return false;

        MidiSequence::ChangeBatch batch(*sequence);
        std::map<ClipId, Target> targets;
        const auto& points = copied.points;
        for (size_t first = 0; first < points.size();)
        {
            const int tick = atTick + points[first].tick;
            const ClipId clip = record.open(*sequence, trackIndex,
                                            ClipPlacement::place(sequence->getTrack(trackIndex).getClips(), active,
                                                                 tick, tick, sequence->getTimeline()));
            placed.landed.push_back(clip);
            auto& target = targets.try_emplace(clip, Target{sequence->getClip(clip).songEvents(), {}}).first->second;
            for (; first < points.size() && atTick + points[first].tick == tick; ++first)
                target.points.push_back(points[first]);
            // The next tick is placed against the clip as these points extend it.
            const auto& range = sequence->getClip(clip);
            if (tick < range.getStart() || tick >= range.getEnd())
                sequence->setEvents(clip, pasted(target).events);
        }
        for (const auto& [clip, target] : targets)
        {
            auto result = pasted(target);
            sequence->setEvents(clip, std::move(result.events));
            placed.selected[clip] = std::move(result.selected);
        }
        record.finish(*sequence);
        performed = true;
        return true;
    }

    bool undo() override { return record.undo(*sequence); }

    int getSizeInUnits() override { return static_cast<int>(copied.points.size()); }

    // Valid after the first perform.
    const PlacedPoints& getPlaced() const { return placed; }

private:
    struct Target
    {
        std::vector<MidiEvent> before;
        std::vector<CopiedControllerPoint> points;
    };

    ControllerPointEditResult pasted(const Target& target) const
    {
        return copied.kind.type == MidiEvent::Type::ProgramChange
                   ? ProgramChangeEdits::paste(target.before, target.points, atTick)
                   : ControllerPointEdits::paste(target.before, copied.kind, target.points, atTick);
    }

    MidiSequence* sequence;
    TrackId track;
    ClipId active;
    CopiedControllerPoints copied;
    int atTick;
    ClipChangeRecord record;
    PlacedPoints placed;
    bool performed = false;
};
