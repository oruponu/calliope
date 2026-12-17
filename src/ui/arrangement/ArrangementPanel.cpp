#include "ui/arrangement/ArrangementPanel.h"
#include "edit/clip/ClipCreation.h"
#include "ui/pianoroll/ContentBeats.h"
#include "ui/pianoroll/strips/LoopStrip.h"
#include "ui/pianoroll/strips/RulerStrip.h"
#include "ui/theme/Theme.h"
#include "ui/tracklist/TrackRowMetrics.h"
#include "ui/tracklist/TrackRowSelection.h"
#include "ui/widgets/FocusTargetTraverser.h"
#include "undo/event/ClipEdits.h"
#include <algorithm>
#include <cmath>
#include <optional>

ArrangementPanel::ArrangementPanel(UndoHistory& undoHistoryRef, EditClipboard& clipboardRef,
                                   DisplayedTimeline& displayedTimelineRef)
    : undoHistory(undoHistoryRef), strips(geometry, displayedTimelineRef, clipboardRef, undoHistoryRef),
      lanes(geometry, displayedTimelineRef), contentBeats(initialContentBeats(nullptr))
{
    geometry.setBeatWidth(defaultBeatWidth);

    stripsViewport.setViewedComponent(&strips, false);
    stripsViewport.setScrollBarsShown(false, false, false, false);
    stripsViewport.setScrollOnDragMode(juce::Viewport::ScrollOnDragMode::never);
    addAndMakeVisible(stripsViewport);
    strips.onSeek = [this](int tick)
    {
        setPlayheadTick(tick);
        if (onPlayheadMoved)
            onPlayheadMoved(tick);
    };
    strips.onLoopRegionChanged = [this](int startTick, int endTick)
    {
        lanes.setLoopRegion(loopEnabled, startTick, endTick);
        if (onLoopRegionChanged)
            onLoopRegionChanged(startTick, endTick);
    };
    strips.onRulerWheel = [this](const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
    {
        float factor = wheel.deltaY > 0 ? 1.15f : (1.0f / 1.15f);
        zoomHorizontal(factor, anchorInLanesViewport(e));
    };
    strips.onRulerDrag = [this](const juce::MouseEvent& e, int deltaY)
    {
        const float factor = std::pow(1.01f, static_cast<float>(deltaY));
        const float dragged = juce::jlimit(static_cast<float>(minBeatWidth), static_cast<float>(maxBeatWidth),
                                           unroundedBeatWidth * factor);
        setHorizontalZoom(juce::roundToInt(dragged), anchorInLanesViewport(e));
        unroundedBeatWidth = dragged;
    };
    strips.onTimeSignaturePreviewChanged = [this]
    {
        strips.repaint();
        lanes.repaint();
        if (onTimeSignaturePreviewChanged)
            onTimeSignaturePreviewChanged();
    };

    trackList.setWantsKeyboardFocus(true);
    trackList.onRemoveKeyPressed = [this] { return strips.deleteSelection(); };
    trackList.onRowPressed = [this]
    {
        pendingDoubleClick.reset();
        strips.clearSelection();
    };
    lanes.onRowPressed = [this](int row, const juce::ModifierKeys& mods)
    {
        pendingDoubleClick =
            PendingDoubleClick{row, trackList.getRowSelection(), mods.isCommandDown(), mods.isShiftDown()};
        strips.clearSelection();
        trackList.pressRow(row, mods);
    };
    lanes.onOtherPress = [this] { pendingDoubleClick.reset(); };
    lanes.onClipCommandPressed = [this](int row, bool added)
    {
        pendingDoubleClick = PendingDoubleClick{row, trackList.getRowSelection(), true, false};
        strips.clearSelection();
        if (added)
            trackList.applyRowSelection(addTrackRow(trackList.getRowSelection(), row));
    };
    lanes.onClipSelectionTaken = [this] { strips.clearSelection(); };
    lanes.onActiveClipRequested = [this](ClipId clip)
    {
        if (onActiveClipRequested)
            onActiveClipRequested(clip);
    };
    strips.onSelectionTaken = [this] { lanes.clearClipSelection(); };
    lanes.onRowDoubleClicked = [this](int row, int tick)
    {
        auto before = trackList.getRowSelection();
        bool commandDown = false;
        bool shiftDown = false;
        if (pendingDoubleClick && pendingDoubleClick->row == row)
        {
            before = pendingDoubleClick->selectionBeforePress;
            commandDown = pendingDoubleClick->commandDown;
            shiftDown = pendingDoubleClick->shiftDown;
        }
        pendingDoubleClick.reset();

        strips.clearSelection();
        trackList.applyRowSelection(doubleClickTrackRow(before, row, commandDown, shiftDown));
        if (sequence != nullptr)
            createClip(row, ClipCreation::freeBarPart(sequence->getTrack(row).getClips(), std::max(0, tick),
                                                      sequence->getTimeline()));
        if (onEditRequested)
            onEditRequested(tick);
    };
    lanes.onClipDoubleClicked = [this](int row, ClipId clip, bool sameAsFirstPress)
    {
        auto before = trackList.getRowSelection();
        bool commandDown = false;
        bool shiftDown = false;
        if (sameAsFirstPress && pendingDoubleClick && pendingDoubleClick->row == row)
        {
            before = pendingDoubleClick->selectionBeforePress;
            commandDown = pendingDoubleClick->commandDown;
            shiftDown = pendingDoubleClick->shiftDown;
        }
        pendingDoubleClick.reset();

        strips.clearSelection();
        trackList.applyRowSelection(doubleClickClipTrackRow(before, row, commandDown, shiftDown));
        if (onActiveClipRequested)
            onActiveClipRequested(clip);
        if (onClipEditRequested)
            onClipEditRequested(clip);
    };
    lanes.onRowReleased = [this] { trackList.releaseRowPress(); };
    lanes.onClipDrawn = [this](int row, ClipPlacement::NewClip range)
    {
        if (sequence == nullptr)
            return;
        pendingDoubleClick.reset();
        strips.clearSelection();
        trackList.applyRowSelection(TrackRowSelection{{row}, row, row});
        createClip(row, range);
    };
    trackListViewport.setViewedComponent(&trackList, false);
    trackListViewport.setScrollBarsShown(false, false);
    trackListViewport.onVisibleAreaChanged = [this]
    {
        if (syncingScroll)
            return;
        syncingScroll = true;
        lanesViewport.setViewPosition(lanesViewport.getViewPositionX(), trackListViewport.getViewPositionY());
        syncingScroll = false;
    };
    addAndMakeVisible(trackListViewport);

    addAndMakeVisible(trackListDivider);
    trackListDivider.onDragStart = [this] { trackListWidthOnDragStart = trackListWidth; };
    trackListDivider.onDrag = [this](int deltaX)
    {
        const int maxW = std::max(minTrackListWidth, getWidth() - minLanesWidth);
        trackListWidth = juce::jlimit(minTrackListWidth, maxW, trackListWidthOnDragStart + deltaX);
        resized();
    };

    lanesViewport.setViewedComponent(&lanes, false);
    lanesViewport.setScrollBarsShown(true, true);
    lanesViewport.getHorizontalScrollBar().setAutoHide(false);
    lanesViewport.setHorizontalScrollBarRightInset(zoomStripLength);
    lanesViewport.onVisibleAreaChanged = [this]
    {
        const int x = lanesViewport.getViewPositionX();
        const bool movedRight = !zooming && x > lastViewX;
        lastViewX = x;

        // The view width changes when the vertical scroll bar comes or goes.
        updateContentSize();
        syncStripsToLanes();
        if (!syncingScroll)
        {
            syncingScroll = true;
            trackListViewport.setViewPosition(0, lanesViewport.getViewPositionY());
            syncingScroll = false;
        }

        // PianoRollViewport::onReachedEnd is not used: it fires on any wheel move while the view is at the right
        // edge, so a song that fits in the view would grow from vertical wheel moves alone.
        if (movedRight && x + lanesViewport.getViewWidth() >= lanes.getWidth() - 1)
            extendContent();
    };
    lanesViewport.onZoom = [this](const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
    {
        float factor = wheel.deltaY > 0 ? 1.15f : (1.0f / 1.15f);
        zoomHorizontal(factor, anchorInLanesViewport(e));
    };
    trackListViewport.onZoom = lanesViewport.onZoom;
    addAndMakeVisible(lanesViewport);

    horizontalZoomStrip.slider.setRange(minBeatWidth, maxBeatWidth, 1);
    horizontalZoomStrip.slider.setSkewFactorFromMidPoint(defaultBeatWidth);
    horizontalZoomStrip.slider.setValue(geometry.getBeatWidth(), juce::dontSendNotification);
    horizontalZoomStrip.slider.setResetValue(defaultBeatWidth);
    horizontalZoomStrip.slider.onValueChange = [this]()
    { setHorizontalZoom(static_cast<int>(horizontalZoomStrip.slider.getValue()), lanesViewport.getViewWidth() / 2); };
    horizontalZoomStrip.onZoomIn = [this]() { zoomInHorizontally(); };
    horizontalZoomStrip.onZoomOut = [this]() { zoomOutHorizontally(); };
    addAndMakeVisible(horizontalZoomStrip);
}

ArrangementPanel::~ArrangementPanel()
{
    if (sequence != nullptr)
        sequence->removeListener(this);
}

void ArrangementPanel::setSequence(MidiSequence* seq)
{
    if (sequence != nullptr)
        sequence->removeListener(this);
    sequence = seq;
    pendingDoubleClick.reset();
    geometry.setTicksPerQuarterNote(sequence != nullptr ? sequence->getTimeline().getTicksPerQuarterNote() : 0);
    strips.setSequence(sequence);
    trackList.setSequence(sequence);
    lanes.setSequence(sequence);
    // Added after the track list and the lanes, so that both have taken their new heights when this hears of a change.
    if (sequence != nullptr)
        sequence->addListener(this);

    contentBeats = initialContentBeats(sequence);
    contentHeightChanged();
    strips.repaint();
}

void ArrangementPanel::setSelectedTracks(int activeIndex, const std::set<int>& selected)
{
    lanes.setSelectedTracks(activeIndex, selected);
}

void ArrangementPanel::setPlayheadTick(double tick)
{
    strips.setPlayheadTick(tick);
    lanes.setPlayheadTick(tick);
}

void ArrangementPanel::setLoopRegion(bool enabled, int startTick, int endTick)
{
    loopEnabled = enabled;
    strips.setLoopRegion(enabled, startTick, endTick);
    lanes.setLoopRegion(enabled, startTick, endTick);
}

void ArrangementPanel::setActiveClip(ClipId clip)
{
    lanes.setActiveClip(clip);
}

void ArrangementPanel::selectOnlyClip(ClipId clip)
{
    lanes.selectOnlyClip(clip);
}

void ArrangementPanel::setGridDivision(GridDivision division)
{
    geometry.setGridDivision(division);
    strips.repaint();
    lanes.repaint();
}

void ArrangementPanel::setSnapEnabled(bool enabled)
{
    geometry.setSnapEnabled(enabled);
    strips.repaint();
    lanes.repaint();
}

void ArrangementPanel::scrollToPlayhead(int tick)
{
    const int playheadX = lanes.laneX(tick);
    const int viewX = lanesViewport.getViewPositionX();
    const int viewWidth = lanesViewport.getViewWidth();

    if (playheadX < viewX || playheadX > viewX + viewWidth - 20)
    {
        const int desiredX = std::max(0, playheadX);
        while (desiredX + lanesViewport.getViewWidth() > lanes.getWidth())
            extendContent();
        lanesViewport.setViewPosition(desiredX, lanesViewport.getViewPositionY());
    }
}

void ArrangementPanel::scrollToStart()
{
    lanesViewport.setViewPosition(0, lanesViewport.getViewPositionY());
}

bool ArrangementPanel::canCutOrCopy() const
{
    return strips.hasSelection();
}

bool ArrangementPanel::canPaste() const
{
    return strips.canPaste();
}

void ArrangementPanel::cut()
{
    strips.cutSelection();
}

void ArrangementPanel::copy()
{
    strips.copySelection();
}

void ArrangementPanel::paste(int tick)
{
    strips.paste(tick);
}

void ArrangementPanel::clearStripSelection()
{
    strips.clearSelection();
}

void ArrangementPanel::zoomInHorizontally()
{
    zoomHorizontal(1.15f, lanesViewport.getViewWidth() / 2);
}

void ArrangementPanel::zoomOutHorizontally()
{
    zoomHorizontal(1.0f / 1.15f, lanesViewport.getViewWidth() / 2);
}

void ArrangementPanel::resetZoom()
{
    setHorizontalZoom(defaultBeatWidth, lanesViewport.getViewWidth() / 2);
}

int ArrangementPanel::minimumHeight() const
{
    return TimelineStripStack::height + TrackRowMetrics::trackRowHeight + lanesViewport.getScrollBarThickness();
}

bool ArrangementPanel::claimsFocus(const juce::Component* focused) const
{
    return this == focused || isParentOf(focused);
}

TrackListComponent& ArrangementPanel::getTrackList()
{
    return trackList;
}

void ArrangementPanel::resized()
{
    auto area = getLocalBounds();
    stripsViewport.setBounds(area.removeFromTop(TimelineStripStack::height));

    const int maxTrackListWidth = std::max(minTrackListWidth, getWidth() - minLanesWidth);
    const int columnWidth = juce::jlimit(minTrackListWidth, maxTrackListWidth, trackListWidth);
    auto trackListColumn = area.removeFromLeft(columnWidth);
    trackListDivider.setBounds(area.removeFromLeft(dividerThickness));
    geometry.setTimelineStartX(area.getX());
    lanesViewport.setBounds(area);
    // The lanes' horizontal scroll bar takes this much from their view, so the track list leaves the same space below
    // to keep both views equally tall.
    const int scrollBarThickness = lanesViewport.getScrollBarThickness();
    trackListViewport.setBounds(
        trackListColumn.withHeight(std::max(0, lanesViewport.getHeight() - scrollBarThickness)));

    trackList.setSize(trackListViewport.getMaximumVisibleWidth(), trackList.getHeight());
    contentHeightChanged();
    syncStripsToLanes();
    strips.repaint();

    horizontalZoomStrip.setBounds(lanesViewport.getRight() - zoomStripLength,
                                  lanesViewport.getBottom() - scrollBarThickness, zoomStripLength, scrollBarThickness);
}

void ArrangementPanel::paintOverChildren(juce::Graphics& g)
{
    using namespace calliope::theme;

    const auto bounds = trackCountBounds();
    if (bounds.isEmpty())
        return;

    // Leaves the strips' column edge on the right and the ruler's bottom line uncovered.
    g.setColour(surface::bg2);
    g.fillRect(bounds.withTrimmedRight(1).withTrimmedBottom(1));
    const int numTracks = sequence != nullptr ? sequence->getNumTracks() : 0;
    g.setColour(text::t3);
    g.setFont(font::sans(font::sizeXS));
    g.drawText(juce::String::fromUTF8("TRACKS \xc2\xb7 ") + juce::String(numTracks), bounds.reduced(12, 0),
               juce::Justification::centredLeft);
}

void ArrangementPanel::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    lanesViewport.mouseWheelMove(e.getEventRelativeTo(&lanesViewport), wheel);
}

void ArrangementPanel::createClip(int row, ClipPlacement::NewClip range)
{
    const auto clip = addEmptyClip(undoHistory, *sequence, sequence->getTrack(row).getId(), range);
    if (!clip.has_value())
        return;
    lanes.selectOnlyClip(*clip);
    if (onActiveClipRequested)
        onActiveClipRequested(*clip);
}

bool ArrangementPanel::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::deleteKey || key == juce::KeyPress::backspaceKey)
    {
        if (sequence != nullptr && !lanes.getSelectedClips().empty())
        {
            deleteClips(undoHistory, *sequence, lanes.getSelectedClips());
            return true;
        }
        return strips.deleteSelection();
    }

    // Goes to the lanes' vertical scroll bar alone, since the lanes' viewport would scroll sideways when that bar is
    // hidden. The track list follows the lanes.
    auto& verticalScrollBar = lanesViewport.getVerticalScrollBar();
    if (key == juce::KeyPress::pageUpKey || key == juce::KeyPress::pageDownKey || key == juce::KeyPress::homeKey ||
        key == juce::KeyPress::endKey)
        return verticalScrollBar.isVisible() && verticalScrollBar.keyPressed(key);
    return false;
}

