#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <memory>

struct Sample {
    juce::AudioBuffer<float> data;
    double rate = 44100.0;
    int root = 60, loKey = 0, hiKey = 127, loVel = 0, hiVel = 127;
    int loopStart = 0, loopEnd = 0;
    float gain = 1.0f, tune = 0.0f;
};
struct Bank {
    std::vector<Sample> samples;
    bool synthetic = false;
    const Sample* find (int note, int velocity) const;
};
using BankPtr = std::shared_ptr<const Bank>;

BankPtr loadBank (const juce::File& sfzOrWav);   // nullptr si no hay audio valido
BankPtr makeSynthBank (int section);             // respaldo SINTETICO

struct VoiceParams { float attack = 0.1f, release = 0.8f, sustain = 1.0f, bend = 0.0f, vibrato = 0.0f; };

class Engine {
public:
    static constexpr int maxPolyphony = 96, poolSize = 128;
    void prepare (double sr) { sampleRate = sr; reset(); }
    void reset() { for (auto& v : voices) v.active = false; }
    void noteOn (int section, const Sample*, int note, float velocity, const VoiceParams&);
    void noteOff (int note, bool pedalDown);
    void pedalUp();
    void releaseAll();
    void render (std::array<juce::AudioBuffer<float>, 3>&, int start, int num, const VoiceParams&);
    int activeVoices() const;
private:
    struct Voice {
        bool active = false, held = false, sustained = false, releasing = false, killing = false;
        const Sample* s = nullptr;
        int section = 0, note = 0;
        double pos = 0, inc = 1;
        float env = 0, gain = 1, lfo = 0;
        uint64_t age = 0;
    };
    std::array<Voice, poolSize> voices;
    double sampleRate = 44100.0;
    uint64_t counter = 0;
};
