#pragma once

#include "model/SequenceContents.h"
#include "model/TimedContents.h"
#include "model/clip/ClipId.h"
#include "model/clip/ClipLimits.h"
#include "model/clip/MidiClip.h"
#include "model/event/MetaEvent.h"
#include "model/harmony/ChordChange.h"
#include "model/harmony/KeySignatureChange.h"
#include "model/timeline/TimelineMap.h"
#include "model/track/MidiTrack.h"
#include "model/track/TrackId.h"
#include <cstdint>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

class MidiSequence
{
public:
    struct Listener
    {
        virtual ~Listener() = default;
        virtual void notesChanged([[maybe_unused]] int trackIndex) {}
        virtual void tracksChanged() {}
        virtual void tempoChanged() {}
        virtual void timelineMetadataChanged() {}
        virtual void sequenceReset() {}
    };

    // Holds notifications until the outermost batch ends, then sends each kind once.
    class ChangeBatch
    {
    public:
        explicit ChangeBatch(MidiSequence& sequenceRef);
        ~ChangeBatch();

        ChangeBatch(const ChangeBatch&) = delete;
        ChangeBatch& operator=(const ChangeBatch&) = delete;

    private:
        MidiSequence& sequence;
    };

    MidiSequence() = default;
    MidiSequence(const MidiSequence&) = delete;
    MidiSequence& operator=(const MidiSequence&) = delete;
    MidiSequence(MidiSequence&&) = delete;
    MidiSequence& operator=(MidiSequence&&) = delete;

    void addListener(Listener* listener);
    void removeListener(Listener* listener);

    void replaceContents(SequenceContents contents);

    const MidiTrack& addTrack(MidiTrack track = {});
    const MidiTrack& addTrackAt(int index, MidiTrack track = {});
    void insertTrack(int index, const MidiTrack& track);
    void removeTrack(int index);
    void reorderTracks(const std::vector<int>& order);

    const MidiTrack& getTrack(int index) const;
    int getNumTracks() const;
    bool isAnySolo() const;
    int indexOf(TrackId id) const;
    TrackId resolveRouteTarget(int index) const;

    void setTrackMuted(int index, bool muted);
    void setTrackSolo(int index, bool solo);
    void setTrackName(int index, const std::string& name);
    void setTrackChannel(int index, int channel);
    void setTrackOutputDestination(int index, MidiTrack::OutputDestination destination);
    void setTrackRouteTarget(int index, std::optional<TrackId> target);
    void setTrackPluginAssignment(int index, std::shared_ptr<const PluginAssignment> assignment);

    struct ClipLocation
    {
        int trackIndex;
        int clipIndex;
    };
    std::optional<ClipLocation> locate(ClipId id) const;
    const MidiClip& getClip(ClipId id) const; // asserts it exists

    // Song ticks. Each grows the clip to cover its content (see ClipCoverage::covering), but not into the clips before
    // and after it, and notifies notesChanged for its track.
    int addNote(ClipId clip, const MidiNote& note); // returns the note's index in the content
    void insertNote(ClipId clip, int noteIndex, const MidiNote& note);
    void removeNote(ClipId clip, int noteIndex);
    void setNote(ClipId clip, int noteIndex, const MidiNote& note);
    void insertEvent(ClipId clip, int eventIndex, const MidiEvent& event);
    void removeEvent(ClipId clip, int eventIndex);
    void setEvents(ClipId clip, std::vector<MidiEvent> events);

    // Gives the clip a fresh id and a range covering its content, even over other clips.
    ClipId addClip(int trackIndex, MidiClip clip);
    // Puts back a clip with its own id, as undo and redo do.
    void insertClip(int trackIndex, const MidiClip& clip);
    MidiClip removeClip(ClipId clip);
    // Replaces the clip of the same id with this copy of it.
    void restoreClip(const MidiClip& clip);

    const TimelineMap& getTimeline() const;
    void setTempoChanges(std::vector<TempoChange> changes);
    void setTimeSignatureChanges(std::vector<TimeSignatureChange> changes);

    KeySignatureChange getKeySignatureAt(int tick) const;
    const std::vector<KeySignatureChange>& getKeySignatureChanges() const;
    void setKeySignatureChanges(std::vector<KeySignatureChange> changes);
    const std::vector<ChordChange>& getChordChanges() const;
    void setChordChanges(std::vector<ChordChange> changes);
    const std::vector<MetaEvent>& getMetaEvents() const;

    TimedContents getTimedContents() const;
    // Replaces each listed track's clips whole: a clip keeps its id, and one with an empty id gets a fresh one.
    // Clips that differ from the current ones grow to cover their content.
    void setTimedContents(const TimedContents& contents);
    // Puts back contents taken by getTimedContents exactly as they were.
    void restoreTimedContents(const TimedContents& contents);

private:
    struct PendingNotifications
    {
        std::set<int> noteTracks;
        bool tracks = false;
        bool trackStructure = false;
        bool tempo = false;
        bool timelineMetadata = false;
        bool reset = false;
    };

    // Gives the track's clips fresh ids and ranges that cover their content.
    void adoptClips(MidiTrack& track);
    void coverClips(MidiTrack& track);
    template <typename ReplaceClips>
    void replaceTimedContents(const TimedContents& contents, ReplaceClips replaceClips);
    void cover(MidiClip& clip, const ClipLimits& limits) const;
    static void sortClips(MidiTrack& track);
    template <typename Edit> void editClip(ClipId clip, Edit edit);

    void notifyNotesChanged(int trackIndex);
    void notifyTracksChanged();
    void notifyTempoChanged();
    void notifyTimelineMetadataChanged();
    void notifySequenceReset();

    void notifyTrackStructureChanged();
    void flushPendingNotifications();
    template <typename Callback> void forEachListener(Callback callback);

    std::vector<MidiTrack> tracks;
    TimelineMap timeline;
    std::vector<KeySignatureChange> keySignatureChanges;
    std::vector<ChordChange> chordChanges;
    std::vector<MetaEvent> metaEvents;
    std::vector<Listener*> listeners;
    std::uint32_t nextTrackId = 1;
    std::uint32_t nextClipId = 1;
    int batchDepth = 0;
    PendingNotifications pending;
};
