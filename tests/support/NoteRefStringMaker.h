#pragma once
// IWYU pragma: always_keep

#include "edit/event/NoteRef.h"
#include <catch2/catch_tostring.hpp>
#include <format>
#include <string>
#include <utility>

namespace Catch
{
template <> struct StringMaker<NoteRef>
{
    static std::string convert(const NoteRef& ref)
    {
        return std::format("{}{}:{}:{}", ref.isRecorded() ? "recorded " : "", ref.trackIndex,
                           std::to_underlying(ref.clip), ref.noteIndex);
    }
};
} // namespace Catch
