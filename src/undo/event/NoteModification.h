#pragma once

#include "model/clip/ClipId.h"
#include "model/event/MidiNote.h"

struct NoteModification
{
    ClipId clip;
    int noteIndex;
    MidiNote before; // content ticks
    MidiNote after;  // content ticks
};