std::unique_ptr<juce::ComponentTraverser> ArrangementPanel::createKeyboardFocusTraverser()
{
    return std::make_unique<FocusTargetTraverser>(trackList);
}

void ArrangementPanel::tracksChanged()
{
    pendingDoubleClick.reset();
    contentHeightChanged();
}

void ArrangementPanel::sequenceReset()
{
    pendingDoubleClick.reset();
    contentHeightChanged();
}

void ArrangementPanel::contentHeightChanged()
{
    trackList.updateSize();
    updateContentSize();
    alignVerticalScroll();
    repaint(trackCountBounds());
}

void ArrangementPanel::updateContentSize()
{
    const int beatWidth = geometry.getBeatWidth();
    const int numTracks = sequence != nullptr ? sequence->getNumTracks() : 0;
    // The maximum visible size, since the view size is capped by the lanes' own size and would keep them small.
    const int viewHeight = lanesViewport.getMaximumVisibleHeight();
    // Wider than the view by the extension, so that there is always room to scroll right to the end and extend.
    const int lanesWidth =
        std::max(contentBeats * beatWidth, lanesViewport.getMaximumVisibleWidth() + extensionBeats * beatWidth);
    const int lanesHeight = std::max(TrackRowMetrics::rowsHeight(numTracks), viewHeight);
    lanes.setSize(lanesWidth, lanesHeight);

    // Read after resizing the lanes, which can bring or take away the vertical scroll bar. The strips' viewport
    // spans that bar's column too, so this gives both the same furthest x.
    strips.setSize(lanes.getWidth() + stripsViewport.getWidth() - lanesViewport.getMaximumVisibleWidth(),
                   TimelineStripStack::height);
}

