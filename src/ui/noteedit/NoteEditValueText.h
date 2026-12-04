#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace NoteEditValueText
{
int keptInside(int value, int minimum, int maximum);
std::optional<int> parse(std::string_view text);
std::string format(int value, bool showsSign);
} // namespace NoteEditValueText
