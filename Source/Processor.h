#pragma once
#include <juce_dsp/juce_dsp.h>
#include "Engine.h"

enum P { bassVol, bassPan, celloVol, celloPan, violinVol, violinPan, attack, release, chorus, reverb,
         master, tone, timeP, pan, cutoff, reso, eqLow, eqMid, eqHigh, width, expression, sustain, drive, layer, numP };
struct ParamDef { const char* id; const char* name; float lo, hi, def, mid; };
extern const ParamDef paramDefs[numP];

struct Preset { const char* category; const char* name; float v[numP]; };
extern const Preset presets[12];

class Processor : public juce::AudioProcessor {
public:
    Processor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Chilling Dragon"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return 12; }
    int getCurrentProgram() override { return current; }
    void setCurrentProgram (int i) override { loadPreset (i); }
    const juce::String getProgramName (int i) override { return presets[juce::jlimit (0, 11, i)].name; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    void loadPreset (int);
    void setParam (int, float);
    bool importBank (int section, const juce::File&);
    juce::String bankInfo (int section) const;
    void panic() { panicFlag = true; }
    int voiceCount() const { return engine.activeVoices(); }

    juce::AudioProcessorValueTreeState state;
    juce::MidiKeyboardState keys;
    std::array<int, 4> slots { 8, 9, 4, 11 };
private:
    float get (int i) const { return raw[(size_t) i]->load(); }
    void handle (const juce::MidiMessage&, const VoiceParams&);
    void effects (juce::AudioBuffer<float>&, int num);

    std::array<std::atomic<float>*, numP> raw {};
    std::array<BankPtr, 3> banks;
    std::array<juce::String, 3> files;
    juce::SpinLock bankLock;
    Engine engine;
    std::array<juce::AudioBuffer<float>, 3> buses;
    bool pedal = false; float bend = 0, mod = 0, cc11 = 1;
    std::atomic<bool> panicFlag { false };
    int current = 0;
    double rate = 44100.0;

    juce::dsp::StateVariableTPTFilter<float> filter;
    using Iir = juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>>;
    Iir lowEq, midEq, highEq, toneEq;
    juce::dsp::Chorus<float> chorusFx;
    juce::Reverb reverbFx;
    juce::SmoothedValue<float> outL, outR;
};
