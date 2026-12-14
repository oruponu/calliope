#include "ui/eventlist/EventListItems.h"
#include "model/controller/ControllerPointConversion.h"
#include <algorithm>
#include <iterator>
#include <numeric>
#include <ranges>
#include <utility>

namespace
{
EventListItem noteItem(const MidiNote& note, int trackIndex, int sourceIndex)
{
    EventListItem item;
    item.kind = EventListItem::Note;
    item.tick = note.startTick;
    item.trackIndex = trackIndex;
    item.sourceIndex = sourceIndex;
    item.noteNumber = note.noteNumber;
    item.duration = note.duration;
    item.velocity = note.velocity;
    return item;
}

EventListItem eventItem(const MidiEvent& event, int trackIndex, int sourceIndex)
{
    EventListItem item;
    item.tick = event.tick;
    item.trackIndex = trackIndex;
    item.sourceIndex = sourceIndex;
    item.data1 = event.data1;
    item.data2 = event.data2;

    switch (event.type)
    {
    case MidiEvent::Type::ControlChange:
        item.kind = EventListItem::ControlChange;
        break;
    case MidiEvent::Type::ProgramChange:
        item.kind = EventListItem::ProgramChange;
        break;
    case MidiEvent::Type::PitchBend:
        item.kind = EventListItem::PitchBend;
        break;
    case MidiEvent::Type::ChannelPressure:
        item.kind = EventListItem::ChannelPressure;
        break;
    case MidiEvent::Type::KeyPressure:
        item.kind = EventListItem::KeyPressure;
        break;
    }
    return item;
}

EventListItem sysExItem(const SysExEvent& sysEx, int trackIndex, int sourceIndex)
{
    EventListItem item;
    item.kind = EventListItem::SysEx;
    item.tick = sysEx.tick;
    item.trackIndex = trackIndex;
    item.sourceIndex = sourceIndex;
    item.sysExData = sysEx.data;
    return item;
}

EventListItem metaItem(const MetaEvent& event, int trackIndex, int sourceIndex)
{
    EventListItem item;
    item.kind = EventListItem::Meta;
    item.tick = event.tick;
    item.trackIndex = trackIndex;
    item.sourceIndex = sourceIndex;
    item.data1 = event.type;
    item.metaData = event.data;
    return item;
}
} // namespace

std::vector<EventListItem> EventListItems::build(const MidiSequence& sequence, int activeTrack, ClipId activeClip,
                                                 const RecordingLayer* layer, const NoteDragPreview& preview)
{
    const auto shown = [&preview](const NoteRef& ref, const MidiNote& note) -> const MidiNote&
    {
        const auto it = preview.changedNotes.find(ref);
        return it == preview.changedNotes.end() ? note : it->second;
    };

    std::vector<EventListItem> items;
    if (activeTrack < 0 || activeTrack >= sequence.getNumTracks())
        return items;

    const auto& track = sequence.getTrack(activeTrack);
    const auto& metaEvents = track.getMetaEvents();
    for (int i = 0; i < static_cast<int>(metaEvents.size()); ++i)
        items.push_back(metaItem(metaEvents[static_cast<size_t>(i)], activeTrack, i));
    const auto& sysExEvents = track.getSysExEvents();
    for (int i = 0; i < static_cast<int>(sysExEvents.size()); ++i)
        items.push_back(sysExItem(sysExEvents[static_cast<size_t>(i)], activeTrack, i));

    const auto& dragged = preview.draggedEvents;
    for (const auto& clip : track.getClips())
    {
        const ClipId clipId = clip.getId();
        const auto shows = [&clip](int tick) { return tick >= clip.getStart() && tick < clip.getEnd(); };
        const auto& clipNotes = clip.getContent().notes;
        for (int i = 0; i < static_cast<int>(clipNotes.size()); ++i)
        {
            const auto songNote = clip.toSongNote(clipNotes[static_cast<size_t>(i)]);
            if (!shows(songNote.startTick))
                continue;
            auto item = noteItem(shown({activeTrack, clipId, i}, songNote), activeTrack, i);
            item.clip = clipId;
            items.push_back(item);
        }

        const bool isDragged = clipId == activeClip && dragged.has_value() && dragged->trackIndex == activeTrack;
        const auto events = isDragged ? dragged->events : clip.songEvents();
        const auto unsent = unsentControllerPoints(events);
        for (int i = 0; i < static_cast<int>(events.size()); ++i)
        {
            const auto& event = events[static_cast<size_t>(i)];
            if (unsent[static_cast<size_t>(i)] || (!isDragged && !shows(event.tick)))
                continue;
            auto item = eventItem(event, activeTrack, i);
            item.clip = clipId;
            items.push_back(item);
        }
    }

    if (layer != nullptr)
    {
        const auto& take = layer->getTake();
        if (const auto recorded = take.find(track.getId()); recorded != take.end())
        {
            for (const auto& event : recorded->second.events)
            {
                auto item = eventItem(event, activeTrack, -1);
                item.isRecording = true;
                items.push_back(item);
            }
            const auto& notes = recorded->second.notes;
            const auto& ids = recorded->second.noteIds;
            for (size_t i = 0; i < notes.size() && i < ids.size(); ++i)
            {
                auto item = noteItem(shown({activeTrack, ClipId{}, ids[i], NoteLayer::Recording}, notes[i]),
                                     activeTrack, ids[i]);
                item.isRecording = true;
                items.push_back(item);
            }
        }
    }

    if (const auto& draft = preview.draftNote; draft.has_value() && draft->trackIndex == activeTrack)
    {
        auto item = noteItem(draft->note, draft->trackIndex, -1);
        item.isDraft = true;
        items.push_back(item);
    }

    std::stable_sort(items.begin(), items.end(),
                     [](const EventListItem& a, const EventListItem& b)
                     {
                         if (a.tick != b.tick)
                             return a.tick < b.tick;
                         return a.kind < b.kind;
                     });
    return items;
}

