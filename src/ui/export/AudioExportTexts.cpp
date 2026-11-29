#include "ui/export/AudioExportTexts.h"

namespace AudioExportTexts
{
juce::String midiDeviceTracks(int count)
{
    if (count == 0)
        return {};
    return juce::String(count) + (count == 1 ? " track outputs" : " tracks output") +
           " to a MIDI device and will not be included.";
}

juce::String missingPluginTracks(int count)
{
    if (count == 0)
        return {};
    return juce::String(count) + (count == 1 ? " track has" : " tracks have") +
           " no plugin loaded and will not be included.";
}
} // namespace AudioExportTexts
