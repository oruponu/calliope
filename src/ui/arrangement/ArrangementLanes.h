#pragma once

#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include "ui/pianoroll/DisplayedTimeline.h"
#include "ui/pianoroll/TimelineGeometry.h"
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <set>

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
    // The x of the tick in the lanes, whose left edge is the timeline's start.
    int laneX(int tick) const;

    std::function<void(int row, const juce::ModifierKeys& mods)> onRowPressed;
    std::function<void()> onRowReleased;
    std::function<void()> onOtherPress;
    std::function<void(int row, int tick)> onRowDoubleClicked;

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseDoubleClick(const juce::MouseEvent& e) override;

private:
    void notesChanged(int trackIndex) override;
    void tracksChanged() override;
    void tempoChanged() override;
    void timelineMetadataChanged() override;
    void sequenceReset() override;

    int laneXToTick(int x) const;
    int playheadX() const;
    void updateHeight();
    void drawRows(juce::Graphics& g, juce::Rectangle<int> clip);
    void drawGridLines(juce::Graphics& g, juce::Rectangle<int> clip);
    void drawClips(juce::Graphics& g, juce::Rectangle<int> clip);
    void drawLoopRegion(juce::Graphics& g, juce::Rectangle<int> clip);
    void drawPlayhead(juce::Graphics& g, juce::Rectangle<int> clip);

    const TimelineGeometry& geometry;
    const DisplayedTimeline& displayedTimeline;
    MidiSequence* sequence = nullptr;
    int activeTrackIndex = 0;
    std::set<int> selectedTrackIndices = {0};
    ClipId activeClip{};
    std::set<ClipId> selectedClips;
    double playheadTick = 0.0;
    bool loopEnabled = false;
    int loopStartTick = 0;
    int loopEndTick = 0;

    JUCE_DECLARE_NON_COPYABLE(ArrangementLanes)
};
