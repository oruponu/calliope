#pragma once

#include "ui/tracklist/TrackRowSelection.h"

struct PendingDoubleClick
{
    int row = 0;
    TrackRowSelection selectionBeforePress;
    bool commandDown = false;
    bool shiftDown = false;
};
