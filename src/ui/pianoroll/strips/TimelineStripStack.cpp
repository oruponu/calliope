#include "ui/pianoroll/strips/TimelineStripStack.h"
#include <vector>

TimelineStripStack::TimelineStripStack(const TimelineGeometry& geometryRef, DisplayedTimeline& displayedTimelineRef,
                                       EditClipboard& clipboardRef, UndoHistory& undoHistoryRef)
    : displayedTimeline(displayedTimelineRef), clipboard(clipboardRef), loopStrip(geometryRef, displayedTimelineRef),
      ruler(geometryRef, displayedTimelineRef),
      tempoStrip(geometryRef, displayedTimelineRef, clipboardRef, undoHistoryRef),
      timeSigStrip(geometryRef, displayedTimelineRef, clipboardRef, undoHistoryRef),
      keyStrip(geometryRef, displayedTimelineRef, clipboardRef, undoHistoryRef),
      chordStrip(geometryRef, displayedTimelineRef, clipboardRef, undoHistoryRef)
{
    addAndMakeVisible(loopStrip);
    addAndMakeVisible(ruler);
    addAndMakeVisible(tempoStrip);
    addAndMakeVisible(timeSigStrip);
    addAndMakeVisible(keyStrip);
    addAndMakeVisible(chordStrip);

    loopStrip.onLoopRegionChanged = [this](int startTick, int endTick)
    {
        setLoopRegion(loopEnabled, startTick, endTick);
        if (onLoopRegionChanged)
            onLoopRegionChanged(startTick, endTick);
    };
    ruler.onSeek = [this](int tick)
    {
        if (onSeek)
            onSeek(tick);
    };
    ruler.onWheelZoom = [this](const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
    {
        if (onRulerWheel)
            onRulerWheel(e, w);
    };
    ruler.onDragZoom = [this](const juce::MouseEvent& e, int deltaY)
    {
        if (onRulerDrag)
            onRulerDrag(e, deltaY);
    };
    auto selectionTaken = [this]
    {
        if (onSelectionTaken)
            onSelectionTaken();
    };
    tempoStrip.onSelectionTaken = [this, selectionTaken]
    {
        timeSigStrip.clearTimeSignatureSelection();
        keyStrip.clearKeySignatureSelection();
        chordStrip.clearChordSelection();
        selectionTaken();
    };
    timeSigStrip.onSelectionTaken = [this, selectionTaken]
    {
        tempoStrip.clearTempoSelection();
        keyStrip.clearKeySignatureSelection();
        chordStrip.clearChordSelection();
        selectionTaken();
    };
    keyStrip.onSelectionTaken = [this, selectionTaken]
    {
        tempoStrip.clearTempoSelection();
        timeSigStrip.clearTimeSignatureSelection();
        chordStrip.clearChordSelection();
        selectionTaken();
    };
    chordStrip.onSelectionTaken = [this, selectionTaken]
    {
        tempoStrip.clearTempoSelection();
        timeSigStrip.clearTimeSignatureSelection();
        keyStrip.clearKeySignatureSelection();
        selectionTaken();
    };
    timeSigStrip.onTimeSignaturePreview = [this](const std::vector<TimeSignatureChange>* preview)
    {
        displayedTimeline.setTimeSignaturePreview(preview);
        if (onTimeSignaturePreviewChanged)
            onTimeSignaturePreviewChanged();
    };
}

void TimelineStripStack::setSequence(MidiSequence* seq)
{
    loopStrip.setSequence(seq);
    ruler.setSequence(seq);
    tempoStrip.setSequence(seq);
    timeSigStrip.setSequence(seq);
    keyStrip.setSequence(seq);
    chordStrip.setSequence(seq);
}

void TimelineStripStack::setPlayheadTick(double tick)
{
    loopStrip.setPlayheadTick(tick);
    ruler.setPlayheadTick(tick);
    tempoStrip.setPlayheadTick(tick);
    timeSigStrip.setPlayheadTick(tick);
    keyStrip.setPlayheadTick(tick);
    chordStrip.setPlayheadTick(tick);
}

void TimelineStripStack::setLoopRegion(bool enabled, int startTick, int endTick)
{
    loopEnabled = enabled;
    loopStrip.setLoopRegion(enabled, startTick, endTick);
    ruler.setLoopRegion(enabled, startTick, endTick);
    tempoStrip.setLoopRegion(enabled, startTick, endTick);
    timeSigStrip.setLoopRegion(enabled, startTick, endTick);
    keyStrip.setLoopRegion(enabled, startTick, endTick);
    chordStrip.setLoopRegion(enabled, startTick, endTick);
}

void TimelineStripStack::setViewLeftX(int x)
{
    loopStrip.setViewLeftX(x);
    ruler.setViewLeftX(x);
    tempoStrip.setViewLeftX(x);
    timeSigStrip.setViewLeftX(x);
    keyStrip.setViewLeftX(x);
    chordStrip.setViewLeftX(x);
}

bool TimelineStripStack::hasSelection() const
{
    return tempoStrip.hasSelection() || timeSigStrip.hasSelection() || keyStrip.hasSelection() ||
           chordStrip.hasSelection();
}

void TimelineStripStack::clearSelection()
{
    tempoStrip.clearTempoSelection();
    timeSigStrip.clearTimeSignatureSelection();
    keyStrip.clearKeySignatureSelection();
    chordStrip.clearChordSelection();
}

bool TimelineStripStack::deleteSelection()
{
    if (tempoStrip.hasSelection())
        tempoStrip.deleteSelectedTempoPoints();
    else if (timeSigStrip.hasSelection())
        timeSigStrip.deleteSelectedTimeSignatures();
    else if (keyStrip.hasSelection())
        keyStrip.deleteSelectedKeySignatures();
    else if (chordStrip.hasSelection())
        chordStrip.deleteSelectedChords();
    else
        return false;
    return true;
}

void TimelineStripStack::copySelection()
{
    if (tempoStrip.hasSelection())
        tempoStrip.copySelectedTempoPoints();
    else if (timeSigStrip.hasSelection())
        timeSigStrip.copySelectedTimeSignatures();
    else if (keyStrip.hasSelection())
        keyStrip.copySelectedKeySignatures();
    else if (chordStrip.hasSelection())
        chordStrip.copySelectedChords();
}

void TimelineStripStack::cutSelection()
{
    if (tempoStrip.hasSelection())
        tempoStrip.cutSelectedTempoPoints();
    else if (timeSigStrip.hasSelection())
        timeSigStrip.cutSelectedTimeSignatures();
    else if (keyStrip.hasSelection())
        keyStrip.cutSelectedKeySignatures();
    else if (chordStrip.hasSelection())
        chordStrip.cutSelectedChords();
}

bool TimelineStripStack::canPaste() const
{
    return clipboard.hasTempoPoints() || clipboard.hasTimeSignatures() || clipboard.hasKeySignatures() ||
           clipboard.hasChords();
}

void TimelineStripStack::paste(int atTick)
{
    if (clipboard.hasTempoPoints())
    {
        timeSigStrip.clearTimeSignatureSelection();
        keyStrip.clearKeySignatureSelection();
        chordStrip.clearChordSelection();
        tempoStrip.pasteTempoPoints(atTick);
    }
    else if (clipboard.hasTimeSignatures())
    {
        tempoStrip.clearTempoSelection();
        keyStrip.clearKeySignatureSelection();
        chordStrip.clearChordSelection();
        timeSigStrip.pasteTimeSignatures(atTick);
    }
    else if (clipboard.hasKeySignatures())
    {
        tempoStrip.clearTempoSelection();
        timeSigStrip.clearTimeSignatureSelection();
        chordStrip.clearChordSelection();
        keyStrip.pasteKeySignatures(atTick);
    }
    else if (clipboard.hasChords())
    {
        tempoStrip.clearTempoSelection();
        timeSigStrip.clearTimeSignatureSelection();
        keyStrip.clearKeySignatureSelection();
        chordStrip.pasteChords(atTick);
    }
}

void TimelineStripStack::resized()
{
    auto area = getLocalBounds();
    loopStrip.setBounds(area.removeFromTop(LoopStrip::height));
    ruler.setBounds(area.removeFromTop(RulerStrip::height));
    tempoStrip.setBounds(area.removeFromTop(TempoTrackStrip::height));
    timeSigStrip.setBounds(area.removeFromTop(TimeSignatureStrip::height));
    keyStrip.setBounds(area.removeFromTop(KeySignatureStrip::height));
    chordStrip.setBounds(area.removeFromTop(ChordStrip::height));
}
