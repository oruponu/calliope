#include "engine/playback/MidiMessages.h"

juce::MidiMessage MidiMessages::noteOn(int channel, const MidiNote& note)
{
    return juce::MidiMessage::noteOn(channel, note.noteNumber, static_cast<juce::uint8>(note.velocity));
}

juce::MidiMessage MidiMessages::noteOff(int channel, const MidiNote& note)
{
    return juce::MidiMessage::noteOff(channel, note.noteNumber);
}

juce::MidiMessage MidiMessages::sysEx(const SysExEvent& sysEx)
{
    return juce::MidiMessage::createSysExMessage(sysEx.data.data(), static_cast<int>(sysEx.data.size()));
}

juce::MidiMessage MidiMessages::event(int channel, const MidiEvent& event)
{
    switch (event.type)
    {
    case MidiEvent::Type::ControlChange:
        return juce::MidiMessage::controllerEvent(channel, event.data1, event.data2);
    case MidiEvent::Type::ProgramChange:
        return juce::MidiMessage::programChange(channel, event.data1);
    case MidiEvent::Type::PitchBend:
        return juce::MidiMessage::pitchWheel(channel, event.data1);
    case MidiEvent::Type::ChannelPressure:
        return juce::MidiMessage::channelPressureChange(channel, event.data1);
    case MidiEvent::Type::KeyPressure:
        return juce::MidiMessage::aftertouchChange(channel, event.data1, event.data2);
    }

    return {};
}

juce::MidiMessage MidiMessages::stampedNow(juce::MidiMessage message)
{
    message.setTimeStamp(juce::Time::getMillisecondCounterHiRes() * 0.001);
    return message;
}
