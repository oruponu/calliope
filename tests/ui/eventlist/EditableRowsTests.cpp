#include "ui/eventlist/EditableRows.h"
#include <catch2/catch_test_macros.hpp>
#include <vector>

namespace
{
EventListItem itemOf(EventListItem::Kind kind)
{
    EventListItem item;
    item.kind = kind;
    return item;
}

EditedCell positionOf(int row)
{
    return {row, EditedColumn::Position};
}

EditedCell eventOf(int row)
{
    return {row, EditedColumn::Event};
}

EditedCell lengthOf(int row)
{
    return {row, EditedColumn::Length};
}

EditedCell valueOf(int row)
{
    return {row, EditedColumn::Value};
}
} // namespace

TEST_CASE("notes and channel events can be edited", "[ui][event-list]")
{
    for (const auto kind : {EventListItem::Note, EventListItem::ControlChange, EventListItem::ProgramChange,
                            EventListItem::PitchBend, EventListItem::ChannelPressure, EventListItem::KeyPressure})
        CHECK(EditableRows::isEditable(itemOf(kind), ClipId{}));
}

TEST_CASE("meta events, system exclusive messages, recorded rows and the draft note cannot be edited",
          "[ui][event-list]")
{
    auto recorded = itemOf(EventListItem::Note);
    recorded.isRecording = true;
    auto draft = itemOf(EventListItem::Note);
    draft.isDraft = true;
    for (const auto& item : {itemOf(EventListItem::Meta), itemOf(EventListItem::SysEx), recorded, draft})
        CHECK_FALSE(EditableRows::isEditable(item, ClipId{}));
}

TEST_CASE("only a note's, a control change's and a key pressure's event can be edited", "[ui][event-list]")
{
    auto recorded = itemOf(EventListItem::Note);
    recorded.isRecording = true;
    CHECK(EditableRows::isEventEditable(itemOf(EventListItem::Note), ClipId{}));
    CHECK(EditableRows::isEventEditable(itemOf(EventListItem::ControlChange), ClipId{}));
    CHECK(EditableRows::isEventEditable(itemOf(EventListItem::KeyPressure), ClipId{}));
    CHECK_FALSE(EditableRows::isEventEditable(itemOf(EventListItem::ProgramChange), ClipId{}));
    CHECK_FALSE(EditableRows::isEventEditable(itemOf(EventListItem::PitchBend), ClipId{}));
    CHECK_FALSE(EditableRows::isEventEditable(itemOf(EventListItem::ChannelPressure), ClipId{}));
    CHECK_FALSE(EditableRows::isEventEditable(recorded, ClipId{}));
}

TEST_CASE("only a note's length can be edited", "[ui][event-list]")
{
    auto draft = itemOf(EventListItem::Note);
    draft.isDraft = true;
    CHECK(EditableRows::isLengthEditable(itemOf(EventListItem::Note), ClipId{}));
    CHECK_FALSE(EditableRows::isLengthEditable(itemOf(EventListItem::PitchBend), ClipId{}));
    CHECK_FALSE(EditableRows::isLengthEditable(draft, ClipId{}));
}

TEST_CASE("a note's and a channel event's value can be edited", "[ui][event-list]")
{
    auto recorded = itemOf(EventListItem::ControlChange);
    recorded.isRecording = true;
    CHECK(EditableRows::isValueEditable(itemOf(EventListItem::Note), ClipId{}));
    CHECK(EditableRows::isValueEditable(itemOf(EventListItem::PitchBend), ClipId{}));
    CHECK_FALSE(EditableRows::isValueEditable(itemOf(EventListItem::Meta), ClipId{}));
    CHECK_FALSE(EditableRows::isValueEditable(recorded, ClipId{}));
}

TEST_CASE("a note goes through its position, event, length and value before the next row", "[ui][event-list]")
{
    const std::vector items{itemOf(EventListItem::Note), itemOf(EventListItem::Note)};
    CHECK(EditableRows::next(items, positionOf(0), false, ClipId{}) == eventOf(0));
    CHECK(EditableRows::next(items, eventOf(0), false, ClipId{}) == lengthOf(0));
    CHECK(EditableRows::next(items, lengthOf(0), false, ClipId{}) == valueOf(0));
    CHECK(EditableRows::next(items, valueOf(0), false, ClipId{}) == positionOf(1));
    CHECK(EditableRows::next(items, positionOf(1), true, ClipId{}) == valueOf(0));
    CHECK(EditableRows::next(items, valueOf(0), true, ClipId{}) == lengthOf(0));
    CHECK(EditableRows::next(items, lengthOf(0), true, ClipId{}) == eventOf(0));
    CHECK(EditableRows::next(items, eventOf(0), true, ClipId{}) == positionOf(0));
}

