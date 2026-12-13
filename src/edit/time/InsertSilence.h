#pragma once

#include "edit/time/TimeEditError.h"
#include "model/TimedContents.h"
#include <expected>

// Inserts the silence [start, end) at start: everything at or after start moves back by end - start. A clip across
// start splits there into two clips, the back one new (no id) and moved back.
std::expected<TimedContents, TimeEditError> insertSilence(const TimedContents& before, int start, int end);
