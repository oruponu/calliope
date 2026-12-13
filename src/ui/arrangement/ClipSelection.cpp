#include "ui/arrangement/ClipSelection.h"

ClipPress pressClip(const std::set<ClipId>& current, ClipId clip, bool commandDown)
{
    if (commandDown)
    {
        auto selected = current;
        if (selected.erase(clip) > 0)
            return {selected, false, false};
        selected.insert(clip);
        return {selected, false, true};
    }
    if (current.contains(clip) && current.size() > 1)
        return {current, true, true};
    return {{clip}, false, true};
}

std::set<ClipId> existingClips(const MidiSequence& sequence, const std::set<ClipId>& selected)
{
    std::set<ClipId> existing;
    for (const auto clip : selected)
        if (sequence.locate(clip))
            existing.insert(clip);
    return existing;
}

std::set<ClipId> doubleClickClip(const std::set<ClipId>& beforeFirstPress, ClipId clip, bool commandDown,
                                 bool shiftDown)
{
    if (commandDown || shiftDown)
    {
        auto selected = beforeFirstPress;
        selected.insert(clip);
        return selected;
    }
    if (beforeFirstPress.contains(clip))
        return beforeFirstPress;
    return {clip};
}
