#include "ui/arrangement/ArrangementLanes.h"
#include "edit/clip/ClipCreation.h"
#include "engine/playback/PlaybackSnapshot.h"
#include "model/clip/ClipFlattening.h"
#include "model/grid/TimelineGrid.h"
#include "ui/arrangement/ClipSelection.h"
#include "ui/arrangement/LaneClipHits.h"
#include "ui/arrangement/LaneOverview.h"
#include "ui/pianoroll/GridLineColours.h"
#include "ui/theme/Theme.h"
#include "ui/theme/TrackColours.h"
#include "ui/tracklist/TrackRowMetrics.h"
#include <algorithm>
#include <utility>

ArrangementLanes::ArrangementLanes(const TimelineGeometry& geometryRef, const DisplayedTimeline& displayedTimelineRef)
    : geometry(geometryRef), displayedTimeline(displayedTimelineRef)
{
    setWantsKeyboardFocus(false);
}

ArrangementLanes::~ArrangementLanes()
{
    if (sequence != nullptr)
        sequence->removeListener(this);
}

void ArrangementLanes::setSequence(MidiSequence* seq)
{
    if (sequence != nullptr)
        sequence->removeListener(this);
    sequence = seq;
    if (sequence != nullptr)
        sequence->addListener(this);
    forgetAllClips();
    updateHeight();
    repaint();
}

void ArrangementLanes::setSelectedTracks(int activeIndex, const std::set<int>& selected)
{
    activeTrackIndex = activeIndex;
    selectedTrackIndices = selected;
    repaint();
}

void ArrangementLanes::setPlayheadTick(double tick)
{
    const int oldX = playheadX();
    playheadTick = tick;
    const int newX = playheadX();
    if (sequence == nullptr || newX == oldX)
        return;

    const int margin = 2;
    repaint(oldX - margin, 0, margin * 2 + 2, getHeight());
    repaint(newX - margin, 0, margin * 2 + 2, getHeight());
}

void ArrangementLanes::setLoopRegion(bool enabled, int startTick, int endTick)
{
    loopEnabled = enabled;
    loopStartTick = startTick;
    loopEndTick = endTick;
    repaint();
}

void ArrangementLanes::setActiveClip(ClipId clip)
{
    if (clip == activeClip)
        return;
    activeClip = clip;
    repaint();
}

void ArrangementLanes::selectOnlyClip(ClipId clip)
{
    setSelectedClips({clip});
}

const std::set<ClipId>& ArrangementLanes::getSelectedClips() const
{
    return selectedClips;
}

void ArrangementLanes::clearClipSelection()
{
    setSelectedClips({});
}

int ArrangementLanes::laneX(int tick) const
{
    return geometry.tickToX(tick) - geometry.timelineStartX();
}

void ArrangementLanes::mouseDown(const juce::MouseEvent& e)
{
    if (sequence == nullptr)
        return;

    const int row = e.y / TrackRowMetrics::trackRowHeight;
    if (e.mods.isPopupMenu() || e.y < 0 || row >= sequence->getNumTracks())
    {
        if (onOtherPress)
            onOtherPress();
        return;
    }

    // The second click of a double-click leaves the selection as the first click made it.
    if (e.getNumberOfClicks() > 1 || !onRowPressed)
        return;

    const auto clip = clipAt(sequence->getTrack(row), laneXToTick(e.x));
    const bool commandDown = e.mods.isCommandDown();
    firstClipPress.reset();
    draft.reset();
    if (clip)
        firstClipPress = FirstClipPress{*clip, selectedClips, commandDown, e.mods.isShiftDown()};
    if (clip && commandDown)
    {
        const auto press = pressClip(selectedClips, *clip, true);
        setSelectedClips(press.selected);
        if (onClipCommandPressed)
            onClipCommandPressed(row, press.activates);
        if (press.activates && onActiveClipRequested)
            onActiveClipRequested(*clip);
        return;
    }

    if (clip && !e.mods.isShiftDown())
    {
        const auto press = pressClip(selectedClips, *clip, false);
        setSelectedClips(press.selected);
        pressedClip = clip;
        selectClipAloneOnRelease = press.selectAloneOnRelease;
        onRowPressed(row, e.mods);
        if (onActiveClipRequested)
            onActiveClipRequested(*clip);
        return;
    }

    if (e.mods.isShiftDown() && !commandDown)
    {
        const auto before = selectedClips;
        onRowPressed(row, e.mods);
        if (clip)
        {
            auto selected = before;
            selected.insert(*clip);
            setSelectedClips(selected);
        }
        band = ClipBand{e.getPosition(), {}, before};
        return;
    }

    if (commandDown)
        draft = ClipDraft{row, laneXToTick(e.x), std::nullopt};
    else
    {
        setSelectedClips({});
        band = ClipBand{e.getPosition(), {}, {}};
    }
    onRowPressed(row, e.mods);
}

