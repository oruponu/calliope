#include "model/clip/MidiClip.h"
#include <utility>

MidiClip::MidiClip() : content(std::make_shared<ClipContent>()) {}

MidiClip::MidiClip(int startTick, int lengthTicks, int offset, ClipContent initialContent)
    : start(startTick), length(lengthTicks), contentOffset(offset),
      content(std::make_shared<ClipContent>(std::move(initialContent)))
{
}

ClipId MidiClip::getId() const
{
    return id;
}

int MidiClip::getStart() const
{
    return start;
}

int MidiClip::getLength() const
{
    return length;
}

int MidiClip::getEnd() const
{
    return start + length;
}

int MidiClip::getContentOffset() const
{
    return contentOffset;
}

const ClipContent& MidiClip::getContent() const
{
    return *content;
}

int MidiClip::toSongTick(int contentTick) const
{
    return start + (contentTick - contentOffset);
}

int MidiClip::toContentTick(int songTick) const
{
    return contentOffset + (songTick - start);
}

bool MidiClip::showsContentTick(int contentTick) const
{
    return contentTick >= contentOffset && contentTick < contentOffset + length;
}

MidiNote MidiClip::toSongNote(const MidiNote& note) const
{
    auto moved = note;
    moved.startTick = toSongTick(note.startTick);
    return moved;
}

MidiNote MidiClip::toContentNote(const MidiNote& note) const
{
    auto moved = note;
    moved.startTick = toContentTick(note.startTick);
    return moved;
}

MidiEvent MidiClip::toSongEvent(const MidiEvent& event) const
{
    auto moved = event;
    moved.tick = toSongTick(event.tick);
    return moved;
}

MidiEvent MidiClip::toContentEvent(const MidiEvent& event) const
{
    auto moved = event;
    moved.tick = toContentTick(event.tick);
    return moved;
}

std::vector<MidiEvent> MidiClip::songEvents() const
{
    std::vector<MidiEvent> events;
    events.reserve(content->events.size());
    for (const auto& event : content->events)
        events.push_back(toSongEvent(event));
    return events;
}

std::vector<MidiEvent> MidiClip::toContentEvents(const std::vector<MidiEvent>& events) const
{
    std::vector<MidiEvent> converted;
    converted.reserve(events.size());
    for (const auto& event : events)
        converted.push_back(toContentEvent(event));
    return converted;
}

bool MidiClip::operator==(const MidiClip& other) const
{
    return id == other.id && start == other.start && length == other.length && contentOffset == other.contentOffset &&
           *content == *other.content;
}

MidiClip MidiClip::withRange(int newStart, int newLength, int newContentOffset) const
{
    auto copy = *this;
    copy.start = newStart;
    copy.length = newLength;
    copy.contentOffset = newContentOffset;
    return copy;
}

MidiClip MidiClip::withContent(ClipContent newContent) const
{
    auto copy = *this;
    copy.content = std::make_shared<ClipContent>(std::move(newContent));
    return copy;
}

ClipContent& MidiClip::editContent()
{
    if (content.use_count() > 1)
        content = std::make_shared<ClipContent>(*content);
    return *content;
}
