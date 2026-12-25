#include "Engine.h"
#include <cmath>

const Sample* Bank::find (int note, int velocity) const
{
    const Sample* best = nullptr; int bestScore = 1 << 30;
    for (auto& s : samples) {
        int key = note < s.loKey ? s.loKey - note : (note > s.hiKey ? note - s.hiKey : 0);
        int vel = velocity < s.loVel ? s.loVel - velocity : (velocity > s.hiVel ? velocity - s.hiVel : 0);
        int score = key * 1000 + vel * 10 + std::abs (note - s.root);
        if (score < bestScore) { bestScore = score; best = &s; }
    }
    return best;
}

// Bucle con fundido cruzado para que las notas sostenidas no se corten
static void makeLoop (Sample& s)
{
    const int n = s.data.getNumSamples();
    if (s.loopEnd > s.loopStart && s.loopEnd < n) return;
    const int xf = juce::jmin ((int) (s.rate * 0.6), n / 5);
    s.loopStart = juce::jmax (xf, n * 3 / 10);
    s.loopEnd = n * 85 / 100;
    for (int c = 0; c < s.data.getNumChannels(); ++c) {
        auto* d = s.data.getWritePointer (c);
        for (int i = 0; i < xf; ++i) {
            const float t = (float) i / (float) xf * juce::MathConstants<float>::halfPi;
            const int out = s.loopEnd - xf + i;
            d[out] = d[out] * std::cos (t) + d[s.loopStart - xf + i] * std::sin (t);
        }
    }
}

static int parseKey (const juce::String& v)
{
    if (v.containsOnly ("0123456789")) return v.getIntValue();
    static const int base[] = { 9, 11, 0, 2, 4, 5, 7 };
    const auto t = v.toLowerCase();
    if (t.isEmpty() || t[0] < 'a' || t[0] > 'g') return 60;
    const int acc = t[1] == '#' ? 1 : (t[1] == 'b' ? -1 : 0);
    return juce::jlimit (0, 127, (t.substring (acc != 0 ? 2 : 1).getIntValue() + 1) * 12 + base[t[0] - 'a'] + acc);
}

static bool readAudio (juce::AudioFormatManager& fm, const juce::File& f, Sample& s)
{
    std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (f));
    if (r == nullptr || r->lengthInSamples < 64) return false;
    const int n = (int) juce::jmin (r->lengthInSamples, (juce::int64) (r->sampleRate * 30));
    s.data.setSize (juce::jmin (2, (int) r->numChannels), n);
    r->read (&s.data, 0, n, 0, true, true);
    s.rate = r->sampleRate;
    return true;
}

BankPtr loadBank (const juce::File& file)
{
    if (! file.existsAsFile()) return {};
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    auto bank = std::make_shared<Bank>();

    if (! file.hasFileExtension ("sfz")) {           // un solo WAV/AIFF/FLAC en todo el teclado
        Sample s;
        if (! readAudio (fm, file, s)) return {};
        makeLoop (s);
        bank->samples.push_back (std::move (s));
        return bank;
    }

    juce::StringPairArray control, global, group, region;
    juce::StringPairArray* current = &global;
    bool inRegion = false;
    auto flush = [&] {
        if (! inRegion) return;
        juce::StringPairArray o = global;
        o.addArray (group); o.addArray (region);
        Sample s;
        const auto path = (control["default_path"] + o["sample"]).replaceCharacter ('\\', '/');
        if (o["sample"].isNotEmpty() && readAudio (fm, file.getParentDirectory().getChildFile (path), s)) {
            if (o["key"].isNotEmpty()) s.root = s.loKey = s.hiKey = parseKey (o["key"]);
            if (o["lokey"].isNotEmpty()) s.loKey = parseKey (o["lokey"]);
            if (o["hikey"].isNotEmpty()) s.hiKey = parseKey (o["hikey"]);
            if (o["pitch_keycenter"].isNotEmpty()) s.root = parseKey (o["pitch_keycenter"]);
            if (o["lovel"].isNotEmpty()) s.loVel = o["lovel"].getIntValue();
            if (o["hivel"].isNotEmpty()) s.hiVel = o["hivel"].getIntValue();
            s.gain = juce::Decibels::decibelsToGain (o["volume"].getFloatValue());
            s.tune = o["tune"].getFloatValue() / 100.0f;
            s.loopStart = o["loop_start"].getIntValue();
            s.loopEnd = o["loop_end"].getIntValue();
            makeLoop (s);
            bank->samples.push_back (std::move (s));
        }
        region.clear(); inRegion = false;
    };

    juce::StringArray lines; file.readLines (lines);
    for (auto line : lines) {
        line = line.upToFirstOccurrenceOf ("//", false, false).replace (">", "> ");
        juce::StringArray tokens; tokens.addTokens (line, " \t", "");
        tokens.removeEmptyStrings();
        juce::String key;
        for (auto& t : tokens) {
            if (t.startsWithChar ('<')) {
                flush(); key.clear();
                if (t == "<region>") { current = &region; inRegion = true; }
                else if (t == "<group>") { group.clear(); current = &group; }
                else if (t == "<control>") current = &control;
                else current = &global;
            } else if (t.containsChar ('=')) {
                key = t.upToFirstOccurrenceOf ("=", false, false);
                current->set (key, t.fromFirstOccurrenceOf ("=", false, false));
            } else if (key.isNotEmpty()) {
                current->set (key, (*current)[key] + " " + t);   // rutas con espacios
            }
        }
    }
    flush();
    if (bank->samples.empty()) return {};
    return bank;
}

