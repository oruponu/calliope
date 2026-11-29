#pragma once

#include "engine/playback/PlaybackTrackContext.h"
#include "model/event/MidiEvent.h"
#include "model/event/MidiNote.h"
#include "model/event/SysExEvent.h"
#include <cstdint>
#include <variant>

struct RenderNoteOn
{
    MidiNote note;
};

struct RenderNoteOff
{
    MidiNote note;
};

struct RenderEvent
{
    // Counted from the start of the range.
    std::int64_t sample = 0;
    PlaybackTrackContext ctx;
    std::variant<RenderNoteOn, RenderNoteOff, MidiEvent, SysExEvent> message;
};
