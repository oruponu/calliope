#pragma once

#include "model/clip/ClipContent.h"
#include "model/clip/ClipId.h"
#include "model/event/MidiEvent.h"
#include "model/event/MidiNote.h"
#include <memory>
#include <vector>

class MidiClip
{
public:
    MidiClip();
    MidiClip(int start, int length, int contentOffset, ClipContent content);

    ClipId getId() const;
    int getStart() const;
    int getLength() const;
    int getEnd() const;
    int getContentOffset() const;
    const ClipContent& getContent() const;

    int toSongTick(int contentTick) const;
    int toContentTick(int songTick) const;
    // Whether contentTick lies in [contentOffset, contentOffset + length).
    bool showsContentTick(int contentTick) const;
    MidiNote toSongNote(const MidiNote& note) const;
    MidiNote toContentNote(const MidiNote& note) const;
    MidiEvent toSongEvent(const MidiEvent& event) const;
    MidiEvent toContentEvent(const MidiEvent& event) const;
    // The content's events in song ticks, in content order.
    std::vector<MidiEvent> songEvents() const;
    std::vector<MidiEvent> toContentEvents(const std::vector<MidiEvent>& events) const;

    // Compares the content by value, not by whether it is shared.
    bool operator==(const MidiClip& other) const;

    // Copies that keep the clip's id.
    MidiClip withRange(int start, int length, int contentOffset) const;
    MidiClip withContent(ClipContent content) const;

private:
    friend class MidiSequence;
    friend class MidiTrack;
    // Copies the content first when another clip shares it.
    ClipContent& editContent();

    ClipId id{};
    int start = 0;
    int length = 0;
    int contentOffset = 0;
    // Shared between copies until one of them edits it.
    std::shared_ptr<ClipContent> content;
};
