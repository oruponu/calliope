#pragma once

#include "ui/noteedit/NoteEditChoice.h"
#include "ui/noteedit/PresetButton.h"
#include "ui/noteedit/ValueMode.h"
#include <juce_core/juce_core.h>
#include <vector>

struct NoteEditDialogSetup
{
    juce::String title;
    std::vector<ValueMode> modes;
    std::vector<PresetButton> presets;

    NoteEditChoice defaultChoice() const
    {
        NoteEditChoice choice;
        for (const auto& mode : modes)
            choice.values.push_back(mode.defaultValue);
        return choice;
    }
};