NoteRef EventListItems::noteRefOf(const EventListItem& item)
{
    return {item.trackIndex, item.clip, item.sourceIndex,
            item.isRecording ? NoteLayer::Recording : NoteLayer::Sequence};
}

int EventListItems::playheadRow(const std::vector<EventListItem>& items, double tick)
{
    if (items.empty())
        return -1;

    auto it = std::upper_bound(items.begin(), items.end(), static_cast<int>(tick),
                               [](int t, const EventListItem& item) { return t < item.tick; });
    if (it == items.begin())
        return 0;

    --it;
    if (tick == static_cast<double>(it->tick))
    {
        auto first = std::lower_bound(items.begin(), it, it->tick,
                                      [](const EventListItem& item, int t) { return item.tick < t; });
        return static_cast<int>(std::distance(items.begin(), first));
    }
    return static_cast<int>(std::distance(items.begin(), it));
}

bool EventListItems::isSameEvent(const EventListItem& a, const EventListItem& b)
{
    return a.kind != EventListItem::Note && a.kind == b.kind && a.trackIndex == b.trackIndex && a.clip == b.clip &&
           a.tick == b.tick && a.data1 == b.data1 && a.data2 == b.data2 && a.metaData == b.metaData &&
           a.sysExData == b.sysExData && a.isRecording == b.isRecording;
}

std::vector<int> EventListItems::reselectedRows(const std::vector<EventListItem>& before,
                                                const std::vector<int>& selected,
                                                const std::vector<EventListItem>& after)
{
    std::set<NoteRef> notes;
    // Each selected event with how many equal events come before it.
    std::vector<std::pair<EventListItem, int>> events;
    for (const int row : selected)
    {
        if (row < 0 || row >= static_cast<int>(before.size()))
            continue;
        const auto& item = before[static_cast<size_t>(row)];
        if (item.isDraft)
            continue;
        if (item.kind == EventListItem::Note)
        {
            notes.insert(noteRefOf(item));
            continue;
        }
        const auto earlier = std::ranges::subrange(before.begin(), before.begin() + row);
        const auto rank =
            std::ranges::count_if(earlier, [&item](const EventListItem& other) { return isSameEvent(item, other); });
        events.push_back({item, static_cast<int>(rank)});
    }

    std::vector<int> rows;
    for (int row = 0; row < static_cast<int>(after.size()); ++row)
    {
        const auto& item = after[static_cast<size_t>(row)];
        if (item.kind == EventListItem::Note && notes.contains(noteRefOf(item)))
            rows.push_back(row);
    }
    for (const auto& [event, rank] : events)
    {
        int seen = 0;
        for (int row = 0; row < static_cast<int>(after.size()); ++row)
        {
            if (!isSameEvent(event, after[static_cast<size_t>(row)]))
                continue;
            if (seen++ == rank)
            {
                rows.push_back(row);
                break;
            }
        }
    }
    std::ranges::sort(rows);
    return rows;
}

std::optional<int> EventListItems::focusRow(const std::vector<EventListItem>& items, const NoteDragPreview& preview,
                                            ClipId activeClip)
{
    if (const auto& dragged = preview.draggedEvents)
    {
        if (const auto grabbedRows = eventRows(items, activeClip, {dragged->grabbed}); !grabbedRows.empty())
            return grabbedRows.front();
        const auto rows = draggedRows(items, preview, activeClip);
        if (rows.empty())
            return std::nullopt;
        return rows.front();
    }

    const auto it =
        std::ranges::find_if(items,
                             [&preview](const EventListItem& item)
                             {
                                 if (item.kind != EventListItem::Note)
                                     return false;
                                 if (preview.draftNote.has_value())
                                     return item.isDraft;
                                 return preview.focus.isValid() && !item.isDraft && noteRefOf(item) == preview.focus;
                             });
    if (it == items.end())
        return std::nullopt;
    return static_cast<int>(it - items.begin());
}

