#pragma once

#include "edit/clip/ClipPlacement.h"
#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include "ui/arrangement/ClipBand.h"
#include "ui/arrangement/ClipDraft.h"
#include "ui/arrangement/FirstClipPress.h"
#include "ui/pianoroll/DisplayedTimeline.h"
#include "ui/pianoroll/TimelineGeometry.h"
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>
#include <set>

class TimelineGrid;

class ArrangementLanes : public juce::Component, private MidiSequence::Listener
{
public:
    ArrangementLanes(const TimelineGeometry& geometryRef, const DisplayedTimeline& displayedTimelineRef);
    ~ArrangementLanes() override;

    void setSequence(MidiSequence* seq);
    void setSelectedTracks(int activeIndex, const std::set<int>& selected);
    void setPlayheadTick(double tick);
    void setLoopRegion(bool enabled, int startTick, int endTick);
    void setActiveClip(ClipId clip);
    // Selects the clip alone, as a click on it would, without touching the track selection or the active clip.
    void selectOnlyClip(ClipId clip);
    const std::set<ClipId>& getSelectedClips() const;
    void clearClipSelection();
    // The x of the tick in the lanes, whose left edge is the timeline's start.
    int laneX(int tick) const;

    std::function<void(int row, const juce::ModifierKeys& mods)> onRowPressed;
    std::function<void()> onRowReleased;
    std::function<void()> onOtherPress;
    std::function<void(int row, int tick)> onRowDoubleClicked;
    // sameAsFirstPress tells whether the double-click hit the clip its first press did.
    std::function<void(int row, ClipId clip, bool sameAsFirstPress)> onClipDoubleClicked;
    std::function<void(ClipId clip)> onActiveClipRequested;
    // A command press on a clip changed the clip selection; added tells whether it took the clip in.
    std::function<void(int row, bool added)> onClipCommandPressed;
    // Called when the clip selection takes in a clip, so that the strips can drop theirs.
    std::function<void()> onClipSelectionTaken;
    // A command drag from an empty place asks for a new clip over the range on the row it started on.
    std::function<void(int row, ClipPlacement::NewClip range)> onClipDrawn;

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseDoubleClick(const juce::MouseEvent& e) override;

private:
    void notesChanged(int trackIndex) override;
    void tracksChanged() override;
    void tempoChanged() override;
    void timelineMetadataChanged() override;
    void sequenceReset() override;

    int laneXToTick(int x) const;
    // The grid a drawn clip snaps to: the lanes' grid, or every tick when snapping is off. Shift inverts the snap setting.
    TimelineGrid snapGrid(const juce::ModifierKeys& mods) const;
    void setSelectedClips(const std::set<ClipId>& clips);
    // Drops the clips the sequence no longer has, here and in a press still held.
    void forgetGoneClips();
    void forgetAllClips();
    int playheadX() const;
    void updateHeight();
    void drawRows(juce::Graphics& g, juce::Rectangle<int> clip);
    void drawGridLines(juce::Graphics& g, juce::Rectangle<int> clip);
    void drawClips(juce::Graphics& g, juce::Rectangle<int> clip);
    void drawLoopRegion(juce::Graphics& g, juce::Rectangle<int> clip);
    void drawPlayhead(juce::Graphics& g, juce::Rectangle<int> clip);
    void drawBand(juce::Graphics& g);
    void drawDraft(juce::Graphics& g);

    const TimelineGeometry& geometry;
    const DisplayedTimeline& displayedTimeline;
    MidiSequence* sequence = nullptr;
    int activeTrackIndex = 0;
    std::set<int> selectedTrackIndices = {0};
    ClipId activeClip{};
    std::set<ClipId> selectedClips;
    std::optional<ClipId> pressedClip;
    bool selectClipAloneOnRelease = false;
    std::optional<ClipBand> band;
    std::optional<ClipDraft> draft;
    std::optional<FirstClipPress> firstClipPress;
    double playheadTick = 0.0;
    bool loopEnabled = false;
    int loopStartTick = 0;
    int loopEndTick = 0;

    JUCE_DECLARE_NON_COPYABLE(ArrangementLanes)
};
