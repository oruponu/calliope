#include "ui/tracklist/TrackRowSelection.h"
#include <algorithm>

TrackRowPress pressTrackRow(const TrackRowSelection& current, int row, bool commandDown, bool shiftDown)
{
    TrackRowPress press{current, false};
    auto& selection = press.selection;

    if (commandDown)
    {
        if (selection.selected.contains(row))
        {
            if (selection.selected.size() > 1)
            {
                selection.selected.erase(row);
                const int remaining = *selection.selected.rbegin();
                if (selection.active == row)
                    selection.active = remaining;
                if (selection.anchor == row)
                    selection.anchor = remaining;
            }
        }
        else
        {
            selection.selected.insert(row);
            selection.active = row;
            selection.anchor = row;
        }
    }
    else if (shiftDown)
    {
        selection.selected.clear();
        const int lo = std::min(selection.anchor, row);
        const int hi = std::max(selection.anchor, row);
        for (int i = lo; i <= hi; ++i)
            selection.selected.insert(i);
        selection.active = row;
    }
    else if (selection.selected.contains(row) && selection.selected.size() > 1)
    {
        press.selectAloneOnRelease = true;
    }
    else
    {
        selection = {{row}, row, row};
    }
    return press;
}

TrackRowSelection doubleClickTrackRow(const TrackRowSelection& beforeFirstPress, int row, bool commandDown,
                                      bool shiftDown)
{
    const auto pressed = pressTrackRow(beforeFirstPress, row, commandDown, shiftDown).selection;
    if (pressed.selected.contains(row))
        return {pressed.selected, row, row};
    return {{row}, row, row};
}

TrackRowSelection addTrackRow(const TrackRowSelection& current, int row)
{
    auto selected = current.selected;
    selected.insert(row);
    return {selected, row, row};
}

TrackRowSelection doubleClickClipTrackRow(const TrackRowSelection& beforeFirstPress, int row, bool commandDown,
                                          bool shiftDown)
{
    if (commandDown)
        return addTrackRow(beforeFirstPress, row);
    return doubleClickTrackRow(beforeFirstPress, row, false, shiftDown);
}