void ArrangementLanes::mouseDrag(const juce::MouseEvent& e)
{
    if (!e.mouseWasDraggedSinceMouseDown())
        return;
    selectClipAloneOnRelease = false;
    if (draft && sequence != nullptr)
    {
        draft->range = ClipCreation::draggedRange(draft->pressTick, laneXToTick(e.x), snapGrid(e.mods));
        repaint();
        return;
    }
    if (!band || sequence == nullptr)
        return;

    band->rect = juce::Rectangle<int>(band->start, e.getPosition());
    constexpr int rowHeight = TrackRowMetrics::trackRowHeight;
    const auto met =
        clipsInArea(*sequence, std::max(0, band->rect.getY()) / rowHeight, band->rect.getBottom() / rowHeight,
                    laneXToTick(band->rect.getX()), laneXToTick(band->rect.getRight()));
    auto selected = band->base;
    selected.insert(met.begin(), met.end());
    setSelectedClips(selected);
    repaint();
}

void ArrangementLanes::mouseDoubleClick(const juce::MouseEvent& e)
{
    if (sequence == nullptr || e.mods.isPopupMenu() || !onRowDoubleClicked)
        return;

    const int row = e.y / TrackRowMetrics::trackRowHeight;
    if (e.y < 0 || row >= sequence->getNumTracks())
        return;

    const int tick = laneXToTick(e.x);
    const auto clip = clipAt(sequence->getTrack(row), tick);
    if (!clip)
    {
        onRowDoubleClicked(row, tick);
        return;
    }

    const auto first = std::exchange(firstClipPress, std::nullopt);
    const bool sameAsFirstPress = first && first->clip == *clip;
    setSelectedClips(sameAsFirstPress
                         ? doubleClickClip(first->selectionBefore, *clip, first->commandDown, first->shiftDown)
                         : doubleClickClip(selectedClips, *clip, false, false));
    if (onClipDoubleClicked)
        onClipDoubleClicked(row, *clip, sameAsFirstPress);
}

void ArrangementLanes::mouseUp(const juce::MouseEvent& e)
{
    if (std::exchange(band, std::nullopt))
        repaint();
    const auto pressed = std::exchange(pressedClip, std::nullopt);
    if (std::exchange(selectClipAloneOnRelease, false) && pressed)
        setSelectedClips({*pressed});
    if (onRowReleased)
        onRowReleased();

    const auto drawn = std::exchange(draft, std::nullopt);
    if (!drawn || !drawn->range || sequence == nullptr)
        return;
    repaint();
    // The release decides the range, in case the pointer or Shift changed after the last drag.
    if (onClipDrawn)
        onClipDrawn(drawn->row, ClipCreation::draggedRange(drawn->pressTick, laneXToTick(e.x), snapGrid(e.mods)));
}

void ArrangementLanes::paint(juce::Graphics& g)
{
    g.fillAll(calliope::theme::surface::bg2);
    if (sequence == nullptr)
        return;

    const auto clip = g.getClipBounds();
    drawRows(g, clip);
    drawGridLines(g, clip);
    drawClips(g, clip);
    drawLoopRegion(g, clip);
    drawPlayhead(g, clip);
    drawBand(g);
    drawDraft(g);
}

void ArrangementLanes::notesChanged(int trackIndex)
{
    forgetGoneClips();
    if (trackIndex < 0)
    {
        repaint();
        return;
    }
    repaint(0, trackIndex * TrackRowMetrics::trackRowHeight, getWidth(), TrackRowMetrics::trackRowHeight);
}

void ArrangementLanes::tracksChanged()
{
    draft.reset();
    forgetGoneClips();
    updateHeight();
    repaint();
}

void ArrangementLanes::tempoChanged()
{
    repaint();
}

void ArrangementLanes::timelineMetadataChanged()
{
    repaint();
}

void ArrangementLanes::sequenceReset()
{
    draft.reset();
    forgetAllClips();
    updateHeight();
    repaint();
}

int ArrangementLanes::laneXToTick(int x) const
{
    return geometry.xToTick(x + geometry.timelineStartX());
}

