#pragma once

#include "edit/event/NoteRef.h"
#include "engine/recording/Take.h"
#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include "model/clip/MidiClip.h"
#include "model/controller/ControllerPointConversion.h"
#include "model/track/TrackId.h"
#include <algorithm>
#include <juce_data_structures/juce_data_structures.h>
#include <limits>
#include <map>
#include <optional>
#include <ranges>
#include <utility>
#include <vector>

// Puts each track's recorded notes and events in a new clip of its own, which may overlap the track's other clips.
class RecordTakeAction : public juce::UndoableAction
{
public:
    RecordTakeAction(MidiSequence* seq, Take recorded) : sequence(seq), take(std::move(recorded))
    {
        for (auto& [id, track] : take)
            std::ranges::stable_sort(track.events, {}, &MidiEvent::tick);
    }

    bool perform() override
    {
        MidiSequence::ChangeBatch batch(*sequence);
        if (!performed)
        {
            performed = true;
            for (const auto& [id, recorded] : take)
            {
                const int trackIndex = sequence->indexOf(id);
                if (trackIndex < 0 || recorded.empty())
                    continue;
                const ClipId clip = sequence->addClip(trackIndex, clipFor(recorded));
                placements.push_back({id, clip, std::nullopt});
            }
            return true;
        }
        for (auto& placement : placements)
        {
            const int trackIndex = sequence->indexOf(placement.track);
            if (trackIndex >= 0 && placement.removed.has_value())
                sequence->insertClip(trackIndex, *placement.removed);
            placement.removed.reset();
        }
        return true;
    }

    bool undo() override
    {
        MidiSequence::ChangeBatch batch(*sequence);
        for (auto& placement : placements | std::views::reverse)
            if (sequence->locate(placement.clip).has_value())
                placement.removed = sequence->removeClip(placement.clip);
        return true;
    }

    int getSizeInUnits() override
    {
        int units = 0;
        for (const auto& [id, recorded] : take)
            units += static_cast<int>(recorded.notes.size() + recorded.events.size());
        return std::max(1, units);
    }

    // After perform: where each recorded note id was added.
    std::map<int, NoteRef> getCommittedNotes() const
    {
        std::map<int, NoteRef> committed;
        for (const auto& placement : placements)
        {
            const int trackIndex = sequence->indexOf(placement.track);
            const auto& ids = take.at(placement.track).noteIds;
            for (int i = 0; i < static_cast<int>(ids.size()); ++i)
                committed[ids[static_cast<size_t>(i)]] = {trackIndex, placement.clip, i};
        }
        return committed;
    }

    // After perform: the clip each recording track got.
    std::map<TrackId, ClipId> getAddedClips() const
    {
        std::map<TrackId, ClipId> added;
        for (const auto& placement : placements)
            added[placement.track] = placement.clip;
        return added;
    }

private:
    struct Placement
    {
        TrackId track{};
        ClipId clip{};
        // Between undo and redo.
        std::optional<MidiClip> removed;
    };

    // Starts at the bar of the first recorded tick; adding it grows it to the bar after the last.
    MidiClip clipFor(const TakeTrack& recorded) const
    {
        int first = std::numeric_limits<int>::max();
        for (const auto& note : recorded.notes)
            first = std::min(first, note.startTick);
        for (const auto& event : recorded.events)
            first = std::min(first, event.tick);
        const auto& timeline = sequence->getTimeline();
        const int start = timeline.barStartToTick(timeline.tickToBarBeatTick(std::max(first, 0)).bar);

        ClipContent content{recorded.notes, convertStepsToPoints(recorded.events)};
        for (auto& note : content.notes)
            note.startTick -= start;
        for (auto& event : content.events)
            event.tick -= start;
        return MidiClip{start, 0, 0, std::move(content)};
    }

    MidiSequence* sequence;
    Take take;
    bool performed = false;
    std::vector<Placement> placements;
};
