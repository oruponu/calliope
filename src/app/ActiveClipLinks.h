#pragma once

#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include "model/track/TrackId.h"
#include "session/ActiveClips.h"
#include <functional>
#include <juce_events/juce_events.h>
#include <map>

class EventListComponent;
class PianoRollPanel;

// Passes the active track's active clip to the piano roll panel and the event list. Sequence changes resolve it again
// on the next message loop pass: track edits notify inside the undoable action, before the track list has re-pointed
// its active index.
class ActiveClipLinks : private MidiSequence::Listener, private juce::AsyncUpdater
{
public:
    // Sets the piano roll's and the controller lane's onActiveClipRequested.
    ActiveClipLinks(MidiSequence& sequence, PianoRollPanel& pianoRollPanel, EventListComponent& eventList,
                    std::function<int()> activeTrackIndex, std::function<int()> playheadTick);
    ~ActiveClipLinks() override;

    ActiveClipLinks(const ActiveClipLinks&) = delete;
    ActiveClipLinks& operator=(const ActiveClipLinks&) = delete;

    void activeTrackChanged();
    // Makes the clip the active track's active clip.
    void requestActiveClip(ClipId clip);
    // Makes the active track's recorded clip its active clip, so the recorded notes stay editable.
    void recordedClipsAdded(const std::map<TrackId, ClipId>& addedClips);

private:
    void notesChanged(int trackIndex) override;
    void tracksChanged() override;
    void sequenceReset() override;
    void handleAsyncUpdate() override;
    void update();

    MidiSequence& sequence;
    PianoRollPanel& pianoRollPanel;
    EventListComponent& eventList;
    std::function<int()> activeTrackIndex;
    std::function<int()> playheadTick;
    ActiveClips clips;
    ClipId shownClip;
};
