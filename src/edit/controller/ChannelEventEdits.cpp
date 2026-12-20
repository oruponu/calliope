#include "edit/controller/ChannelEventEdits.h"
#include "model/controller/ControllerPointConversion.h"
#include <algorithm>
#include <optional>
#include <utility>

namespace
{
bool sameIgnoringRamp(MidiEvent a, MidiEvent b)
{
    a.ramp = b.ramp = false;
    return a == b;
}

// convertStepsToPoints only puts hold points in, each just before its step and at another value than the step.
int indexAfterConversion(const std::vector<MidiEvent>& steps, const std::vector<MidiEvent>& points, int stepIndex)
{
    int step = 0;
    for (int i = 0; i < static_cast<int>(points.size()); ++i)
    {
        if (!sameIgnoringRamp(points[static_cast<size_t>(i)], steps[static_cast<size_t>(step)]))
            continue;
        if (step == stepIndex)
            return i;
        ++step;
    }
    return -1;
}

struct TakenStep
{
    MidiEvent event;
    std::vector<MidiEvent> others;
};

// One event and the others, all as steps, so that the hold points of every step are made again from the values before
// them once the event is put somewhere. None for a hold point or an index out of range.
std::optional<TakenStep> takeStep(const std::vector<MidiEvent>& events, int index)
{
    if (index < 0 || index >= static_cast<int>(events.size()))
        return std::nullopt;
    const auto holds = unsentControllerPoints(events);
    if (holds[static_cast<size_t>(index)])
        return std::nullopt;

    auto steps = convertHoldsToSteps(events);
    const auto step = steps.begin() + (index - std::count(holds.begin(), holds.begin() + index, true));
    const auto event = *step;
    steps.erase(step);
    return TakenStep{event, std::move(steps)};
}

ControllerPointEditResult insertStep(std::vector<MidiEvent> steps, const MidiEvent& event)
{
    const auto at = steps.insert(std::ranges::upper_bound(steps, event.tick, {}, &MidiEvent::tick), event);
    const int stepIndex = static_cast<int>(at - steps.begin());
    auto points = convertStepsToPoints(steps);
    const int inserted = indexAfterConversion(steps, points, stepIndex);
    return {std::move(points), {inserted}};
}

// Changes one event as a step, so the hold points of every step are made again from the values before them. A change
// that makes the event a hold point is not made: the event list leaves hold points out and could not follow it.
template <typename Change>
ControllerPointEditResult changeStep(const std::vector<MidiEvent>& before, int index, Change change)
{
    if (index < 0 || index >= static_cast<int>(before.size()))
        return {before, {}};
    const auto holds = unsentControllerPoints(before);
    if (holds[static_cast<size_t>(index)])
        return {before, {}};

    auto steps = convertHoldsToSteps(before);
    const auto stepIndex = index - static_cast<int>(std::count(holds.begin(), holds.begin() + index, true));
    change(steps[static_cast<size_t>(stepIndex)]);

    auto points = convertStepsToPoints(steps);
    const int changed = indexAfterConversion(steps, points, stepIndex);
    if (unsentControllerPoints(points)[static_cast<size_t>(changed)])
        return {before, {}};
    return {std::move(points), {changed}};
}
} // namespace

ControllerPointEditResult ChannelEventEdits::moveTo(const std::vector<MidiEvent>& before, int index, int tick)
{
    auto taken = takeStep(before, index);
    if (!taken)
        return {before, {}};
    taken->event.tick = std::max(0, tick);
    return insertStep(std::move(taken->others), taken->event);
}

std::optional<MidiEvent> ChannelEventEdits::asStep(const std::vector<MidiEvent>& events, int index)
{
    const auto taken = takeStep(events, index);
    return taken ? std::optional{taken->event} : std::nullopt;
}

std::vector<MidiEvent> ChannelEventEdits::remove(const std::vector<MidiEvent>& before, int index)
{
    const auto taken = takeStep(before, index);
    return taken ? convertStepsToPoints(taken->others) : before;
}

ControllerPointEditResult ChannelEventEdits::insert(const std::vector<MidiEvent>& before, const MidiEvent& event)
{
    return insertStep(convertHoldsToSteps(before), event);
}

ControllerPointEditResult ChannelEventEdits::setValue(const std::vector<MidiEvent>& before, int index, int value)
{
    return changeStep(before, index,
                      [value](MidiEvent& event)
                      {
                          const bool inData2 = event.type == MidiEvent::Type::ControlChange ||
                                               event.type == MidiEvent::Type::KeyPressure;
                          (inData2 ? event.data2 : event.data1) = value;
                      });
}

ControllerPointEditResult ChannelEventEdits::setControllerNumber(const std::vector<MidiEvent>& before, int index,
                                                                 int number)
{
    if (index < 0 || index >= static_cast<int>(before.size()) ||
        before[static_cast<size_t>(index)].type != MidiEvent::Type::ControlChange)
        return {before, {}};
    return changeStep(before, index, [number](MidiEvent& event) { event.data1 = number; });
}

ControllerPointEditResult ChannelEventEdits::setNoteNumber(const std::vector<MidiEvent>& before, int index, int number)
{
    if (index < 0 || index >= static_cast<int>(before.size()) ||
        before[static_cast<size_t>(index)].type != MidiEvent::Type::KeyPressure)
        return {before, {}};
    return changeStep(before, index, [number](MidiEvent& event) { event.data1 = number; });
}
