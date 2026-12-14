#include "app/ActiveClipLinks.h"
#include "ui/arrangement/ArrangementPanel.h"
#include "ui/eventlist/EventListComponent.h"
#include "ui/pianoroll/PianoRollPanel.h"
#include <utility>

ActiveClipLinks::ActiveClipLinks(MidiSequence& sequenceRef, PianoRollPanel& pianoRollPanelRef,
                                 EventListComponent& eventListRef, ArrangementPanel& arrangementPanelRef,
                                 std::function<int()> activeTrackIndexSource, std::function<int()> playheadTickSource)
    : sequence(sequenceRef), pianoRollPanel(pianoRollPanelRef), eventList(eventListRef),
      arrangementPanel(arrangementPanelRef), activeTrackIndex(std::move(activeTrackIndexSource)),
      playheadTick(std::move(playheadTickSource))
{
    sequence.addListener(this);
    pianoRollPanel.getPianoRoll().onActiveClipRequested = [this](ClipId clip) { requestActiveClipFromEditor(clip); };
    pianoRollPanel.getControllerLane().onActiveClipRequested = [this](ClipId clip)
    { requestActiveClipFromEditor(clip); };
    eventList.onActiveClipRequested = [this](ClipId clip) { requestActiveClipFromEditor(clip); };
    arrangementPanel.onActiveClipRequested = [this](ClipId clip) { requestActiveClip(clip); };
    triggerAsyncUpdate();
}

ActiveClipLinks::~ActiveClipLinks()
{
    sequence.removeListener(this);
    cancelPendingUpdate();
}

void ActiveClipLinks::activeTrackChanged()
{
    update();
}

void ActiveClipLinks::requestActiveClip(ClipId clip)
{
    clips.remember(sequence, clip);
    update();
}

void ActiveClipLinks::requestActiveClipFromEditor(ClipId clip)
{
    const ClipId before = shownClip;
    requestActiveClip(clip);
    if (shownClip != before && shownClip == clip)
        arrangementPanel.selectOnlyClip(clip);
}

void ActiveClipLinks::recordedClipsAdded(const std::map<TrackId, ClipId>& addedClips)
{
    const int index = activeTrackIndex();
    if (index < 0 || index >= sequence.getNumTracks())
        return;
    if (const auto it = addedClips.find(sequence.getTrack(index).getId()); it != addedClips.end())
        requestActiveClip(it->second);
}

void ActiveClipLinks::notesChanged(int)
{
    triggerAsyncUpdate();
}

void ActiveClipLinks::tracksChanged()
{
    triggerAsyncUpdate();
}

void ActiveClipLinks::sequenceReset()
{
    // A loaded song may reuse the track ids.
    clips = {};
    triggerAsyncUpdate();
}

void ActiveClipLinks::handleAsyncUpdate()
{
    update();
}

void ActiveClipLinks::update()
{
    const int index = activeTrackIndex();
    const bool hasTrack = index >= 0 && index < sequence.getNumTracks();
    const ClipId clip = hasTrack ? clips.resolve(sequence, index, playheadTick()) : ClipId{};
    if (clip == shownClip)
        return;
    shownClip = clip;
    // The piano roll keeps the notes that are still editable, and the event list then takes that selection.
    eventList.setActiveClip(clip);
    pianoRollPanel.setActiveClip(clip);
    arrangementPanel.setActiveClip(clip);
    eventList.setSelectedNotes(pianoRollPanel.getPianoRoll().getSelectedNotes());
}
