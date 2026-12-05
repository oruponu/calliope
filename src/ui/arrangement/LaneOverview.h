#pragma once

#include "model/event/MidiNote.h"
#include <optional>
#include <vector>

struct PitchRange
{
    int lowest;
    int highest;
    bool operator==(const PitchRange&) const = default;
};

struct TickSpan
{
    int startTick;
    int endTick;
    bool operator==(const TickSpan&) const = default;
};

std::optional<PitchRange> pitchRange(const std::vector<MidiNote>& notes);
std::optional<TickSpan> noteSpan(const std::vector<MidiNote>& notes);
// Vertical centre of the note within a row, measured from the row top.
float laneNoteCentreY(int noteNumber, PitchRange range, float rowHeight, float padding);
float laneNoteThickness(PitchRange range, float rowHeight, float padding);
