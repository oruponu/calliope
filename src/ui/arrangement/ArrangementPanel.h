#pragma once

#include "edit/clip/ClipPlacement.h"
#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include "model/grid/GridDivision.h"
#include "ui/arrangement/ArrangementLanes.h"
#include "ui/arrangement/PendingDoubleClick.h"
#include "ui/pianoroll/DisplayedTimeline.h"
#include "ui/pianoroll/EditClipboard.h"
#include "ui/pianoroll/PianoRollViewport.h"
#include "ui/pianoroll/TimelineGeometry.h"
#include "ui/pianoroll/strips/TimelineStripStack.h"
#include "ui/tracklist/TrackListComponent.h"
#include "ui/widgets/Divider.h"
#include "ui/widgets/ZoomStrip.h"
#include "undo/UndoHistory.h"
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>
#include <optional>
#include <set>

class ArrangementPanel : public juce::Component, private MidiSequence::Listener
{
public:
    static constexpr int defaultBeatWidth = 20;
    static constexpr int minBeatWidth = 4;
    static constexpr int maxBeatWidth = 400;

    ArrangementPanel(UndoHistory& undoHistoryRef, EditClipboard& clipboardRef, DisplayedTimeline& displayedTimelineRef);
    ~ArrangementPanel() override;

    void setSequence(MidiSequence* seq);
    // Highlights the tracks in the lanes. The track list keeps its own selection.
    void setSelectedTracks(int activeIndex, const std::set<int>& selected);
    void setPlayheadTick(double tick);
    void setLoopRegion(bool enabled, int startTick, int endTick);
    void setActiveClip(ClipId clip);
    // Selects the clip alone, as a click on it would, without touching the track selection or the active clip.
    void selectOnlyClip(ClipId clip);
    void setGridDivision(GridDivision division);
    void setSnapEnabled(bool enabled);
    void scrollToPlayhead(int tick);
    void scrollToStart();

    // Edit commands on the strips' selection. The caller checks that the panel has the focus.
    bool canCutOrCopy() const;
    bool canPaste() const;
    void cut();
    void copy();
    void paste(int tick);

    void clearStripSelection();
    void zoomInHorizontally();
    void zoomOutHorizontally();
    void resetZoom();

    // The strips, one track row and the horizontal scroll bar.
    int minimumHeight() const;
    // Whether focused is the panel or inside it.
    bool claimsFocus(const juce::Component* focused) const;
    TrackListComponent& getTrackList();

    std::function<void(int tick)> onPlayheadMoved;
    std::function<void(int startTick, int endTick)> onLoopRegionChanged;
    std::function<void()> onTimeSignaturePreviewChanged;
    std::function<void(int tick)> onEditRequested;
    std::function<void(ClipId clip)> onActiveClipRequested;
    // A double-click on the clip asks to edit it in the piano roll.
    std::function<void(ClipId clip)> onClipEditRequested;

    void resized() override;
    void paintOverChildren(juce::Graphics& g) override;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;
    bool keyPressed(const juce::KeyPress& key) override;
    std::unique_ptr<juce::ComponentTraverser> createKeyboardFocusTraverser() override;

private:
    void tracksChanged() override;
    void sequenceReset() override;

    void contentHeightChanged();
    void updateContentSize();
    void extendContent();
    // Brings the track list and the lanes to the same vertical position, one both can scroll to.
    void alignVerticalScroll();
    void syncStripsToLanes();
    juce::Rectangle<int> trackCountBounds() const;
    void setHorizontalZoom(int newBeatWidth, int anchorXInViewport);
    void zoomHorizontal(float factor, int anchorXInViewport);
    int anchorInLanesViewport(const juce::MouseEvent& e);
    // Adds an empty clip on the row's track, selects it alone and makes it the active clip.
    void createClip(int row, ClipPlacement::NewClip range);

    UndoHistory& undoHistory;
    TimelineGeometry geometry{0};
    TimelineStripStack strips;
    juce::Viewport stripsViewport;
    TrackListComponent trackList;
    PianoRollViewport trackListViewport;
    Divider trackListDivider{Divider::Vertical, Divider::Gutter};
    ArrangementLanes lanes;
    PianoRollViewport lanesViewport;
    ZoomStrip horizontalZoomStrip{ZoomStrip::Horizontal};
    MidiSequence* sequence = nullptr;
    std::optional<PendingDoubleClick> pendingDoubleClick;
    int contentBeats;
    int trackListWidth = TrackListComponent::preferredWidth;
    int trackListWidthOnDragStart = TrackListComponent::preferredWidth;
    int lastViewX = 0;
    bool loopEnabled = false;
    bool syncingScroll = false;
    // Set while a zoom moves the view, so that the move does not count as scrolling right to the end.
    bool zooming = false;
    // The beat width a ruler drag has reached before rounding. The ruler reports each mouse move on its own, and at
    // narrow beat widths a move of a pixel or two would round back to the same width and be lost.
    float unroundedBeatWidth = defaultBeatWidth;

    static constexpr int minTrackListWidth = 80;
    static constexpr int minLanesWidth = 200;
    static constexpr int dividerThickness = 5;
    static constexpr int zoomStripLength = 100;
    static constexpr int extensionBeats = 32;

    JUCE_DECLARE_NON_COPYABLE(ArrangementPanel)
};
