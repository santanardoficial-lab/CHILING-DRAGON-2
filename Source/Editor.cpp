#include "Processor.h"
#include <BinaryData.h>

namespace {
const juce::Colour gold (0xffd9b26a), fire (0xffff5a14), dark (0xff0d0706), red (0xffb3120c);
constexpr int W = 1536, H = 1136;

struct Look : juce::LookAndFeel_V4 {
    Look() {
        setColour (juce::TextButton::buttonColourId, dark);
        setColour (juce::TextButton::buttonOnColourId, red);
        setColour (juce::TextButton::textColourOffId, juce::Colours::white);
        setColour (juce::ComboBox::backgroundColourId, dark);
        setColour (juce::ComboBox::outlineColourId, gold);
        setColour (juce::PopupMenu::backgroundColourId, dark);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, red);
    }
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override {
        auto b = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (2);
        const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f, a = a0 + pos * (a1 - a0);
        const auto c = b.getCentre();
        g.setColour (juce::Colours::black); g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
        g.setColour (gold.darker (0.4f)); g.drawEllipse (c.x - r, c.y - r, 2 * r, 2 * r, 2.0f);
        juce::Path arc; arc.addCentredArc (c.x, c.y, r - 5, r - 5, 0, a0, a, true);
        g.setColour (fire); g.strokePath (arc, juce::PathStrokeType (4.0f));
        const float k = r * 0.68f;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff5a4038), c.x, c.y - k, dark, c.x, c.y + k, false));
        g.fillEllipse (c.x - k, c.y - k, 2 * k, 2 * k);
        g.setColour (juce::Colours::white);
        g.drawLine (juce::Line<float> (c.getPointOnCircumference (k * 0.35f, a), c.getPointOnCircumference (k * 0.95f, a)), 3.0f);
    }
};

struct PresetList : juce::Component {
    Processor& p; int open[4] { 1, 1, 1, 1 };
    PresetList (Processor& pr) : p (pr) {}
    // fila >= 0: preset; fila < 0: categoria -(n+1)
    std::vector<int> rows() const {
        std::vector<int> r; const int first[] { 0, 4, 8, 10, 12 };
        for (int c = 0; c < 4; ++c) { r.push_back (-(c + 1)); if (open[c]) for (int i = first[c]; i < first[c + 1]; ++i) r.push_back (i); }
        return r;
    }
    void paint (juce::Graphics& g) override {
        g.fillAll (dark); int y = 0; const int first[] { 0, 4, 8, 10 };
        for (int row : rows()) {
            const bool cat = row < 0;
            if (row == p.getCurrentProgram()) { g.setColour (red); g.fillRect (0, y, getWidth(), 29); }
            g.setColour (cat ? gold : juce::Colours::white);
            g.setFont (juce::FontOptions (cat ? 20.0f : 19.0f, cat ? juce::Font::bold : juce::Font::plain));
            const juce::String text = cat ? juce::String (open[-row - 1] ? "- " : "+ ") + presets[first[-row - 1]].category : juce::String (presets[row].name);
            g.drawText (text, cat ? 10 : 36, y, getWidth() - 40, 29, juce::Justification::centredLeft);
            y += 29;
        }
    }
    void mouseDown (const juce::MouseEvent& e) override {
        const auto r = rows(); const int i = e.y / 29;
        if (i < 0 || i >= (int) r.size()) return;
        if (r[(size_t) i] < 0) open[-r[(size_t) i] - 1] ^= 1; else p.loadPreset (r[(size_t) i]);
        repaint();
    }
};

struct Canvas : juce::Component, private juce::Timer {
    Processor& p;
    juce::Image bg = juce::ImageCache::getFromMemory (BinaryData::background_jpg, BinaryData::background_jpgSize);
    struct Knob { std::unique_ptr<juce::Slider> s; std::unique_ptr<juce::SliderParameterAttachment> a; };
    std::vector<Knob> knobs;
    PresetList list { p };
    juce::MidiKeyboardComponent keyboard { p.keys, juce::MidiKeyboardComponent::horizontalKeyboard };
    juce::ComboBox box;
    juce::TextButton save { "SAVE" }, prev { "<<" }, next { ">>" }, stop { "STOP" }, play { "PLAY" }, folder { "SAMPLES" }, layerB { "LAYER" };
    juce::TextButton slot[4], clear[4];
    std::unique_ptr<juce::ButtonParameterAttachment> layerA;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::String status;
    int previewTicks = 0;

