#pragma once

#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include "model/track/TrackId.h"
#include "session/ActiveClips.h"
#include <functional>
#include <juce_events/juce_events.h>
#include <map>

class ArrangementPanel;
class EventListComponent;
class PianoRollPanel;

// Passes the active track's active clip to the piano roll panel, the event list and the arrangement. Sequence changes
// resolve it again on the next message loop pass: track edits notify inside the undoable action, before the track list
// has re-pointed its active index.
class ActiveClipLinks : private MidiSequence::Listener, private juce::AsyncUpdater
{
public:
    // Sets the piano roll's, the controller lane's, the event list's and the arrangement's onActiveClipRequested.
    ActiveClipLinks(MidiSequence& sequence, PianoRollPanel& pianoRollPanel, EventListComponent& eventList,
                    ArrangementPanel& arrangementPanel, std::function<int()> activeTrackIndex,
                    std::function<int()> playheadTick);
    ~ActiveClipLinks() override;

    ActiveClipLinks(const ActiveClipLinks&) = delete;
    ActiveClipLinks& operator=(const ActiveClipLinks&) = delete;

    void activeTrackChanged();
    // Makes the clip its track's active clip, which the piano roll shows once that track is active.
    void requestActiveClip(ClipId clip);
    // Makes the active track's recorded clip its active clip, so the recorded notes stay editable.
    void recordedClipsAdded(const std::map<TrackId, ClipId>& addedClips);

private:
    void notesChanged(int trackIndex) override;
    void tracksChanged() override;
    void sequenceReset() override;
    void handleAsyncUpdate() override;
    // An editor's request also selects the clip alone in the arrangement, so the arrangement shows what is being
    // edited.
    void requestActiveClipFromEditor(ClipId clip);
    void update();

    MidiSequence& sequence;
    PianoRollPanel& pianoRollPanel;
    EventListComponent& eventList;
    ArrangementPanel& arrangementPanel;
    std::function<int()> activeTrackIndex;
    std::function<int()> playheadTick;
    ActiveClips clips;
    ClipId shownClip;
};
