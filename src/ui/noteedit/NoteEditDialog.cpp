#include "ui/noteedit/NoteEditDialog.h"
#include "ui/noteedit/NoteEditValueText.h"
#include "ui/theme/Theme.h"
#include <algorithm>
#include <utility>

void NoteEditDialog::launch(const NoteEditDialogSetup& setup, NoteEditChoice initial,
                            std::function<std::optional<juce::String>(const NoteEditChoice&)> apply,
                            juce::Component& owner)
{
    jassert(!setup.modes.empty());
    if (setup.modes.empty())
        return;

    auto* content = new NoteEditDialog(setup, std::move(initial), std::move(apply));

    juce::DialogWindow::LaunchOptions options;
    options.content.setOwned(content);
    options.dialogTitle = setup.title;
    options.dialogBackgroundColour = calliope::theme::surface::bg2;
    options.componentToCentreAround = &owner;
    options.escapeKeyTriggersCloseButton = true;
    options.useNativeTitleBar = true;
    options.resizable = false;
    auto* window = options.launchAsync();

    // LaunchOptions fits the window around JUCE's own title bar before switching to the native one, which stretches the
    // content by that bar's height, so the window is fitted to the content again.
    content->setSize(width, content->contentHeight());
    window->centreAroundComponent(&owner, window->getWidth(), window->getHeight());

    // The window takes the focus when it goes modal, so the field takes it back once that has settled.
    juce::MessageManager::callAsync(
        [safe = juce::Component::SafePointer<NoteEditDialog>(content)]
        {
            if (safe == nullptr)
                return;
            safe->valueEditor.grabKeyboardFocus();
            safe->valueEditor.selectAll();
        });
}

NoteEditDialog::NoteEditDialog(const NoteEditDialogSetup& dialogSetup, NoteEditChoice initial,
                               std::function<std::optional<juce::String>(const NoteEditChoice&)> onApply)
    : setup(dialogSetup), choice(std::move(initial)), apply(std::move(onApply))
{
    using namespace calliope::theme;

    choice.mode = std::clamp(choice.mode, 0, static_cast<int>(setup.modes.size()) - 1);
    choice.values.resize(setup.modes.size());
    for (size_t i = 0; i < setup.modes.size(); ++i)
        choice.values[i] =
            NoteEditValueText::keptInside(choice.values[i], setup.modes[i].minimum, setup.modes[i].maximum);

    if (setup.modes.size() > 1)
    {
        juce::StringArray modeNames;
        for (const auto& mode : setup.modes)
            modeNames.add(mode.name);
        modeControl = std::make_unique<SegmentedControl>(modeNames);
        modeControl->onChange = [this](int mode) { setMode(mode); };
        addAndMakeVisible(*modeControl);
    }

    for (auto* label : {&valueLabel, &suffixLabel})
    {
        label->setFont(font::sans(font::sizeMD));
        label->setColour(juce::Label::textColourId, text::t2);
        addAndMakeVisible(*label);
    }

    valueSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    valueSlider.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
    valueSlider.setColour(juce::Slider::trackColourId, accent::base);
    valueSlider.setColour(juce::Slider::thumbColourId, text::t1);
    valueSlider.setColour(juce::Slider::backgroundColourId, surface::surface3);
    valueSlider.setMouseClickGrabsKeyboardFocus(false);
    valueSlider.onValueChange = [this]
    {
        showError({});
        showValue(currentValue());
    };
    // Resetting to a value the slider already has does not call onValueChange.
    valueSlider.onDragEnd = valueSlider.onValueChange;
    valueSlider.onWheel = [this](int direction) { stepValue(direction); };
    addAndMakeVisible(valueSlider);

    valueEditor.setFont(font::mono(font::sizeMD));
    valueEditor.setJustification(juce::Justification::centred);
    valueEditor.setInputRestrictions(12, "0123456789+-");
    valueEditor.setSelectAllWhenFocused(true);
    valueEditor.onTextChange = [this]
    {
        const auto parsed = NoteEditValueText::parse(valueEditor.getText().toStdString());
        if (!parsed)
            return;

        const int value = NoteEditValueText::keptInside(*parsed, currentMode().minimum, currentMode().maximum);
        valueSlider.setValue(value, juce::dontSendNotification);
        updatePresetButtons();
        showError({});
    };
    valueEditor.onFocusLost = [this] { readValue(); };
    valueEditor.onWheel = [this](int direction) { stepValue(direction); };
    valueEditor.onReturnKey = [this] { applyAndClose(); };
    valueEditor.onEscapeKey = [this] { close(); };
    addAndMakeVisible(valueEditor);

    for (size_t i = 0; i < setup.presets.size(); ++i)
    {
        auto button = std::make_unique<juce::TextButton>(setup.presets[i].label);
        button->setWantsKeyboardFocus(false);
        button->onClick = [this, i]
        {
            if (const auto value = setup.presets[i].valueFrom(currentValue()))
            {
                valueSlider.setValue(*value, juce::dontSendNotification);
                showError({});
                showValue(currentValue());
            }
        };
        addAndMakeVisible(*button);
        presetButtons.push_back(std::move(button));
    }

    errorLabel.setFont(font::sans(font::sizeSM));
    errorLabel.setColour(juce::Label::textColourId, text::t2);
    errorLabel.setMinimumHorizontalScale(1.0f);
    addAndMakeVisible(errorLabel);

    for (auto* button : {&cancelButton, &applyButton})
    {
        button->setWantsKeyboardFocus(false);
        addAndMakeVisible(*button);
    }
    cancelButton.onClick = [this] { close(); };
    applyButton.onClick = [this] { applyAndClose(); };

    showMode();
    showError({});
}

