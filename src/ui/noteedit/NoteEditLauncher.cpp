#include "ui/noteedit/NoteEditLauncher.h"
#include "document/Document.h"
#include "edit/event/NoteTranspose.h"
#include "ui/noteedit/NoteEditDialog.h"
#include "ui/pianoroll/PianoRollPanel.h"

NoteEditLauncher::NoteEditLauncher(PianoRollPanel& pianoRollRef, const Document& documentRef,
                                   juce::Component& dialogOwnerRef)
    : pianoRoll(pianoRollRef), document(documentRef), dialogOwner(dialogOwnerRef)
{
}

void NoteEditLauncher::transpose()
{
    const NoteEditDialogSetup setup{"Transpose",
                                    {{"", "Semitones", -64, 64, "", true, true}},
                                    {{"-Oct", [](int) { return -12; }}, {"+Oct", [](int) { return 12; }}}};
    NoteEditDialog::launch(
        setup, transposeChoice.value_or(NoteEditChoice{0, {0}}),
        [this](const NoteEditChoice& choice) -> std::optional<juce::String>
        {
            auto edits = NoteTranspose::bySemitones(pianoRoll.selectedEditableNotes(), choice.values[0]);
            if (!edits)
                return "Some notes would go out of the MIDI note range (0-127).";

            pianoRoll.applyNoteEdits(*edits, edits->size() > 1 ? "Transpose Notes" : "Transpose Note");
            transposeChoice = choice;
            return std::nullopt;
        },
        dialogOwner);
}
