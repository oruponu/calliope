#pragma once

#include "model/clip/MidiClip.h"
#include "model/grid/GridDivision.h"
#include "ui/pianoroll/ControllerLaneComponent.h"
#include "ui/pianoroll/ControllerLaneViewport.h"
#include "ui/pianoroll/EditClipboard.h"
#include "ui/pianoroll/PianoRollComponent.h"
#include "ui/pianoroll/PianoRollToolBar.h"
#include "ui/pianoroll/PianoRollViewport.h"
#include "ui/widgets/Divider.h"
#include "ui/widgets/ZoomStrip.h"
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <set>

class PianoRollPanel : public juce::Component
{
public:
    PianoRollPanel(UndoHistory& historyRef, EditClipboard& clipboardRef, DisplayedTimeline& displayedTimelineRef,
                   juce::ApplicationCommandManager& commandManagerRef);

    void setSequence(MidiSequence* sequence);
    void setSelectedTracks(int activeIndex, const std::set<int>& selected);
    void setActiveClip(ClipId clip);
    void setPlayheadTick(double tick);
    void setLoopRegion(bool enabled, int startTick, int endTick);
    // Scrolls so that middle C sits in the vertical centre of the visible notes.
    void scrollToMiddleC();
    void scrollToPlayhead(int tick);
    // Scrolls to the tick only when it is outside the view.
    void scrollTickIntoView(int tick);
    // Scrolls so that the clip and its notes are in view, leaving each direction as it is while it already shows them.
    void scrollClipIntoView(const MidiClip& clip);
    void scrollToStart();
    GridDivision getGridDivision() const;

    void setActiveTool(PianoRollComponent::EditMode mode);
    void toggleSnap();
    bool isSnapEnabled() const;

    // Edit commands. The caller checks that the panel has the focus where the command needs it.
    bool canCutOrCopy() const;
    bool canPaste() const;
    bool canSelectAll() const;
    bool hasSelectedNotes() const;
    bool hasNotesInActiveClip() const;
    void cut();
    void deleteSelection();
    void copy();
    void paste(int tick);
    void selectAll();
    void nudgeSelectedNotesPitch(int semitones);
    void moveSelectionToAdjacentNote(int direction);
    std::vector<std::pair<NoteRef, MidiNote>> selectedEditableNotes() const;
    std::vector<std::pair<NoteRef, MidiNote>> editableNotesInActiveClip() const;
    void applyNoteEdits(const std::vector<NoteEdit>& edits, const juce::String& transactionName);
    void quantizeSelectedNotes();
    void clearSelections(); // Clears every selection in the piano roll and the controller lane, not just the notes.
    void scrollViewUp();
    void scrollViewDown();
    void scrollViewLeft();
    void scrollViewRight();
    void zoomInHorizontally();
    void zoomOutHorizontally();
    void zoomInVertically();
    void zoomOutVertically();
    void resetZoom();

    // The tool bar, the ruler and a little of the notes.
    int minimumHeight() const;
    // Whether focused is the piano roll, the controller lane or a part of the tool bar, or inside one. When it is,
    // remembers whether it is in the controller lane, for Select All.
    bool claimsFocus(const juce::Component* focused);

    // For the links between the panels and for the recording layer only. Edits go through the methods above.
    PianoRollComponent& getPianoRoll();
    ControllerLaneComponent& getControllerLane();

    std::function<void(GridDivision)> onGridDivisionChanged;
    std::function<void(bool)> onSnapChanged;

    void resized() override;
    std::unique_ptr<juce::ComponentTraverser> createKeyboardFocusTraverser() override;

private:
    void scrollNoteIntoView(int startTick, int noteNumber);
    void scrollViewVertically(int deltaY);
    void scrollViewHorizontally(int deltaX);
    void setHorizontalZoom(int newBeatWidth, int anchorXInViewport);
    void setVerticalZoom(int newNoteHeight, int anchorYInViewport);
    void zoomHorizontal(float factor, int anchorXInViewport);
    void zoomVertical(float factor, int anchorYInViewport);
    bool selectAllTakesControllerPoints() const;

    juce::ApplicationCommandManager& commandManager;
    PianoRollToolBar toolBar;
    // Shared by the piano roll and the controller lane, so one copy replaces the other's.
    EditClipboard& clipboard;
    PianoRollComponent pianoRoll;
    PianoRollViewport viewport;
    ControllerLaneComponent controllerLane;
    ControllerLaneViewport controllerLaneViewport;
    Divider controllerLaneDivider{Divider::Horizontal};
    ZoomStrip horizontalZoomStrip{ZoomStrip::Horizontal};
    ZoomStrip verticalZoomStrip{ZoomStrip::Vertical};
    int controllerLaneHeight = 120;
    int controllerLaneHeightOnDragStart = 120;
    bool syncingScroll = false;
    // Whether the controller lane, rather than the piano roll or the tool bar, took the focus last.
    bool controllerLaneFocused = false;

    static constexpr int dividerThickness = 5;
    static constexpr int zoomStripLength = 100;

    JUCE_DECLARE_NON_COPYABLE(PianoRollPanel)
};