std::vector<int> EventListItems::eventRows(const std::vector<EventListItem>& items, ClipId clip,
                                           const std::set<int>& eventIndices)
{
    std::vector<int> rows;
    for (int row = 0; row < static_cast<int>(items.size()); ++row)
    {
        const auto& item = items[static_cast<size_t>(row)];
        if (item.kind != EventListItem::Meta && item.kind != EventListItem::SysEx && item.kind != EventListItem::Note &&
            !item.isRecording && item.clip == clip && eventIndices.contains(item.sourceIndex))
            rows.push_back(row);
    }
    return rows;
}

std::vector<int> EventListItems::draggedRows(const std::vector<EventListItem>& items, const NoteDragPreview& preview,
                                             ClipId activeClip)
{
    if (!preview.draggedEvents.has_value())
        return {};
    return eventRows(items, activeClip, preview.draggedEvents->dragged);
}

std::optional<int> EventListItems::rowOf(const std::vector<EventListItem>& items, const EventListItem& item)
{
    if (item.kind != EventListItem::Note)
    {
        const auto rows = eventRows(items, item.clip, {item.sourceIndex});
        if (rows.empty())
            return std::nullopt;
        return rows.front();
    }

    const auto ref = noteRefOf(item);
    const auto it =
        std::ranges::find_if(items, [&ref](const EventListItem& row)
                             { return row.kind == EventListItem::Note && !row.isDraft && noteRefOf(row) == ref; });
    if (it == items.end())
        return std::nullopt;
    return static_cast<int>(it - items.begin());
}

std::vector<EventListItem> EventListItems::withRowAt(std::vector<EventListItem> items, const EventListItem& item,
                                                     int row)
{
    const auto from = rowOf(items, item);
    if (!from)
        return items;
    auto moved = std::move(items[static_cast<size_t>(*from)]);
    items.erase(items.begin() + *from);
    const auto to = std::clamp(row, 0, static_cast<int>(items.size()));
    items.insert(items.begin() + to, std::move(moved));
    return items;
}

std::optional<ControllerKind> EventListItems::controllerOf(const EventListItem& item)
{
    if (item.isRecording)
        return std::nullopt;
    if (item.kind == EventListItem::ControlChange)
        return ControllerKind::controlChange(item.data1);
    if (item.kind == EventListItem::PitchBend)
        return ControllerKind::pitchBend();
    if (item.kind == EventListItem::ProgramChange)
        return ControllerKind::programChange();
    return std::nullopt;
}

std::set<int> EventListItems::sameControllerEvents(const std::vector<EventListItem>& items,
                                                   const std::vector<int>& selectedRows, int clickedRow)
{
    if (clickedRow < 0 || clickedRow >= static_cast<int>(items.size()))
        return {};
    const auto& clicked = items[static_cast<size_t>(clickedRow)];
    const auto kind = controllerOf(clicked);
    if (!kind)
        return {};

    std::set<int> events;
    for (const int row : selectedRows)
    {
        if (row < 0 || row >= static_cast<int>(items.size()))
            continue;
        const auto& item = items[static_cast<size_t>(row)];
        if (item.trackIndex == clicked.trackIndex && item.clip == clicked.clip && controllerOf(item) == kind)
            events.insert(item.sourceIndex);
    }
    return events;
}

std::vector<int> EventListItems::rowsOfClip(const std::vector<EventListItem>& items, const std::vector<int>& rows,
                                            ClipId clip)
{
    std::vector<int> kept;
    for (const int row : rows)
        if (row >= 0 && row < static_cast<int>(items.size()) &&
            (items[static_cast<size_t>(row)].clip == clip || items[static_cast<size_t>(row)].clip == ClipId{}))
            kept.push_back(row);
    return kept;
}

ClipId EventListItems::clipOfRow(const std::vector<EventListItem>& items, int row, ClipId activeClip)
{
    if (row < 0 || row >= static_cast<int>(items.size()))
        return activeClip;
    const ClipId clip = items[static_cast<size_t>(row)].clip;
    return clip != ClipId{} ? clip : activeClip;
}

std::vector<int> EventListItems::allRowsOfClip(const std::vector<EventListItem>& items, ClipId clip)
{
    std::vector<int> rows(items.size());
    std::iota(rows.begin(), rows.end(), 0);
    return rowsOfClip(items, rows, clip);
}
