#include "edit/event/NoteLegato.h"
#include <algorithm>
#include <limits>
#include <map>
#include <optional>

namespace
{
std::optional<int> firstAfter(const std::vector<int>& sortedStarts, int tick)
{
    const auto it = std::upper_bound(sortedStarts.begin(), sortedStarts.end(), tick);
    if (it == sortedStarts.end())
        return std::nullopt;
    return *it;
}
} // namespace

std::vector<NoteEdit> NoteLegato::edits(const std::vector<std::pair<NoteRef, MidiNote>>& selected,
                                        const std::vector<std::pair<NoteRef, MidiNote>>& trackNotes, LegatoMode mode,
                                        int overlap)
{
    std::map<int, std::vector<int>> trackStarts;
    std::map<std::pair<int, int>, std::vector<int>> pitchStarts;
    for (const auto& [ref, note] : trackNotes)
    {
        trackStarts[ref.trackIndex].push_back(note.startTick);
        pitchStarts[{ref.trackIndex, note.noteNumber}].push_back(note.startTick);
    }
    for (auto& [track, starts] : trackStarts)
        std::ranges::sort(starts);
    for (auto& [key, starts] : pitchStarts)
        std::ranges::sort(starts);

    std::vector<NoteEdit> result;
    for (const auto& [ref, note] : selected)
    {
        const auto nextStart = firstAfter(trackStarts[ref.trackIndex], note.startTick);
        if (!nextStart)
            continue;

        long long end = static_cast<long long>(*nextStart) + overlap;
        const auto samePitchStart = firstAfter(pitchStarts[{ref.trackIndex, note.noteNumber}], note.startTick);
        if (overlap > 0 && samePitchStart)
            end = std::min(end, static_cast<long long>(*samePitchStart));

        end = std::clamp(end, static_cast<long long>(note.startTick) + 1,
                         static_cast<long long>(std::numeric_limits<int>::max()));
        const long long currentEnd = static_cast<long long>(note.startTick) + note.duration;
        const bool changes = mode == LegatoMode::Legato        ? end > currentEnd
                             : mode == LegatoMode::FixOverlaps ? end < currentEnd
                                                               : end != currentEnd;
        if (changes)
            result.push_back({ref, {.endTick = static_cast<int>(end)}});
    }

    return result;
}
