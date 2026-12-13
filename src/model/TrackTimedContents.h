#pragma once

#include "model/clip/MidiClip.h"
#include "model/event/MetaEvent.h"
#include "model/event/SysExEvent.h"
#include "model/track/TrackId.h"
#include <vector>

struct TrackTimedContents
{
    TrackId track{};
    // In track order. A clip with an empty id is new and gets a fresh id when set.
    std::vector<MidiClip> clips;
    std::vector<SysExEvent> sysExEvents;
    std::vector<MetaEvent> metaEvents;

    bool operator==(const TrackTimedContents&) const = default;
};
