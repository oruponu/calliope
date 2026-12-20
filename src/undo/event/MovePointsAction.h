#pragma once

#include "edit/clip/ClipPlacement.h"
#include "edit/controller/ControllerPointEditResult.h"
#include "edit/controller/ControllerPointEdits.h"
#include "edit/controller/ProgramChangeEdits.h"
#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include "model/controller/ControllerKind.h"
#include "model/event/MidiEvent.h"
#include "undo/event/ClipChangeRecord.h"
#include "undo/event/PlacedPoints.h"
#include <algorithm>
#include <iterator>
#include <juce_data_structures/juce_data_structures.h>
#include <map>
#include <set>
#include <utility>
#include <vector>

using PlacementRule = decltype(&ClipPlacement::place);

// Replaces a clip's events with an edit that moved points of one kind. The points on each selected tick outside the
// clip go, in time order, in the clip that the rule gives once the ticks before it are in, where they replace the
// points of their kind on that tick.
class MovePointsAction : public juce::UndoableAction
{
public:
    // The edit's events are the source clip's, in song ticks and tick order, and selected holds the moved points.
    MovePointsAction(MidiSequence* seq, ClipId source, ControllerKind kind, ControllerPointEditResult edit,
                     PlacementRule rule)
        : sequence(seq), source(source), kind(kind), edit(std::move(edit)), rule(rule)
    {
    }

    bool perform() override
    {
        if (performed)
            return record.redo(*sequence);
        const auto location = sequence->locate(source);
        if (!location)
            return false;

        MidiSequence::ChangeBatch batch(*sequence);
        record.willChange(*sequence, source);
        const auto inside = [this](ClipId clip, int tick)
        {
            const auto& range = sequence->getClip(clip);
            return tick >= range.getStart() && tick < range.getEnd();
        };

        std::map<int, std::set<int>> outside;
        std::set<int> ticks;
        for (const int index : edit.selected)
        {
            const int tick = edit.events[static_cast<size_t>(index)].tick;
            if (ticks.insert(tick).second && !inside(source, tick))
                outside[tick] = pointsOn(tick);
        }
        // The points still to be placed, and those that went elsewhere; the source must not grow for either.
        std::set<int> away;
        for (const auto& [tick, indices] : outside)
            away.insert(indices.begin(), indices.end());
        sequence->setEvents(source, eventsWithout(away));

        std::map<ClipId, std::vector<MidiEvent>> targets;
        for (const int tick : ticks)
        {
            const auto group = outside.find(tick);
            if (group == outside.end())
            {
                placed.landed.push_back(source);
                continue;
            }
            const ClipId clip = record.open(
                *sequence, location->trackIndex,
                rule(sequence->getTrack(location->trackIndex).getClips(), source, tick, tick, sequence->getTimeline()));
            placed.landed.push_back(clip);
            if (clip == source)
            {
                for (const int index : group->second)
                    away.erase(index);
                if (!inside(source, tick))
                    sequence->setEvents(source, eventsWithout(away));
                continue;
            }
            auto& events = targets.try_emplace(clip, sequence->getClip(clip).songEvents()).first->second;
            auto result = pasted(events, group->second, tick);
            events = std::move(result.events);
            // Only events on this tick changed, and the points placed before are on earlier ones.
            placed.selected[clip].merge(result.selected);
            if (!inside(clip, tick))
                sequence->setEvents(clip, events);
        }

        sequence->setEvents(source, eventsWithout(away));
        for (auto& [clip, events] : targets)
            sequence->setEvents(clip, std::move(events));
        for (const int index : edit.selected)
            if (!away.contains(index))
                placed.selected[source].insert(index -
                                               static_cast<int>(std::distance(away.begin(), away.lower_bound(index))));
        record.finish(*sequence);
        performed = true;
        return true;
    }

    bool undo() override { return record.undo(*sequence); }

    int getSizeInUnits() override { return 1; }

    // Valid after the first perform.
    const PlacedPoints& getPlaced() const { return placed; }

private:
    bool isProgramChange() const { return kind.type == MidiEvent::Type::ProgramChange; }

    // With the bank selects of a program change, which go where it goes.
    std::set<int> pointsOn(int tick) const
    {
        std::set<int> indices;
        for (int i = 0; i < static_cast<int>(edit.events.size()); ++i)
            if (const auto& event = edit.events[static_cast<size_t>(i)]; event.tick == tick && kind.matches(event))
                indices.insert(i);
        return isProgramChange() ? ProgramChangeEdits::withBankSelects(edit.events, indices) : indices;
    }

    std::vector<MidiEvent> eventsWithout(const std::set<int>& left) const
    {
        std::vector<MidiEvent> events;
        for (int i = 0; i < static_cast<int>(edit.events.size()); ++i)
            if (!left.contains(i))
                events.push_back(edit.events[static_cast<size_t>(i)]);
        return events;
    }

    ControllerPointEditResult pasted(const std::vector<MidiEvent>& into, const std::set<int>& indices, int tick) const
    {
        if (isProgramChange())
            return ProgramChangeEdits::paste(into, ProgramChangeEdits::copy(edit.events, indices).points, tick);
        return ControllerPointEdits::paste(into, kind, ControllerPointEdits::copy(edit.events, kind, indices).points,
                                           tick);
    }

    MidiSequence* sequence;
    ClipId source;
    ControllerKind kind;
    ControllerPointEditResult edit;
    PlacementRule rule;
    ClipChangeRecord record;
    PlacedPoints placed;
    bool performed = false;
};
