#pragma once

#include <set>

struct TrackRowSelection
{
    std::set<int> selected;
    int active = 0;
    int anchor = 0;
    bool operator==(const TrackRowSelection&) const = default;
};

struct TrackRowPress
{
    TrackRowSelection selection;
    // A press on a row of a multiple selection selects that row alone on release, unless a drag starts.
    bool selectAloneOnRelease = false;
    bool operator==(const TrackRowPress&) const = default;
};

TrackRowPress pressTrackRow(const TrackRowSelection& current, int row, bool commandDown, bool shiftDown);

TrackRowSelection doubleClickTrackRow(const TrackRowSelection& beforeFirstPress, int row, bool commandDown,
                                      bool shiftDown);
