#pragma once

#include "io/audio/WavBitDepth.h"
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

enum class AudioExportRange
{
    WholeSong,
    Loop
};

struct AudioExportSummary
{
    bool hasSomethingToExport = false;
    bool loopHasLength = false;
    int midiDeviceTracks = 0;
    int missingPluginTracks = 0;
    double sampleRate = 0.0;
};

struct AudioExportChoice
{
    AudioExportRange range = AudioExportRange::WholeSong;
    WavBitDepth bitDepth = WavBitDepth::Int24;
};

class AudioExportDialog : public juce::Component
{
public:
    static void launch(const AudioExportSummary& summary, WavBitDepth initialBitDepth,
                       std::function<void(AudioExportChoice)> onExport, juce::Component& owner);

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    AudioExportDialog(const AudioExportSummary& summary, WavBitDepth initialBitDepth,
                      std::function<void(AudioExportChoice)> onExportCallback);

    void exportAndClose();
    void close();
    int contentHeight() const;

    std::function<void(AudioExportChoice)> onExport;
    juce::Label rangeLabel{"", "Range:"};
    juce::ToggleButton wholeSongButton{"Whole song"};
    juce::ToggleButton loopButton{"Loop"};
    juce::Label bitDepthLabel{"", "Bit depth:"};
    juce::ComboBox bitDepthBox;
    juce::Label sampleRateLabel{"", "Sample rate:"};
    juce::Label sampleRateValue;
    juce::Label midiDeviceWarning;
    juce::Label missingPluginWarning;
    juce::Label nothingToExportWarning;
    juce::TextButton exportButton{"Export..."};
    juce::TextButton cancelButton{"Cancel"};

    static constexpr int padding = 16;
    static constexpr int rowHeight = 24;
    static constexpr int rowGap = 12;
    static constexpr int warningGap = 4;
    static constexpr int buttonRowGap = 16;
    static constexpr int gap = 8;
    static constexpr int labelWidth = 96;
    static constexpr int buttonWidth = 88;
    static constexpr int width = 560;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioExportDialog)
};