BankPtr makeSynthBank (int section)
{
    auto bank = std::make_shared<Bank>();
    bank->synthetic = true;
    const int lo = section == 0 ? 24 : (section == 1 ? 36 : 55);
    for (int root = lo; root <= lo + 48; root += 6) {
        Sample s;
        s.rate = 32000.0; s.root = root; s.loKey = root - 3; s.hiKey = root + 2;
        const int n = 32000 * 3;
        s.data.setSize (2, n); s.data.clear();
        s.loopStart = 32000; s.loopEnd = 64000 + 16000;
        const double f0 = juce::MidiMessage::getMidiNoteInHertz (root);
        for (int c = 0; c < 2; ++c)
            for (int h = 1; h <= 40 && h * f0 < 14000.0; ++h) {
                // frecuencias ajustadas a ciclos enteros del bucle para evitar clics
                const double loopSec = (s.loopEnd - s.loopStart) / s.rate;
                const double f = std::round (h * f0 * (c == 0 ? 0.998 : 1.002) * loopSec) / loopSec;
                const float a = 0.22f / (float) h * (1.0f + (float) std::exp (-std::pow ((h * f0 - 500.0) / 250.0, 2.0)));
                auto* d = s.data.getWritePointer (c);
                for (int i = 0; i < n; ++i)
                    d[i] += a * (float) std::sin (juce::MathConstants<double>::twoPi * f * i / s.rate);
            }
        bank->samples.push_back (std::move (s));
    }
    return bank;
}

void Engine::noteOn (int section, const Sample* s, int note, float velocity, const VoiceParams&)
{
    if (s == nullptr) return;
    Voice* free = nullptr; Voice* oldest = nullptr; int active = 0;
    for (auto& v : voices) {
        if (! v.active) { if (free == nullptr) free = &v; continue; }
        if (! v.killing) {
            ++active;
            if (oldest == nullptr || (v.releasing && ! oldest->releasing)
                || (v.releasing == oldest->releasing && v.age < oldest->age)) oldest = &v;
        }
    }
    if (active >= maxPolyphony && oldest != nullptr) oldest->killing = true;   // robo suave
    if (free == nullptr) free = oldest;
    if (free == nullptr) return;
    *free = Voice();
    free->active = free->held = true;
    free->s = s; free->section = section; free->note = note;
    free->inc = std::pow (2.0, (note - s->root + s->tune) / 12.0) * s->rate / sampleRate;
    free->gain = s->gain * (0.15f + 0.85f * velocity * velocity);
    free->age = ++counter;
}

void Engine::noteOff (int note, bool pedalDown)
{
    for (auto& v : voices)
        if (v.active && v.held && v.note == note) {
            v.held = false;
            if (pedalDown) v.sustained = true; else v.releasing = true;
        }
}
void Engine::pedalUp() { for (auto& v : voices) if (v.sustained) { v.sustained = false; v.releasing = true; } }
void Engine::releaseAll() { for (auto& v : voices) { v.held = v.sustained = false; v.releasing = true; } }
int Engine::activeVoices() const { int n = 0; for (auto& v : voices) n += v.active; return n; }

void Engine::render (std::array<juce::AudioBuffer<float>, 3>& buses, int start, int num, const VoiceParams& p)
{
    const float sr = (float) sampleRate;
    const float up = 1.0f / juce::jmax (1.0f, p.attack * sr);
    const float down = std::exp (-6.9f / juce::jmax (1.0f, p.release * sr));     // -60 dB
    const float kill = std::exp (-6.9f / (0.008f * sr));
    const float decay = std::exp (-1.0f / (0.25f * sr));
    const float lfoStep = juce::MathConstants<float>::twoPi * 5.4f / sr;

    for (auto& v : voices) {
        if (! v.active) continue;
        const auto& s = *v.s;
        const float* inL = s.data.getReadPointer (0);
        const float* inR = s.data.getReadPointer (s.data.getNumChannels() > 1 ? 1 : 0);
        float* outL = buses[(size_t) v.section].getWritePointer (0, start);
        float* outR = buses[(size_t) v.section].getWritePointer (1, start);
        const double bend = std::pow (2.0, p.bend / 12.0);
        bool attacking = v.env < 1.0f && ! v.releasing && v.pos < v.inc * p.attack * sr * 1.05;

        for (int i = 0; i < num; ++i) {
            if (v.killing) v.env *= kill;
            else if (v.releasing) v.env *= down;
            else if (attacking) { v.env = juce::jmin (1.0f, v.env + up); attacking = v.env < 1.0f; }
            else v.env = p.sustain + (v.env - p.sustain) * decay;

            const int k = (int) v.pos;
            const float t = (float) (v.pos - k);
            const int k1 = k + 1 < s.loopEnd ? k + 1 : s.loopStart;
            const float g = v.env * v.gain;
            outL[i] += g * (inL[k] + t * (inL[k1] - inL[k]));
            outR[i] += g * (inR[k] + t * (inR[k1] - inR[k]));

            double step = v.inc * bend;
            if (p.vibrato > 0.001f) {
                v.lfo += lfoStep;
                if (v.lfo > juce::MathConstants<float>::twoPi) v.lfo -= juce::MathConstants<float>::twoPi;
                step *= 1.0 + 0.0175 * p.vibrato * std::sin (v.lfo);
            }
            v.pos += step;
            while (v.pos >= s.loopEnd) v.pos -= (s.loopEnd - s.loopStart);
        }
        if ((v.releasing || v.killing) && v.env < 0.0002f) v.active = false;
    }
}
