#pragma once

#include "ui/noteedit/NoteEditChoice.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>

class Document;
class PianoRollPanel;

// Opens note-edit dialogs, applies edits to the notes selected at OK, and remembers the last accepted values.
class NoteEditLauncher
{
public:
    NoteEditLauncher(PianoRollPanel& pianoRoll, const Document& document, juce::Component& dialogOwner);

    void transpose();
    void changeVelocity();
    void changeLength();

private:
    PianoRollPanel& pianoRoll;
    const Document& document;
    juce::Component& dialogOwner;
    std::optional<NoteEditChoice> transposeChoice;
    std::optional<NoteEditChoice> velocityChoice;
    std::optional<NoteEditChoice> lengthChoice;

    JUCE_DECLARE_NON_COPYABLE(NoteEditLauncher)
};