const ValueMode& NoteEditDialog::currentMode() const
{
    return setup.modes[static_cast<size_t>(choice.mode)];
}

int NoteEditDialog::currentValue() const
{
    return static_cast<int>(valueSlider.getValue());
}

void NoteEditDialog::setMode(int mode)
{
    if (mode == choice.mode)
        return;
    readValue();
    choice.mode = mode;
    showError({});
    showMode();
}

void NoteEditDialog::showMode()
{
    if (modeControl)
        modeControl->setSelectedIndex(choice.mode);

    const auto& mode = currentMode();
    valueLabel.setText(mode.valueLabel, juce::dontSendNotification);
    suffixLabel.setText(mode.suffix, juce::dontSendNotification);
    suffixLabel.setVisible(mode.suffix.isNotEmpty());
    valueSlider.setRange(mode.minimum, mode.maximum, 1.0);
    valueSlider.setResetValue(mode.defaultValue);
    valueSlider.setValue(choice.values[static_cast<size_t>(choice.mode)], juce::dontSendNotification);
    // setRange does not repaint, and setValue repaints only when the value changes.
    valueSlider.repaint();
    showValue(currentValue());
}

void NoteEditDialog::showValue(int value)
{
    choice.values[static_cast<size_t>(choice.mode)] = value;
    valueEditor.setText(NoteEditValueText::format(value, currentMode().showsSign), false);
    updatePresetButtons();
}

void NoteEditDialog::readValue()
{
    const auto parsed = NoteEditValueText::parse(valueEditor.getText().toStdString());
    const int value = parsed ? NoteEditValueText::keptInside(*parsed, currentMode().minimum, currentMode().maximum)
                             : choice.values[static_cast<size_t>(choice.mode)];
    valueSlider.setValue(value, juce::dontSendNotification);
    showValue(value);
    showError({});
}

void NoteEditDialog::stepValue(int direction)
{
    readValue();
    const int value =
        NoteEditValueText::keptInside(currentValue() + direction, currentMode().minimum, currentMode().maximum);
    valueSlider.setValue(value, juce::dontSendNotification);
    showValue(value);
    if (valueEditor.hasKeyboardFocus(false))
        valueEditor.selectAll();
}

void NoteEditDialog::updatePresetButtons()
{
    const int value = currentValue();
    for (size_t i = 0; i < presetButtons.size(); ++i)
    {
        const auto presetValue = setup.presets[i].valueFrom(value);
        const bool enabled = currentMode().presetsEnabled && presetValue.has_value();
        presetButtons[i]->setEnabled(enabled);
        presetButtons[i]->setToggleState(enabled && *presetValue == value, juce::dontSendNotification);
    }
}

void NoteEditDialog::paint(juce::Graphics& g)
{
    g.fillAll(calliope::theme::surface::bg2);
}

void NoteEditDialog::resized()
{
    auto area = getLocalBounds().reduced(padding);

    if (modeControl)
    {
        auto modeRow = area.removeFromTop(rowHeight);
        modeControl->setBounds(modeRow.removeFromLeft(modeWidth * static_cast<int>(setup.modes.size())));
        area.removeFromTop(rowGap);
    }

    auto valueRow = area.removeFromTop(rowHeight);
    valueLabel.setBounds(valueRow.removeFromLeft(labelWidth));
    valueRow.removeFromLeft(gap);
    if (suffixLabel.isVisible())
    {
        suffixLabel.setBounds(valueRow.removeFromRight(suffixWidth));
        valueRow.removeFromRight(gap);
    }
    valueEditor.setBounds(valueRow.removeFromRight(editorWidth));
    valueRow.removeFromRight(gap);
    valueSlider.setBounds(valueRow);

    if (!presetButtons.empty())
    {
        area.removeFromTop(rowGap);
        auto presetRow = area.removeFromTop(rowHeight);
        presetRow.removeFromLeft(labelWidth + gap);
        for (auto& button : presetButtons)
        {
            button->setBounds(presetRow.removeFromLeft(presetWidth));
            presetRow.removeFromLeft(gap);
        }
    }

    if (errorLabel.isVisible())
    {
        area.removeFromTop(errorGap);
        errorLabel.setBounds(area.removeFromTop(errorHeight));
    }

    area.removeFromTop(buttonRowGap);
    auto buttonRow = area.removeFromTop(rowHeight);
    applyButton.setBounds(buttonRow.removeFromRight(buttonWidth));
    buttonRow.removeFromRight(gap);
    cancelButton.setBounds(buttonRow.removeFromRight(buttonWidth));
}

void NoteEditDialog::showError(const juce::String& reason)
{
    errorLabel.setText(reason, juce::dontSendNotification);
    errorLabel.setVisible(reason.isNotEmpty());
    setSize(width, contentHeight());
}

void NoteEditDialog::applyAndClose()
{
    if (!NoteEditValueText::parse(valueEditor.getText().toStdString()))
    {
        showError("Enter a whole number.");
        return;
    }

    readValue();
    if (const auto reason = apply(choice))
        showError(*reason);
    else
        close();
}

void NoteEditDialog::close()
{
    if (auto* window = findParentComponentOfClass<juce::DialogWindow>())
        window->exitModalState(0);
}

int NoteEditDialog::contentHeight() const
{
    int result = padding * 2 + rowHeight + buttonRowGap + rowHeight;
    if (modeControl)
        result += rowHeight + rowGap;
    if (!presetButtons.empty())
        result += rowHeight + rowGap;
    if (errorLabel.isVisible())
        result += errorHeight + errorGap;
    return result;
}
