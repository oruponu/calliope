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

// Adds the row to the selection and makes it the active row and the anchor.
TrackRowSelection addTrackRow(const TrackRowSelection& current, int row);

TrackRowSelection doubleClickTrackRow(const TrackRowSelection& beforeFirstPress, int row, bool commandDown,
                                      bool shiftDown);

// The track selection a double-click on a clip leaves: as doubleClickTrackRow, but a command double-click adds the
// row as a command press on a clip does.
TrackRowSelection doubleClickClipTrackRow(const TrackRowSelection& beforeFirstPress, int row, bool commandDown,
                                          bool shiftDown);