    void knob (int id, int cx, int cy, int r) {
        Knob k;
        k.s = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox);
        k.s->setBounds (cx - r, cy - r, 2 * r, 2 * r);
        k.s->setPopupDisplayEnabled (true, false, this);
        k.a = std::make_unique<juce::SliderParameterAttachment> (*p.state.getParameter (paramDefs[id].id), *k.s);
        k.s->setDoubleClickReturnValue (true, paramDefs[id].def);
        addAndMakeVisible (*k.s);
        knobs.push_back (std::move (k));
    }
    void button (juce::Button& b, juce::Rectangle<int> r, std::function<void()> f) {
        b.setBounds (r); b.onClick = std::move (f); addAndMakeVisible (b);
    }

    Canvas (Processor& pr) : p (pr) {
        const int sec[][3] { {bassVol,609,87},{bassPan,697,87},{celloVol,1038,87},{celloPan,1126,87},{violinVol,1303,87},{violinPan,1391,87} };
        for (auto& s : sec) knob (s[0], s[1], s[2], 28);
        knob (attack, 503, 726, 42); knob (release, 655, 660, 42); knob (master, 933, 661, 68);
        knob (chorus, 1215, 660, 42); knob (reverb, 1382, 726, 42); knob (timeP, 797, 761, 34); knob (tone, 1074, 761, 34);
        const int extra[] { pan, cutoff, reso, eqLow, eqMid, eqHigh, width, expression, sustain, drive };
        for (int i = 0; i < 10; ++i) knob (extra[i], 80 + i * 128, 1062, 33);
        button (layerB, { 1360, 1045, 140, 40 }, [] {});
        layerB.setClickingTogglesState (true);
        layerA = std::make_unique<juce::ButtonParameterAttachment> (*p.state.getParameter ("layer"), layerB);

        for (int i = 0; i < 12; ++i) box.addItem (presets[i].name, i + 1);
        box.setBounds (32, 196, 272, 42); box.onChange = [this] { if (box.getSelectedId() > 0 && box.getSelectedId() - 1 != p.getCurrentProgram()) p.loadPreset (box.getSelectedId() - 1); };
        addAndMakeVisible (box);
        button (save, { 312, 196, 52, 42 }, [this] { savePreset(); });
        button (prev, { 34, 250, 48, 38 }, [this] { p.loadPreset ((p.getCurrentProgram() + 11) % 12); });
        button (next, { 88, 250, 48, 38 }, [this] { p.loadPreset ((p.getCurrentProgram() + 1) % 12); });
        button (stop, { 142, 250, 70, 38 }, [this] { previewOff(); p.keys.allNotesOff (0); p.panic(); });
        button (play, { 218, 250, 66, 38 }, [this] { previewOff(); for (int n : { 36, 55, 62, 72 }) p.keys.noteOn (1, n, 0.8f); previewTicks = 45; });
        button (folder, { 290, 250, 74, 38 }, [this] { importMenu(); });
        list.setBounds (32, 303, 335, 474); addAndMakeVisible (list);

        const juce::Rectangle<int> at[4] { {32,848,158,58}, {205,848,154,58}, {32,924,158,58}, {205,924,154,58} };
        for (int i = 0; i < 4; ++i) {
            button (slot[i], at[i], [this, i] { auto& s = p.slots[(size_t) i]; if (s < 0) s = p.getCurrentProgram(); else p.loadPreset (s); });
            button (clear[i], at[i].withLeft (at[i].getRight() - 24).withHeight (24), [this, i] { p.slots[(size_t) i] = -1; });
            clear[i].setButtonText ("x");
        }
        keyboard.setAvailableRange (24, 96);
        keyboard.setBounds (438, 842, 1032, 154);
        keyboard.setKeyWidth (1032.0f / 43.0f);
        keyboard.setScrollButtonsVisible (false);
        addAndMakeVisible (keyboard);
        setSize (W, H);
        startTimerHz (20);
    }
    ~Canvas() override { previewOff(); }

    void previewOff() { if (previewTicks > 0) for (int n : { 36, 55, 62, 72 }) p.keys.noteOff (1, n, 0.0f); previewTicks = 0; }
    void timerCallback() override {
        if (previewTicks > 0 && previewTicks-- == 1) { previewTicks = 1; previewOff(); }
        box.setSelectedId (p.getCurrentProgram() + 1, juce::dontSendNotification);
        for (int i = 0; i < 4; ++i) {
            const int s = p.slots[(size_t) i];
            slot[i].setButtonText (s < 0 ? juce::String ("+ guardar") : juce::String (presets[s].name));
            slot[i].setToggleState (s == p.getCurrentProgram(), juce::dontSendNotification);
        }
        list.repaint();
    }
    void savePreset() {
        chooser = std::make_unique<juce::FileChooser> ("Guardar preset", juce::File(), "*.cdpreset");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode, [this] (const juce::FileChooser& c) {
            if (c.getResult() == juce::File()) return;
            juce::MemoryBlock m; p.getStateInformation (m);
            status = c.getResult().withFileExtension ("cdpreset").replaceWithData (m.getData(), m.getSize()) ? "Preset guardado" : "No se pudo guardar";
            repaint();
        });
    }
    void importMenu() {
        juce::PopupMenu m;
        m.addItem (1, "Importar Bass (SFZ/WAV)"); m.addItem (2, "Importar Cello (SFZ/WAV)"); m.addItem (3, "Importar Violin (SFZ/WAV)"); m.addItem (4, "Abrir preset guardado");
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (folder), [safe = juce::Component::SafePointer<Canvas> (this)] (int r) {
            if (safe == nullptr || r == 0) return;
            safe->chooser = std::make_unique<juce::FileChooser> ("Abrir", juce::File(), r == 4 ? "*.cdpreset" : "*.sfz;*.wav;*.aif;*.flac");
            safe->chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe, r] (const juce::FileChooser& c) {
                const auto f = c.getResult();
                if (safe == nullptr || ! f.existsAsFile()) return;
                if (r == 4) { juce::MemoryBlock mb; if (f.loadFileAsData (mb)) safe->p.setStateInformation (mb.getData(), (int) mb.getSize()); }
                else safe->status = safe->p.importBank (r - 1, f) ? "Banco cargado" : "Archivo no valido";
                safe->repaint();
            });
        });
    }
    void paint (juce::Graphics& g) override {
        g.fillAll (dark);
        g.drawImageAt (bg, 0, 0);
        g.setColour (gold); g.drawHorizontalLine (1025, 0.0f, (float) W);
        g.setFont (juce::FontOptions (17.0f, juce::Font::bold));
        const char* names[] { "PAN", "FILTER", "RESONANCE", "EQ LOW", "EQ MID", "EQ HIGH", "WIDTH", "EXPRESSION", "SUSTAIN", "DRIVE" };
        for (int i = 0; i < 10; ++i) g.drawText (names[i], 20 + i * 128, 1100, 120, 24, juce::Justification::centred);
        g.setFont (juce::FontOptions (13.0f));
        g.setColour (dark); g.fillRect (560, 999, 800, 22); g.setColour (gold);
        g.drawText (p.bankInfo (0) + "  |  " + p.bankInfo (1) + "  |  " + p.bankInfo (2) + "   " + status, 430, 1000, 1040, 20, juce::Justification::centred);
    }
};

struct Editor : juce::AudioProcessorEditor {
    Look look; std::unique_ptr<Canvas> canvas;
    Editor (Processor& p) : AudioProcessorEditor (p) {
        setLookAndFeel (&look);
        canvas = std::make_unique<Canvas> (p);
        addAndMakeVisible (*canvas);
        setResizable (true, true);
        setResizeLimits (768, 568, W, H);
        getConstrainer()->setFixedAspectRatio ((double) W / H);
        setSize (1152, 852);
    }
    ~Editor() override { canvas.reset(); setLookAndFeel (nullptr); }
    void resized() override { if (canvas) canvas->setTransform (juce::AffineTransform::scale ((float) getWidth() / W)); }
};
}

juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
