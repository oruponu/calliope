#include "ui/export/AudioExportDialog.h"
#include "ui/export/AudioExportTexts.h"
#include "ui/theme/Theme.h"
#include <cmath>
#include <utility>

namespace
{
constexpr int radioGroup = 1;

int bitDepthId(WavBitDepth bitDepth)
{
    switch (bitDepth)
    {
    case WavBitDepth::Int16:
        return 16;
    case WavBitDepth::Float32:
        return 32;
    case WavBitDepth::Int24:
    default:
        return 24;
    }
}

WavBitDepth bitDepthFromId(int id)
{
    if (id == 16)
        return WavBitDepth::Int16;
    if (id == 32)
        return WavBitDepth::Float32;
    return WavBitDepth::Int24;
}
} // namespace

void AudioExportDialog::launch(const AudioExportSummary& summary, WavBitDepth initialBitDepth,
                               std::function<void(AudioExportChoice)> onExport, juce::Component& owner)
{
    auto* content = new AudioExportDialog(summary, initialBitDepth, std::move(onExport));

    juce::DialogWindow::LaunchOptions options;
    options.content.setOwned(content);
    options.dialogTitle = "Export Audio";
    options.dialogBackgroundColour = calliope::theme::surface::bg2;
    options.componentToCentreAround = &owner;
    options.escapeKeyTriggersCloseButton = true;
    options.useNativeTitleBar = true;
    options.resizable = false;
    auto* window = options.launchAsync();

    content->setSize(width, content->contentHeight());
    window->centreAroundComponent(&owner, window->getWidth(), window->getHeight());
}

AudioExportDialog::AudioExportDialog(const AudioExportSummary& summary, WavBitDepth initialBitDepth,
                                     std::function<void(AudioExportChoice)> onExportCallback)
    : onExport(std::move(onExportCallback))
{
    using namespace calliope::theme;

    for (auto* label : {&rangeLabel, &bitDepthLabel, &sampleRateLabel})
    {
        label->setFont(font::sans(font::sizeMD));
        label->setColour(juce::Label::textColourId, text::t2);
        addAndMakeVisible(*label);
    }

    wholeSongButton.setRadioGroupId(radioGroup);
    loopButton.setRadioGroupId(radioGroup);
    wholeSongButton.setToggleState(true, juce::dontSendNotification);
    loopButton.setEnabled(summary.loopHasLength);
    addAndMakeVisible(wholeSongButton);
    addAndMakeVisible(loopButton);

    bitDepthBox.addItem("16-bit", 16);
    bitDepthBox.addItem("24-bit", 24);
    bitDepthBox.addItem("32-bit float", 32);
    bitDepthBox.setSelectedId(bitDepthId(initialBitDepth), juce::dontSendNotification);
    addAndMakeVisible(bitDepthBox);

    sampleRateValue.setFont(font::sans(font::sizeMD));
    sampleRateValue.setColour(juce::Label::textColourId, text::t2);
    sampleRateValue.setText(juce::String(static_cast<int>(std::lround(summary.sampleRate))) + " Hz (audio device)",
                            juce::dontSendNotification);
    addAndMakeVisible(sampleRateValue);

    const auto setWarning = [this](juce::Label& label, const juce::String& message)
    {
        label.setFont(font::sans(font::sizeSM));
        label.setColour(juce::Label::textColourId, text::t2);
        label.setMinimumHorizontalScale(1.0f);
        label.setText(message, juce::dontSendNotification);
        addChildComponent(label);
        label.setVisible(message.isNotEmpty());
    };
    setWarning(midiDeviceWarning, AudioExportTexts::midiDeviceTracks(summary.midiDeviceTracks));
    setWarning(missingPluginWarning, AudioExportTexts::missingPluginTracks(summary.missingPluginTracks));
    setWarning(nothingToExportWarning, summary.hasSomethingToExport
                                           ? juce::String{}
                                           : juce::String("Nothing to export: no audible track outputs to a "
                                                          "loaded plugin."));

    exportButton.setEnabled(summary.hasSomethingToExport);
    exportButton.onClick = [this] { exportAndClose(); };
    cancelButton.onClick = [this] { close(); };
    for (auto* button : {&exportButton, &cancelButton})
    {
        button->setWantsKeyboardFocus(false);
        addAndMakeVisible(*button);
    }

    setSize(width, contentHeight());
}

void AudioExportDialog::paint(juce::Graphics& g)
{
    g.fillAll(calliope::theme::surface::bg2);
}

void AudioExportDialog::resized()
{
    auto area = getLocalBounds().reduced(padding);

    auto rangeRow = area.removeFromTop(rowHeight);
    rangeLabel.setBounds(rangeRow.removeFromLeft(labelWidth));
    rangeRow.removeFromLeft(gap);
    wholeSongButton.setBounds(rangeRow.removeFromLeft(128));
    loopButton.setBounds(rangeRow.removeFromLeft(80));

    area.removeFromTop(rowGap);
    auto bitDepthRow = area.removeFromTop(rowHeight);
    bitDepthLabel.setBounds(bitDepthRow.removeFromLeft(labelWidth));
    bitDepthRow.removeFromLeft(gap);
    bitDepthBox.setBounds(bitDepthRow.removeFromLeft(160));

    area.removeFromTop(rowGap);
    auto sampleRateRow = area.removeFromTop(rowHeight);
    sampleRateLabel.setBounds(sampleRateRow.removeFromLeft(labelWidth));
    sampleRateRow.removeFromLeft(gap);
    sampleRateValue.setBounds(sampleRateRow);

    bool hasWarning = false;
    for (auto* warning : {&midiDeviceWarning, &missingPluginWarning, &nothingToExportWarning})
    {
        if (!warning->isVisible())
            continue;
        area.removeFromTop(hasWarning ? warningGap : rowGap);
        warning->setBounds(area.removeFromTop(rowHeight));
        hasWarning = true;
    }

    area.removeFromTop(buttonRowGap);
    auto buttonRow = area.removeFromTop(rowHeight);
    cancelButton.setBounds(buttonRow.removeFromRight(buttonWidth));
    buttonRow.removeFromRight(gap);
    exportButton.setBounds(buttonRow.removeFromRight(buttonWidth));
}

void AudioExportDialog::exportAndClose()
{
    AudioExportChoice choice;
    choice.range = loopButton.getToggleState() ? AudioExportRange::Loop : AudioExportRange::WholeSong;
    choice.bitDepth = bitDepthFromId(bitDepthBox.getSelectedId());
    auto callback = std::move(onExport);
    close();
    juce::MessageManager::callAsync([callback = std::move(callback), choice] { callback(choice); });
}

void AudioExportDialog::close()
{
    if (auto* window = findParentComponentOfClass<juce::DialogWindow>())
        window->exitModalState(0);
}

int AudioExportDialog::contentHeight() const
{
    int warningCount = 0;
    for (const auto* warning : {&midiDeviceWarning, &missingPluginWarning, &nothingToExportWarning})
        warningCount += warning->isVisible() ? 1 : 0;

    const int warningHeight =
        warningCount == 0 ? 0 : rowGap + warningCount * rowHeight + (warningCount - 1) * warningGap;
    return padding * 2 + rowHeight * 4 + rowGap * 2 + warningHeight + buttonRowGap;
}
