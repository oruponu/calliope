#pragma once

#include <vector>

// Where the piano roll's view goes to show a clip. All values are in the piano roll's content coordinates.

// The view x for a clip drawn from clipStartX to clipEndX, where the notes start keyboardWidth right of the view's
// left: unchanged while the whole clip is in view, else the clip's start at the notes' left edge.
int clipViewX(int clipStartX, int clipEndX, int viewX, int viewWidth, int keyboardWidth);

// The view y for notes whose tops are noteTops, where the notes start gridTop below the view's top: unchanged while
// one of them is in view, else the middle of their range at the middle of the notes' area. A range taller than the
// area centres the note nearest its middle instead, so that a note shows.
int notesViewY(const std::vector<int>& noteTops, int noteHeight, int viewY, int viewHeight, int gridTop);
