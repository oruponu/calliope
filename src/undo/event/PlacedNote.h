#pragma once

#include "model/clip/ClipId.h"

struct PlacedNote
{
    ClipId clip;
    int noteIndex;

    bool operator==(const PlacedNote&) const = default;
};
