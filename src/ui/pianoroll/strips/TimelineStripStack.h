#pragma once

#include "model/MidiSequence.h"
#include "ui/pianoroll/DisplayedTimeline.h"
#include "ui/pianoroll/EditClipboard.h"
#include "ui/pianoroll/TimelineGeometry.h"
#include "ui/pianoroll/strips/ChordStrip.h"
#include "ui/pianoroll/strips/KeySignatureStrip.h"
#include "ui/pianoroll/strips/LoopStrip.h"
#include "ui/pianoroll/strips/RulerStrip.h"
#include "ui/pianoroll/strips/TempoTrackStrip.h"
#include "ui/pianoroll/strips/TimeSignatureStrip.h"
#include "undo/UndoHistory.h"
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

class TimelineStripStack : public juce::Component
{
public:
    static constexpr int height = LoopStrip::height + RulerStrip::height + TempoTrackStrip::height +
                                  TimeSignatureStrip::height + KeySignatureStrip::height + ChordStrip::height;

    TimelineStripStack(const TimelineGeometry& geometryRef, DisplayedTimeline& displayedTimelineRef,
                       EditClipboard& clipboardRef, UndoHistory& undoHistoryRef);

    void setSequence(MidiSequence* seq);
    void setPlayheadTick(double tick);
    void setLoopRegion(bool enabled, int startTick, int endTick);
    void setViewLeftX(int x);

    bool hasSelection() const;
    void clearSelection();
    // Returns false when nothing was selected.
    bool deleteSelection();
    void copySelection();
    void cutSelection();
    bool canPaste() const;
    // Pastes into the strip matching the clipboard and clears the other strips' selections.
    void paste(int atTick);

    std::function<void()> onSelectionTaken;
    std::function<void(int startTick, int endTick)> onLoopRegionChanged;
    std::function<void(int tick)> onSeek;
    std::function<void(const juce::MouseEvent&, const juce::MouseWheelDetails&)> onRulerWheel;
    std::function<void(const juce::MouseEvent&, int deltaY)> onRulerDrag;
    std::function<void()> onTimeSignaturePreviewChanged;

    void resized() override;

private:
    DisplayedTimeline& displayedTimeline;
    EditClipboard& clipboard;
    LoopStrip loopStrip;
    RulerStrip ruler;
    TempoTrackStrip tempoStrip;
    TimeSignatureStrip timeSigStrip;
    KeySignatureStrip keyStrip;
    ChordStrip chordStrip;
    bool loopEnabled = false;
};
