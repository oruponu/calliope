#include "ui/export/AudioExportTexts.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("left-out tracks are described by count", "[audio-export]")
{
    CHECK(AudioExportTexts::midiDeviceTracks(0).isEmpty());
    CHECK(AudioExportTexts::midiDeviceTracks(1) == "1 track outputs to a MIDI device and will not be included.");
    CHECK(AudioExportTexts::midiDeviceTracks(2) == "2 tracks output to a MIDI device and will not be included.");
    CHECK(AudioExportTexts::missingPluginTracks(0).isEmpty());
    CHECK(AudioExportTexts::missingPluginTracks(1) == "1 track has no plugin loaded and will not be included.");
    CHECK(AudioExportTexts::missingPluginTracks(3) == "3 tracks have no plugin loaded and will not be included.");
}
