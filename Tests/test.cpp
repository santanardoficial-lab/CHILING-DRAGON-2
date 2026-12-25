#include "../Source/Processor.h"
#include <cstdio>
int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    Processor p; p.prepareToPlay (44100, 512);
    int fails = 0;
    auto check = [&] (bool ok, const juce::String& m) { std::printf ("%s %s\n", ok ? "OK " : "FALLO", m.toRawUTF8()); fails += ! ok; };
    for (int s = 0; s < 3; ++s) std::printf ("%s\n", p.bankInfo (s).toRawUTF8());
    std::vector<float> prints;
    for (int k = 0; k < 12; ++k) {
        p.prepareToPlay (44100, 512); p.loadPreset (k);
        juce::AudioBuffer<float> b (2, 512); float energy = 0, diff = 0, peak = 0; bool finite = true;
        for (int blk = 0; blk < 300; ++blk) {
            juce::MidiBuffer m;
            if (blk == 0) for (int n : { 36, 55, 72 }) m.addEvent (juce::MidiMessage::noteOn (1, n, 0.8f), 0);
            p.processBlock (b, m);
            for (int i = 0; i < 512; ++i) { const float x = b.getSample (0, i); finite &= std::isfinite (x); energy += x * x; peak = std::max (peak, std::abs (x));
                                            if (i) diff += std::abs (x - b.getSample (0, i - 1)); }
        }
        const float rms = std::sqrt (energy / (300 * 512));
        check (finite && rms > 0.005f && peak <= 1.0f, juce::String (presets[k].name) + " rms=" + juce::String (rms, 3) + " pico=" + juce::String (peak, 2) + " brillo=" + juce::String (diff / (300 * 512), 4));
    }
    p.prepareToPlay (44100, 512); p.loadPreset (11);
    juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
    for (int n = 36; n < 80; ++n) m.addEvent (juce::MidiMessage::noteOn (1, n, 0.7f), 0);
    const auto t0 = juce::Time::getMillisecondCounterHiRes();
    for (int i = 0; i < 400; ++i) { p.processBlock (b, m); m.clear(); }
    const double secs = (juce::Time::getMillisecondCounterHiRes() - t0) / 1000.0;
    check (p.voiceCount() >= 64, "polifonia activa = " + juce::String (p.voiceCount()));
    check (secs < 400 * 512 / 44100.0, "CPU: " + juce::String (100.0 * secs / (400 * 512 / 44100.0), 1) + "% de tiempo real");
    p.panic(); for (int i = 0; i < 1200; ++i) p.processBlock (b, m);
    check (p.voiceCount() == 0, "todas las voces se liberan");
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    ed->setSize (1536, 1136);
    juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
    auto img = ed->createComponentSnapshot (ed->getLocalBounds());
    juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile ("captura.png"); f.deleteFile();
    juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
    return fails;
}
