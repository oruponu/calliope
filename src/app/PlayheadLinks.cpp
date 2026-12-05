#include "app/PlayheadLinks.h"
#include "engine/PlaybackEngine.h"
#include "ui/arrangement/ArrangementPanel.h"
#include "ui/eventlist/EventListComponent.h"
#include "ui/pianoroll/PianoRollPanel.h"
#include "ui/transport/TransportBarComponent.h"

PlayheadLinks::PlayheadLinks(ArrangementPanel& arrangementPanelRef, PianoRollPanel& pianoRollPanelRef,
                             EventListComponent& eventListRef, TransportBarComponent& transportBarRef,
                             PlaybackEngine& playbackEngineRef, juce::Component& vblankOwnerRef)
    : arrangementPanel(arrangementPanelRef), pianoRollPanel(pianoRollPanelRef), eventList(eventListRef),
      transportBar(transportBarRef), playbackEngine(playbackEngineRef), vblankOwner(vblankOwnerRef)
{
    pianoRollPanel.getPianoRoll().onPlayheadMoved = [this](int tick)
    {
        transportBar.stopCountIn();
        playbackEngine.setPositionInTicks(tick);
        arrangementPanel.setPlayheadTick(tick);
        pianoRollPanel.getControllerLane().setPlayheadTick(tick);
        eventList.setPlayheadTick(tick);
        transportBar.updateDisplay();
    };
    arrangementPanel.onPlayheadMoved = [this](int tick)
    {
        transportBar.stopCountIn();
        playbackEngine.setPositionInTicks(tick);
        pianoRollPanel.setPlayheadTick(tick);
        eventList.setPlayheadTick(tick);
        transportBar.updateDisplay();
    };
    eventList.onEventSelected = [this](int tick)
    {
        transportBar.stopCountIn();
        playbackEngine.setPositionInTicks(tick);
        arrangementPanel.setPlayheadTick(tick);
        pianoRollPanel.getPianoRoll().setPlayheadTick(tick);
        transportBar.updateDisplay();
        arrangementPanel.scrollToPlayhead(tick);
        pianoRollPanel.scrollToPlayhead(tick);
    };
    transportBar.onPlayheadMoved = [this](double tick)
    {
        arrangementPanel.setPlayheadTick(tick);
        pianoRollPanel.getPianoRoll().setPlayheadTick(tick);
        pianoRollPanel.getControllerLane().setPlayheadTick(tick);
        eventList.setPlayheadTick(tick);
    };
    transportBar.onScrollToPlayhead = [this](int tick)
    {
        arrangementPanel.scrollToPlayhead(tick);
        pianoRollPanel.scrollToPlayhead(tick);
    };
    transportBar.onReturnToStart = [this]()
    {
        arrangementPanel.scrollToStart();
        pianoRollPanel.scrollToStart();
    };
    transportBar.onPlaybackStateChanged = [this](bool playing)
    {
        if (playing)
            vblankAttachment = std::make_unique<juce::VBlankAttachment>(&vblankOwner, [this]() { onVBlank(); });
        else
            vblankAttachment.reset();
    };
    transportBar.onLoopRegionChanged = [this](bool enabled, int startTick, int endTick)
    {
        arrangementPanel.setLoopRegion(enabled, startTick, endTick);
        pianoRollPanel.setLoopRegion(enabled, startTick, endTick);
    };
    arrangementPanel.onLoopRegionChanged = [this](int startTick, int endTick)
    {
        playbackEngine.setLoopRange(startTick, endTick);
        pianoRollPanel.setLoopRegion(playbackEngine.isLoopEnabled(), startTick, endTick);
    };
}

void PlayheadLinks::stopFollowing()
{
    vblankAttachment.reset();
}

void PlayheadLinks::onVBlank()
{
    double tick = playbackEngine.getCurrentTick();
    arrangementPanel.setPlayheadTick(tick);
    pianoRollPanel.getPianoRoll().setPlayheadTick(tick);
    pianoRollPanel.getControllerLane().setPlayheadTick(tick);
    eventList.setPlayheadTick(tick);
    transportBar.updateDisplay();
    arrangementPanel.scrollToPlayhead(static_cast<int>(tick));
    pianoRollPanel.scrollToPlayhead(static_cast<int>(tick));
}