TEST_CASE("a control change and a key pressure go through their position, event and value before the next row",
          "[ui][event-list]")
{
    const std::vector items{itemOf(EventListItem::ControlChange), itemOf(EventListItem::KeyPressure)};
    CHECK(EditableRows::next(items, positionOf(0), false, ClipId{}) == eventOf(0));
    CHECK(EditableRows::next(items, eventOf(0), false, ClipId{}) == valueOf(0));
    CHECK(EditableRows::next(items, valueOf(0), false, ClipId{}) == positionOf(1));
    CHECK(EditableRows::next(items, positionOf(1), false, ClipId{}) == eventOf(1));
    CHECK(EditableRows::next(items, eventOf(1), false, ClipId{}) == valueOf(1));
    CHECK(EditableRows::next(items, valueOf(1), true, ClipId{}) == eventOf(1));
    CHECK(EditableRows::next(items, eventOf(1), true, ClipId{}) == positionOf(1));
    CHECK(EditableRows::next(items, positionOf(1), true, ClipId{}) == valueOf(0));
    CHECK(EditableRows::next(items, valueOf(0), true, ClipId{}) == eventOf(0));
    CHECK(EditableRows::next(items, eventOf(0), true, ClipId{}) == positionOf(0));
}

TEST_CASE("another channel event goes through its position and value before the next row", "[ui][event-list]")
{
    const std::vector items{itemOf(EventListItem::ProgramChange), itemOf(EventListItem::PitchBend)};
    CHECK(EditableRows::next(items, positionOf(0), false, ClipId{}) == valueOf(0));
    CHECK(EditableRows::next(items, valueOf(0), false, ClipId{}) == positionOf(1));
    CHECK(EditableRows::next(items, positionOf(1), true, ClipId{}) == valueOf(0));
    CHECK(EditableRows::next(items, valueOf(0), true, ClipId{}) == positionOf(0));
}

TEST_CASE("the next editable cell skips rows that cannot be edited", "[ui][event-list]")
{
    const std::vector items{itemOf(EventListItem::Note), itemOf(EventListItem::Meta), itemOf(EventListItem::PitchBend)};
    CHECK(EditableRows::next(items, valueOf(0), false, ClipId{}) == positionOf(2));
    CHECK(EditableRows::next(items, positionOf(2), true, ClipId{}) == valueOf(0));
}

TEST_CASE("there is no editable cell past the last one", "[ui][event-list]")
{
    const std::vector items{itemOf(EventListItem::SysEx), itemOf(EventListItem::Note), itemOf(EventListItem::SysEx)};
    CHECK_FALSE(EditableRows::next(items, valueOf(1), false, ClipId{}).has_value());
    CHECK_FALSE(EditableRows::next(items, positionOf(1), true, ClipId{}).has_value());
}

TEST_CASE("A row of another clip cannot be edited", "[ui][event-list]")
{
    auto note = itemOf(EventListItem::Note);
    note.clip = ClipId{1};
    CHECK_FALSE(EditableRows::isEditable(note, ClipId{2}));
    CHECK_FALSE(EditableRows::isEventEditable(note, ClipId{2}));
    CHECK_FALSE(EditableRows::isLengthEditable(note, ClipId{2}));
    CHECK_FALSE(EditableRows::isValueEditable(note, ClipId{2}));
    CHECK(EditableRows::isEditable(note, ClipId{1}));
    CHECK(EditableRows::isEventEditable(note, ClipId{1}));
    CHECK(EditableRows::isLengthEditable(note, ClipId{1}));
    CHECK(EditableRows::isValueEditable(note, ClipId{1}));
}

TEST_CASE("The next editable cell skips rows of other clips", "[ui][event-list]")
{
    auto own = itemOf(EventListItem::Note);
    own.clip = ClipId{1};
    auto other = itemOf(EventListItem::Note);
    other.clip = ClipId{2};
    const std::vector items{own, other, own};
    CHECK(EditableRows::next(items, valueOf(0), false, ClipId{1}) == positionOf(2));
    CHECK(EditableRows::next(items, positionOf(2), true, ClipId{1}) == valueOf(0));
}
