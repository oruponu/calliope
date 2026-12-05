#include "ui/arrangement/LaneOverview.h"
#include <algorithm>

std::optional<PitchRange> pitchRange(const std::vector<MidiNote>& notes)
{
    if (notes.empty())
        return std::nullopt;
    PitchRange range{notes.front().noteNumber, notes.front().noteNumber};
    for (const auto& note : notes)
    {
        range.lowest = std::min(range.lowest, note.noteNumber);
        range.highest = std::max(range.highest, note.noteNumber);
    }
    return range;
}

std::optional<TickSpan> noteSpan(const std::vector<MidiNote>& notes)
{
    if (notes.empty())
        return std::nullopt;
    TickSpan span{notes.front().startTick, notes.front().endTick()};
    for (const auto& note : notes)
    {
        span.startTick = std::min(span.startTick, note.startTick);
        span.endTick = std::max(span.endTick, note.endTick());
    }
    return span;
}

float laneNoteCentreY(int noteNumber, PitchRange range, float rowHeight, float padding)
{
    if (range.lowest == range.highest)
        return rowHeight / 2.0f;
    const float fraction =
        static_cast<float>(range.highest - noteNumber) / static_cast<float>(range.highest - range.lowest);
    return padding + fraction * (rowHeight - 2.0f * padding);
}

float laneNoteThickness(PitchRange range, float rowHeight, float padding)
{
    const float perPitch = (rowHeight - 2.0f * padding) / static_cast<float>(range.highest - range.lowest + 1);
    return std::clamp(perPitch, 1.5f, 4.0f);
}