TimelineGrid ArrangementLanes::snapGrid(const juce::ModifierKeys& mods) const
{
    if (geometry.snaps(mods.isShiftDown()))
        return TimelineGrid(displayedTimeline.get(), geometry.gridDivision());
    return TimelineGrid::everyTick(displayedTimeline.get());
}

void ArrangementLanes::setSelectedClips(const std::set<ClipId>& clips)
{
    if (clips == selectedClips)
        return;
    const bool tookIn = std::ranges::any_of(clips, [this](ClipId clip) { return !selectedClips.contains(clip); });
    selectedClips = clips;
    repaint();
    if (tookIn && onClipSelectionTaken)
        onClipSelectionTaken();
}

void ArrangementLanes::forgetGoneClips()
{
    setSelectedClips(existingClips(*sequence, selectedClips));
    if (band)
        band->base = existingClips(*sequence, band->base);
    if (firstClipPress)
    {
        if (sequence->locate(firstClipPress->clip))
            firstClipPress->selectionBefore = existingClips(*sequence, firstClipPress->selectionBefore);
        else
            firstClipPress.reset();
    }
    if (pressedClip && !sequence->locate(*pressedClip))
    {
        pressedClip.reset();
        selectClipAloneOnRelease = false;
    }
}

void ArrangementLanes::forgetAllClips()
{
    setSelectedClips({});
    pressedClip.reset();
    selectClipAloneOnRelease = false;
    band.reset();
    firstClipPress.reset();
}

int ArrangementLanes::playheadX() const
{
    return laneX(static_cast<int>(playheadTick));
}

void ArrangementLanes::updateHeight()
{
    const int numTracks = sequence != nullptr ? sequence->getNumTracks() : 0;
    setSize(getWidth(), std::max(TrackRowMetrics::rowsHeight(numTracks), getParentHeight()));
}

void ArrangementLanes::drawRows(juce::Graphics& g, juce::Rectangle<int> clip)
{
    using namespace calliope::theme;
    constexpr int rowHeight = TrackRowMetrics::trackRowHeight;
    const int firstRow = std::max(0, clip.getY() / rowHeight);
    const int lastRow = std::min(sequence->getNumTracks() - 1, clip.getBottom() / rowHeight);

    for (int i = firstRow; i <= lastRow; ++i)
    {
        const int y = i * rowHeight;
        g.setColour(surface::surface);
        g.fillRect(0, y, getWidth(), rowHeight);

        // The same insets and colours as the track list's rows, so that a selected row reads as one band.
        if (i == activeTrackIndex)
        {
            g.setColour(surface::selection);
            g.fillRect(0, y + 2, getWidth(), rowHeight - 4);
        }
        else if (selectedTrackIndices.contains(i))
        {
            g.setColour(surface::hover);
            g.fillRect(0, y + 2, getWidth(), rowHeight - 4);
        }

        g.setColour(border::strong);
        g.drawHorizontalLine(y + rowHeight - 1, static_cast<float>(clip.getX()), static_cast<float>(clip.getRight()));
    }
}

void ArrangementLanes::drawGridLines(juce::Graphics& g, juce::Rectangle<int> clip)
{
    const TimelineGrid grid(displayedTimeline.get(), geometry.gridDivision());
    for (const auto& line : grid.lines(laneXToTick(clip.getX() - 1), laneXToTick(clip.getRight() + 1)))
    {
        const int x = laneX(line.tick);
        if (x < clip.getX() || x > clip.getRight())
            continue;
        g.setColour(gridLineColour(line.kind));
        g.drawVerticalLine(x, static_cast<float>(clip.getY()), static_cast<float>(clip.getBottom()));
    }
}

