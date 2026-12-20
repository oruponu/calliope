#pragma once

#include "model/clip/ClipId.h"
#include "model/clip/MidiClip.h"
#include "model/timeline/TimelineMap.h"
#include <variant>
#include <vector>

namespace ClipPlacement
{
struct NewClip
{
    int start;
    int length;
};

// Where a note or point from startTick to endTick (exclusive; equal for a point) goes on a track whose clips are in
// their stored order: the active clip when its range holds startTick, else the first other clip whose range holds it,
// else a clip whose bars reach the bar of startTick or the bar next to it (the active one first, else the first in
// order) unless another clip in between keeps it from growing there, else a new clip over the bars the note or point
// covers, up to the next clip. An existing clip grows to cover it by itself.
std::variant<ClipId, NewClip> place(const std::vector<MidiClip>& clips, ClipId active, int startTick, int endTick,
                                    const TimelineMap& timeline);

// Where a note or point of the clip source goes once moved to startTick: as place with source as the active clip, but
// source itself, which then grows, instead of a new clip unless another clip keeps it from growing there.
std::variant<ClipId, NewClip> placeMoved(const std::vector<MidiClip>& clips, ClipId source, int startTick, int endTick,
                                         const TimelineMap& timeline);

// The active clip after an edit put notes or points in the landed clips, listed in time order: the one clip they all
// went in, the first of them when no clip was active, else still active.
ClipId activeAfter(ClipId active, const std::vector<ClipId>& landed);
} // namespace ClipPlacement
