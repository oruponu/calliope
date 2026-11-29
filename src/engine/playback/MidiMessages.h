#pragma once

#include "model/event/MidiEvent.h"
#include "model/event/MidiNote.h"
#include "model/event/SysExEvent.h"
#include <juce_audio_basics/juce_audio_basics.h>

namespace MidiMessages
{
juce::MidiMessage noteOn(int channel, const MidiNote& note);
juce::MidiMessage noteOff(int channel, const MidiNote& note);
juce::MidiMessage sysEx(const SysExEvent& sysEx);
juce::MidiMessage event(int channel, const MidiEvent& event);
} // namespace MidiMessages