void ArrangementPanel::extendContent()
{
    // The lanes can be wider than contentBeats when the view is, so extend from what is shown.
    const int beatWidth = geometry.getBeatWidth();
    contentBeats = std::max(contentBeats, (lanes.getWidth() + beatWidth - 1) / beatWidth) + extensionBeats;
    updateContentSize();
}

void ArrangementPanel::alignVerticalScroll()
{
    const int y = std::min(trackListViewport.getViewPositionY(), lanesViewport.getViewPositionY());
    syncingScroll = true;
    trackListViewport.setViewPosition(0, y);
    lanesViewport.setViewPosition(lanesViewport.getViewPositionX(), y);
    syncingScroll = false;
}

void ArrangementPanel::syncStripsToLanes()
{
    const int x = lanesViewport.getViewPositionX();
    stripsViewport.setViewPosition(x, 0);
    strips.setViewLeftX(x);
}

juce::Rectangle<int> ArrangementPanel::trackCountBounds() const
{
    return {0, 0, lanesViewport.getX(), LoopStrip::height + RulerStrip::height};
}

void ArrangementPanel::setHorizontalZoom(int newBeatWidth, int anchorXInViewport)
{
    newBeatWidth = juce::jlimit(minBeatWidth, maxBeatWidth, newBeatWidth);
    if (newBeatWidth == geometry.getBeatWidth())
        return;

    const int tickAtAnchor =
        geometry.xToTick(geometry.timelineStartX() + lanesViewport.getViewPositionX() + anchorXInViewport);
    zooming = true;
    geometry.setBeatWidth(newBeatWidth);
    unroundedBeatWidth = static_cast<float>(newBeatWidth);
    horizontalZoomStrip.slider.setValue(newBeatWidth, juce::dontSendNotification);
    updateContentSize();
    lanesViewport.setViewPosition(std::max(0, lanes.laneX(tickAtAnchor) - anchorXInViewport),
                                  lanesViewport.getViewPositionY());
    syncStripsToLanes();
    zooming = false;
    strips.repaint();
    lanes.repaint();
}

void ArrangementPanel::zoomHorizontal(float factor, int anchorXInViewport)
{
    setHorizontalZoom(juce::roundToInt(geometry.getBeatWidth() * factor), anchorXInViewport);
}

int ArrangementPanel::anchorInLanesViewport(const juce::MouseEvent& e)
{
    return juce::jlimit(0, lanesViewport.getViewWidth(), e.getEventRelativeTo(&lanesViewport).getPosition().x);
}
