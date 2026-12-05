#include "ui/noteedit/NoteEditLauncher.h"
#include "document/Document.h"
#include "edit/event/LegatoMode.h"
#include "edit/event/LengthEditMode.h"
#include "edit/event/NoteLegato.h"
#include "edit/event/NoteLengthEdit.h"
#include "edit/event/NoteTranspose.h"
#include "edit/event/NoteVelocityEdit.h"
#include "edit/event/VelocityEditMode.h"
#include "ui/noteedit/NoteEditDialog.h"
#include "ui/noteedit/NoteLengthPresets.h"
#include "ui/pianoroll/PianoRollPanel.h"

NoteEditLauncher::NoteEditLauncher(PianoRollPanel& pianoRollRef, const Document& documentRef,
                                   juce::Component& dialogOwnerRef)
    : pianoRoll(pianoRollRef), document(documentRef), dialogOwner(dialogOwnerRef)
{
}

void NoteEditLauncher::transpose()
{
    const NoteEditDialogSetup setup{"Transpose",
                                    {{"", "Semitones", -64, 64, 0, "", true, true}},
                                    {{"-Oct", [](int) { return -12; }}, {"+Oct", [](int) { return 12; }}}};
    NoteEditDialog::launch(
        setup, transposeChoice.value_or(setup.defaultChoice()),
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

void NoteEditLauncher::changeVelocity()
{
    const NoteEditDialogSetup setup{"Velocity",
                                    {{"Set to", "Value", 1, 127, 100, ""},
                                     {"Add", "Value", -127, 127, 0, "", true},
                                     {"Scale", "Value", 1, 200, 100, "%"}},
                                    {}};
    NoteEditDialog::launch(
        setup, velocityChoice.value_or(setup.defaultChoice()),
        [this](const NoteEditChoice& choice) -> std::optional<juce::String>
        {
            auto edits =
                NoteVelocityEdit::edits(pianoRoll.selectedEditableNotes(), static_cast<VelocityEditMode>(choice.mode),
                                        choice.values[choice.mode]);
            pianoRoll.applyNoteEdits(edits, edits.size() > 1 ? "Change Velocities" : "Change Velocity");
            velocityChoice = choice;
            return std::nullopt;
        },
        dialogOwner);
}

void NoteEditLauncher::changeLength()
{
    const int ppq = document.getSequence().getTimeline().getTicksPerQuarterNote();
    const int maximum = ppq * 4;
    const NoteEditDialogSetup setup{
        "Length",
        {{"Set to", "Ticks", 1, maximum, NoteLengthPresets::ticks(ppq, 8), "", false, true},
         {"Add", "Ticks", 1, maximum, NoteLengthPresets::ticks(ppq, 16), "", false, true},
         {"Subtract", "Ticks", 1, maximum, NoteLengthPresets::ticks(ppq, 16), "", false, true},
         {"Scale", "Scale", 1, 500, 100, "%"}},
        {{"1/32", [ppq](int) { return NoteLengthPresets::ticks(ppq, 32); }},
         {"1/16", [ppq](int) { return NoteLengthPresets::ticks(ppq, 16); }},
         {"1/8", [ppq](int) { return NoteLengthPresets::ticks(ppq, 8); }},
         {"1/4", [ppq](int) { return NoteLengthPresets::ticks(ppq, 4); }},
         {"1/2", [ppq](int) { return NoteLengthPresets::ticks(ppq, 2); }}}};
    NoteEditDialog::launch(
        setup, lengthChoice.value_or(setup.defaultChoice()),
        [this](const NoteEditChoice& choice) -> std::optional<juce::String>
        {
            auto edits = NoteLengthEdit::edits(pianoRoll.selectedEditableNotes(),
                                               static_cast<LengthEditMode>(choice.mode), choice.values[choice.mode]);
            pianoRoll.applyNoteEdits(edits, edits.size() > 1 ? "Change Lengths" : "Change Length");
            lengthChoice = choice;
            return std::nullopt;
        },
        dialogOwner);
}

void NoteEditLauncher::legato()
{
    const int ppq = document.getSequence().getTimeline().getTicksPerQuarterNote();
    const NoteEditDialogSetup setup{"Legato",
                                    {{"Legato", "Overlap", -ppq, ppq, 0, "", true},
                                     {"Fix Overlaps", "Overlap", -ppq, ppq, 0, "", true},
                                     {"Both", "Overlap", -ppq, ppq, 0, "", true}},
                                    {}};
    NoteEditDialog::launch(
        setup, legatoChoice.value_or(setup.defaultChoice()),
        [this](const NoteEditChoice& choice) -> std::optional<juce::String>
        {
            auto edits =
                NoteLegato::edits(pianoRoll.selectedEditableNotes(), pianoRoll.editableNotesOnTracksOfSelection(),
                                  static_cast<LegatoMode>(choice.mode), choice.values[choice.mode]);
            pianoRoll.applyNoteEdits(edits, "Legato");
            legatoChoice = choice;
            return std::nullopt;
        },
        dialogOwner);
}