void ArrangementLanes::drawClips(juce::Graphics& g, juce::Rectangle<int> area)
{
    constexpr float rowHeight = static_cast<float>(TrackRowMetrics::trackRowHeight);
    constexpr float clipInset = 3.0f;
    constexpr float padding = 6.0f;
    const int firstRow = std::max(0, area.getY() / TrackRowMetrics::trackRowHeight);
    const int lastRow = std::min(sequence->getNumTracks() - 1, area.getBottom() / TrackRowMetrics::trackRowHeight);

    for (int i = firstRow; i <= lastRow; ++i)
    {
        const auto& clips = sequence->getTrack(i).getClips();
        // The whole track's pitches, so that a pitch sits at the same height in every clip.
        const auto range = pitchRange(ClipFlattening::playedNotes(clips));
        const float rowTop = static_cast<float>(i) * rowHeight;
        const float audibleFactor = isTrackAudible(*sequence, i) ? 1.0f : 0.35f;
        const auto colour = TrackColours::getColour(i);

        for (const auto& clip : clips)
        {
            const int x1 = laneX(clip.getStart());
            const int x2 = laneX(clip.getEnd());
            if (x2 < area.getX() || x1 > area.getRight())
                continue;

            const juce::Rectangle<float> box{static_cast<float>(x1), rowTop + clipInset,
                                             static_cast<float>(std::max(1, x2 - x1)), rowHeight - clipInset * 2.0f};
            const float fillAlpha = clip.getId() == activeClip ? 0.35f : 0.18f;
            g.setColour(colour.withMultipliedAlpha(fillAlpha * audibleFactor));
            g.fillRect(box);

            if (range)
            {
                const float thickness = laneNoteThickness(*range, rowHeight, padding);
                g.setColour(colour.withMultipliedAlpha(0.9f * audibleFactor));
                for (const auto& note : ClipFlattening::playedNotes({clip}))
                {
                    const int noteX1 = laneX(note.startTick);
                    const int noteX2 = laneX(note.endTick());
                    if (noteX2 < area.getX() || noteX1 > area.getRight())
                        continue;
                    const float centreY = rowTop + laneNoteCentreY(note.noteNumber, *range, rowHeight, padding);
                    g.fillRect(static_cast<float>(noteX1), centreY - thickness / 2.0f,
                               static_cast<float>(std::max(1, noteX2 - noteX1)), thickness);
                }
            }

            // The edge tells overlapping clips apart.
            if (selectedClips.contains(clip.getId()))
            {
                g.setColour(calliope::theme::text::t1);
                g.drawRect(box, 2.0f);
            }
            else
            {
                g.setColour(colour.withMultipliedAlpha(0.5f * audibleFactor));
                g.drawRect(box, 1.0f);
            }
        }
    }
}

void ArrangementLanes::drawLoopRegion(juce::Graphics& g, juce::Rectangle<int> clip)
{
    using namespace calliope::theme;
    if (loopEndTick <= loopStartTick)
        return;

    const float x1 = static_cast<float>(laneX(loopStartTick));
    const float x2 = static_cast<float>(laneX(loopEndTick));
    if (x2 < static_cast<float>(clip.getX()) || x1 > static_cast<float>(clip.getRight()))
        return;

    const float top = static_cast<float>(clip.getY());
    const float bottom = static_cast<float>(clip.getBottom());
    g.setColour(loopEnabled ? accent::soft : surface::hover);
    g.fillRect(x1, top, x2 - x1, bottom - top);

    g.setColour(loopEnabled ? accent::base.withAlpha(0.7f) : text::t4);
    g.drawVerticalLine(static_cast<int>(x1), top, bottom);
    g.drawVerticalLine(static_cast<int>(x2), top, bottom);
}

void ArrangementLanes::drawPlayhead(juce::Graphics& g, juce::Rectangle<int> clip)
{
    const int x = playheadX();
    if (x < clip.getX() - 1 || x > clip.getRight() + 1)
        return;
    g.setColour(calliope::theme::text::t1);
    g.drawVerticalLine(x, static_cast<float>(clip.getY()), static_cast<float>(clip.getBottom()));
}

void ArrangementLanes::drawBand(juce::Graphics& g)
{
    using namespace calliope::theme;
    if (!band || band->rect.isEmpty())
        return;

    g.setColour(accent::soft);
    g.fillRect(band->rect);
    g.setColour(accent::base.withAlpha(0.6f));
    g.drawRect(band->rect, 1);
}

void ArrangementLanes::drawDraft(juce::Graphics& g)
{
    if (!draft || !draft->range)
        return;

    constexpr float rowHeight = static_cast<float>(TrackRowMetrics::trackRowHeight);
    constexpr float clipInset = 3.0f;
    const int x1 = laneX(draft->range->start);
    const int x2 = laneX(draft->range->start + draft->range->length);
    const juce::Rectangle<float> box{static_cast<float>(x1), static_cast<float>(draft->row) * rowHeight + clipInset,
                                     static_cast<float>(std::max(1, x2 - x1)), rowHeight - clipInset * 2.0f};
    g.setColour(TrackColours::getColour(draft->row).withMultipliedAlpha(0.18f));
    g.fillRect(box);
    g.setColour(calliope::theme::accent::base);
    g.drawRect(box, 1.0f);
}
