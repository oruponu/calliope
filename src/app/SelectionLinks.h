#pragma once

#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

class ArrangementPanel;
class EventListComponent;
class PianoRollPanel;

// Keeps the selected tracks, notes and controller points in step across the arrangement, the piano roll panel and the
// event list, and passes on the note drag previews.
class SelectionLinks
{
public:
    // trackSelectionChanged: called last when the arrangement's track list's selection changes.
    SelectionLinks(PianoRollPanel& pianoRollPanel, EventListComponent& eventList, ArrangementPanel& arrangementPanel,
                   std::function<void()> trackSelectionChanged);

private:
    PianoRollPanel& pianoRollPanel;
    EventListComponent& eventList;
    ArrangementPanel& arrangementPanel;
    std::function<void()> trackSelectionChanged;
    bool updatingFromEventList = false;

    JUCE_DECLARE_NON_COPYABLE(SelectionLinks)
};
