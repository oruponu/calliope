#include "ui/noteedit/NoteEditValueText.h"
#include <algorithm>
#include <cctype>
#include <charconv>
#include <system_error>

int NoteEditValueText::keptInside(int value, int minimum, int maximum)
{
    return std::clamp(value, minimum, maximum);
}

std::optional<int> NoteEditValueText::parse(std::string_view text)
{
    const auto isSpace = [](char c) { return std::isspace(static_cast<unsigned char>(c)) != 0; };
    while (!text.empty() && isSpace(text.front()))
        text.remove_prefix(1);
    while (!text.empty() && isSpace(text.back()))
        text.remove_suffix(1);
    if (text.empty())
        return std::nullopt;

    if (text.front() == '+')
    {
        text.remove_prefix(1);
        if (text.empty() || text.front() == '+' || text.front() == '-')
            return std::nullopt;
    }

    int value = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size())
        return std::nullopt;
    return value;
}

std::string NoteEditValueText::format(int value, bool showsSign)
{
    if (showsSign && value > 0)
        return "+" + std::to_string(value);
    return std::to_string(value);
}
