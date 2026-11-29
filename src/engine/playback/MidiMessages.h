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

// Stamps the current time, in seconds on the Time::getMillisecondCounterHiRes() clock. MidiMessageCollector places a
// message within the next audio block by this; an unstamped one lands at the block's first sample.
juce::MidiMessage stampedNow(juce::MidiMessage message);
} // namespace MidiMessages
