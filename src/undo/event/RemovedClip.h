#pragma once

#include "model/clip/MidiClip.h"
#include "model/track/TrackId.h"

struct RemovedClip
{
    TrackId track;
    MidiClip clip;
};
