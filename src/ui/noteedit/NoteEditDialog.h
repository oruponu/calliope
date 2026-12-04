#pragma once

#include "ui/noteedit/NoteEditChoice.h"
#include "ui/noteedit/NoteEditDialogSetup.h"
#include "ui/widgets/FieldTextEditor.h"
#include "ui/widgets/SegmentedControl.h"
#include "ui/widgets/WheelSlider.h"
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>
#include <optional>
#include <vector>

class NoteEditDialog : public juce::Component
{
public:
    // apply returns the reason the edit cannot be made, which keeps the dialog open, or nothing to close it.
    static void launch(const NoteEditDialogSetup& setup, NoteEditChoice initial,
                       std::function<std::optional<juce::String>(const NoteEditChoice&)> apply, juce::Component& owner);

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    NoteEditDialog(const NoteEditDialogSetup& setup, NoteEditChoice initial,
                   std::function<std::optional<juce::String>(const NoteEditChoice&)> onApply);

    const ValueMode& currentMode() const;
    int currentValue() const;
    void setMode(int mode);
    void showMode();
    void showValue(int value);
    void readValue();
    void stepValue(int direction);
    void updatePresetButtons();
    void showError(const juce::String& reason);
    void applyAndClose();
    void close();
    int contentHeight() const;

    NoteEditDialogSetup setup;
    NoteEditChoice choice;
    std::function<std::optional<juce::String>(const NoteEditChoice&)> apply;
    std::unique_ptr<SegmentedControl> modeControl;
    juce::Label valueLabel;
    WheelSlider valueSlider;
    FieldTextEditor valueEditor;
    juce::Label suffixLabel;
    std::vector<std::unique_ptr<juce::TextButton>> presetButtons;
    juce::Label errorLabel;
    juce::TextButton cancelButton{"Cancel"};
    juce::TextButton applyButton{"OK"};

    static constexpr int padding = 16;
    static constexpr int rowHeight = 24;
    static constexpr int rowGap = 12;
    static constexpr int errorGap = 8;
    static constexpr int errorHeight = 32;
    static constexpr int buttonRowGap = 16;
    static constexpr int gap = 8;
    static constexpr int labelWidth = 72;
    static constexpr int editorWidth = 72;
    static constexpr int suffixWidth = 40;
    static constexpr int modeWidth = 92;
    static constexpr int presetWidth = 64;
    static constexpr int buttonWidth = 80;
    static constexpr int width = 480;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NoteEditDialog)
};
