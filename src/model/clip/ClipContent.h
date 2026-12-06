#pragma once

#include "model/event/MidiEvent.h"
#include "model/event/MidiNote.h"
#include <vector>

struct ClipContent
{
    std::vector<MidiNote> notes;   // content ticks
    std::vector<MidiEvent> events; // content ticks; ramps as stored

    bool operator==(const ClipContent&) const = default;
};
