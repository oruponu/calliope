#include "ui/pianoroll/ClipScrollTarget.h"
#include <algorithm>
#include <cstdlib>

int clipViewX(int clipStartX, int clipEndX, int viewX, int viewWidth, int keyboardWidth)
{
    if (clipStartX >= viewX + keyboardWidth && clipEndX <= viewX + viewWidth)
        return viewX;
    return std::max(0, clipStartX - keyboardWidth);
}

int notesViewY(const std::vector<int>& noteTops, int noteHeight, int viewY, int viewHeight, int gridTop)
{
    if (noteTops.empty())
        return viewY;

    const int areaTop = viewY + gridTop;
    const int areaBottom = viewY + viewHeight;
    if (std::ranges::any_of(noteTops, [&](int top) { return top < areaBottom && top + noteHeight > areaTop; }))
        return viewY;

    const int areaHeight = viewHeight - gridTop;
    const auto [lowest, highest] = std::ranges::minmax(noteTops);
    int middle = (lowest + highest + noteHeight) / 2;
    if (highest + noteHeight - lowest > areaHeight)
    {
        const int nearest =
            std::ranges::min(noteTops, {}, [&](int top) { return std::abs(top + noteHeight / 2 - middle); });
        middle = nearest + noteHeight / 2;
    }
    return std::max(0, middle - gridTop - areaHeight / 2);
}
