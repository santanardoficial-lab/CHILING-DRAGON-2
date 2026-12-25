#include "Processor.h"

const ParamDef paramDefs[numP] = {
 {"bassVol","Bass Vol",0,1,0.8f,0},{"bassPan","Bass Pan",-1,1,0,0},{"celloVol","Cello Vol",0,1,0.8f,0},{"celloPan","Cello Pan",-1,1,0,0},
 {"violinVol","Violin Vol",0,1,0.8f,0},{"violinPan","Violin Pan",-1,1,0,0},{"attack","Attack",0.005f,4,0.12f,0.4f},{"release","Release",0.05f,8,1,1.2f},
 {"chorus","Chorus",0,1,0,0},{"reverb","Reverb",0,1,0.3f,0},{"master","Master",0,1,0.75f,0},{"tone","Tone",-1,1,0,0},
 {"time","Time",0,1,0.6f,0},{"pan","Pan",-1,1,0,0},{"cutoff","Filter",80,20000,18000,1500},{"reso","Resonance",0.5f,6,0.707f,1.5f},
 {"eqLow","EQ Low",-12,12,0,0},{"eqMid","EQ Mid",-12,12,0,0},{"eqHigh","EQ High",-12,12,0,0},{"width","Width",0,2,1,0},
 {"expression","Expression",0,1,1,0},{"sustain","Sustain",0,1,1,0},{"drive","Drive",0,1,0,0},{"layer","Layer",0,1,0,0}};

// bVol bPan cVol cPan vVol vPan | atk rel cho rev master tone time pan | cut reso lo mid hi width expr sus drive layer
const Preset presets[12] = {
 {"ORCHESTRA","Epic Cinematic Violin",{.5f,0,.6f,0,1,.1f, .12f,1.8f,.15f,.45f,.75f,.2f,.75f,0, 18000,.7f,0,0,2,1.3f,1,1,0,1}},
 {"ORCHESTRA","Dark Orchestra",{.9f,0,.9f,-.2f,.6f,.2f, .45f,2.2f,.05f,.5f,.75f,-.6f,.8f,0, 3200,.8f,3,-1,-4,1.2f,1,1,0,0}},
 {"ORCHESTRA","Heavy Legato",{.8f,0,1,-.1f,.9f,.2f, .7f,2.8f,.2f,.35f,.75f,-.1f,.65f,0, 9000,.7f,2,1,0,1.1f,1,1,.12f,0}},
 {"ORCHESTRA","Dragon Strings",{.85f,-.1f,.85f,0,.9f,.15f, .2f,2,.3f,.55f,.72f,.1f,.85f,0, 14000,.9f,3,0,2,1.6f,1,1,.1f,1}},
 {"TRAP & HIP HOP","Dark Trap Strings",{.4f,0,.8f,-.3f,.9f,.3f, .02f,.5f,.25f,.3f,.75f,-.3f,.45f,0, 2600,1.8f,0,2,-2,1.4f,1,.85f,.1f,0}},
 {"TRAP & HIP HOP","Heavy Drill Violin",{.5f,0,.5f,0,1,0, .005f,.25f,.1f,.18f,.72f,.3f,.3f,0, 7000,2.4f,-3,4,2,1,1,.65f,.45f,0}},
 {"TRAP & HIP HOP","Cinematic Trap",{.9f,0,.7f,-.2f,.8f,.2f, .05f,1.1f,.35f,.5f,.73f,-.15f,.7f,0, 5500,1.4f,4,-2,1,1.7f,1,.9f,.15f,0}},
 {"TRAP & HIP HOP","Urban Orchestra",{.7f,0,.9f,-.25f,.8f,.25f, .03f,.7f,.5f,.25f,.75f,0,.4f,0, 8500,1,2,-3,3,1.3f,1,.8f,.08f,1}},
 {"ROCK & METAL","Heavy Rock Strings",{.8f,0,.9f,-.4f,.9f,.4f, .01f,.4f,.15f,.2f,.68f,.25f,.35f,0, 11000,1.1f,2,4,2,1.4f,1,1,.7f,1}},
 {"ROCK & METAL","Dark Metal Violin",{.6f,0,.6f,0,1,0, .008f,.6f,.3f,.28f,.65f,-.25f,.5f,0, 4800,2,3,3,-1,1.2f,1,1,.9f,1}},
 {"CINEMATIC","Horror Violin",{.2f,0,.4f,-.5f,1,.4f, 1.6f,4,.9f,.75f,.7f,.4f,.95f,0, 6500,4,-6,2,4,1.9f,1,1,.2f,1}},
 {"CINEMATIC","Epic Dragon Ensemble",{1,0,1,-.25f,1,.25f, .25f,3,.25f,.6f,.68f,.05f,.9f,0, 17000,.8f,4,1,3,1.8f,1,1,.18f,1}}};

static juce::AudioProcessorValueTreeState::ParameterLayout layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int i = 0; i < numP; ++i) {
        auto& d = paramDefs[i];
        juce::NormalisableRange<float> r (d.lo, d.hi);
        if (d.mid > 0) r.setSkewForCentre (d.mid);
        if (i == layer) l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { d.id, 1 }, d.name, false));
        else l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { d.id, 1 }, d.name, r, d.def));
    }
    return l;
}

static juce::File sampleRoot()
{
    const auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
    const juce::File places[] = {
        exe.getParentDirectory().getSiblingFile ("Resources").getChildFile ("Samples"),
        exe.getSiblingFile ("Samples"),
        juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("ChillingDragon/Samples") };
    for (auto& f : places) if (f.isDirectory()) return f;
    return {};
}

static const char* defaultBank[] = { "Bass/bass.sfz", "Cello/cello.sfz", "Violin/violin.sfz" };

Processor::Processor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "CD", layout())
{
    for (int i = 0; i < numP; ++i) raw[(size_t) i] = state.getRawParameterValue (paramDefs[i].id);
    const auto root = sampleRoot();
    for (int s = 0; s < 3; ++s) {
        banks[(size_t) s] = root == juce::File() ? nullptr : loadBank (root.getChildFile (defaultBank[s]));
        if (banks[(size_t) s] == nullptr) banks[(size_t) s] = makeSynthBank (s);
    }
    loadPreset (0);
}

void Processor::setParam (int i, float value)
{
    if (auto* p = state.getParameter (paramDefs[i].id)) p->setValueNotifyingHost (p->convertTo0to1 (value));
}
void Processor::loadPreset (int i)
{
    current = juce::jlimit (0, 11, i);
    for (int k = 0; k < numP; ++k) setParam (k, presets[current].v[k]);
}

bool Processor::importBank (int s, const juce::File& f)
{
    auto bank = loadBank (f);
    if (bank == nullptr) return false;
    {
        const juce::SpinLock::ScopedLockType lock (bankLock);
        engine.reset();
        std::swap (banks[(size_t) s], bank);
        files[(size_t) s] = f.getFullPathName();
    }
    return true;   // el banco anterior se libera aqui, fuera del hilo de audio
}

juce::String Processor::bankInfo (int s) const
{
    static const char* n[] = { "Bass", "Cello", "Violin" };
    auto& b = banks[(size_t) s];
    return juce::String (n[s]) + ": " + (b->synthetic ? juce::String (juce::CharPointer_UTF8 ("SINT\xc3\x89TICO")) : juce::String ((int) b->samples.size()) + " muestras");
}

void Processor::prepareToPlay (double sr, int block)
{
    rate = sr;
    engine.prepare (sr);
    for (auto& b : buses) b.setSize (2, juce::jmax (1, block));
    const juce::dsp::ProcessSpec spec { sr, (juce::uint32) juce::jmax (1, block), 2 };
    filter.prepare (spec); filter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    for (auto* f : { &lowEq, &midEq, &highEq, &toneEq }) {
        *f->state = juce::dsp::IIR::ArrayCoefficients<float>::makeAllPass (sr, 1000.0f);
        f->prepare (spec);
    }
    chorusFx.prepare (spec); chorusFx.setCentreDelay (9.0f); chorusFx.setRate (0.6f); chorusFx.setDepth (0.25f); chorusFx.setFeedback (0.0f);
    reverbFx.setSampleRate (sr); reverbFx.reset();
    outL.reset (sr, 0.03); outR.reset (sr, 0.03);
    pedal = false; bend = mod = 0; cc11 = 1;
}

void Processor::handle (const juce::MidiMessage& m, const VoiceParams& vp)
{
    if (m.isNoteOn()) {
        const int note = m.getNoteNumber();
        const int zone = note < 48 ? 0 : (note < 65 ? 1 : 2);
        for (int s = 0; s < 3; ++s)
            if (get (layer) > 0.5f || s == zone)
                engine.noteOn (s, banks[(size_t) s]->find (note, m.getVelocity()), note, m.getFloatVelocity(), vp);
    }
    else if (m.isNoteOff()) engine.noteOff (m.getNoteNumber(), pedal);
    else if (m.isPitchWheel()) bend = (float) (m.getPitchWheelValue() - 8192) / 8192.0f * 2.0f;
    else if (m.isController()) {
        const int c = m.getControllerNumber(); const float v = (float) m.getControllerValue() / 127.0f;
        if (c == 1) mod = v;
        if (c == 11) cc11 = v;
        if (c == 64) { pedal = v >= 0.5f; if (! pedal) engine.pedalUp(); }
    }
    if (m.isAllNotesOff() || m.isAllSoundOff()) { engine.releaseAll(); pedal = false; }
}

void Processor::processBlock (juce::AudioBuffer<float>& out, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    out.clear();
    const int total = out.getNumSamples();
    keys.processNextMidiBuffer (midi, 0, total, true);
    const juce::SpinLock::ScopedTryLockType lock (bankLock);
    if (! lock.isLocked()) return;
    if (panicFlag.exchange (false)) { engine.releaseAll(); pedal = false; }

    // Se procesa en trozos para no redimensionar buffers en el hilo de audio
    const int chunk = buses[0].getNumSamples();
    auto it = midi.begin();
    for (int start = 0; start < total; start += chunk) {
        const int num = juce::jmin (chunk, total - start);
        for (auto& b : buses) b.clear (0, num);
        int done = 0;
        while (done < num) {
            VoiceParams vp { get (attack), get (release), get (sustain), bend, mod };
            while (it != midi.end() && (*it).samplePosition <= start + done) { handle ((*it).getMessage(), vp); ++it; }
            vp.bend = bend; vp.vibrato = mod;
            int n = num - done;
            if (it != midi.end()) n = juce::jmin (n, juce::jmax (1, (*it).samplePosition - start - done));
            engine.render (buses, done, n, vp);
            done += n;
        }
        float* chans[] = { out.getWritePointer (0, start), out.getWritePointer (1, start) };
        juce::AudioBuffer<float> view (chans, 2, num);
        for (int s = 0; s < 3; ++s) {
            const float vol = get (bassVol + s * 2), p = get (bassPan + s * 2);
            view.addFrom (0, 0, buses[(size_t) s], 0, 0, num, vol * juce::jmin (1.0f, 1.0f - p));
            view.addFrom (1, 0, buses[(size_t) s], 1, 0, num, vol * juce::jmin (1.0f, 1.0f + p));
        }
        effects (view, num);
    }
}

void Processor::effects (juce::AudioBuffer<float>& b, int num)
{
    using C = juce::dsp::IIR::ArrayCoefficients<float>;
    const double sr = rate;
    auto block = juce::dsp::AudioBlock<float> (b).getSubBlock (0, (size_t) num);
    juce::dsp::ProcessContextReplacing<float> ctx (block);
    auto* l = b.getWritePointer (0);
    auto* r = b.getWritePointer (1);

    const float d = get (drive);
    if (d > 0.001f) {
        const float g = 1.0f + d * 14.0f, comp = 1.0f / std::sqrt (g);
        for (int i = 0; i < num; ++i) { l[i] = std::tanh (l[i] * g) * comp; r[i] = std::tanh (r[i] * g) * comp; }
    }
    filter.setCutoffFrequency (juce::jmin (get (cutoff), (float) sr * 0.45f));
    filter.setResonance (get (reso));
    filter.process (ctx);
    auto db = [] (float x) { return juce::Decibels::decibelsToGain (x); };
    *lowEq.state  = C::makeLowShelf (sr, 180.0f, 0.707f, db (get (eqLow)));
    *midEq.state  = C::makePeakFilter (sr, 1100.0f, 0.8f, db (get (eqMid)));
    *highEq.state = C::makeHighShelf (sr, 6000.0f, 0.707f, db (get (eqHigh)));
    *toneEq.state = C::makeHighShelf (sr, 2200.0f, 0.5f, db (get (tone) * 10.0f));
    lowEq.process (ctx); midEq.process (ctx); highEq.process (ctx); toneEq.process (ctx);

    chorusFx.setMix (get (chorus) * 0.5f);
    chorusFx.process (ctx);

    juce::Reverb::Parameters rp;
    rp.roomSize = 0.3f + get (timeP) * 0.68f;
    rp.damping = 0.45f - get (tone) * 0.3f;
    rp.wetLevel = get (reverb) * 0.4f;
    rp.dryLevel = 0.5f * (1.0f - get (reverb) * 0.4f);
    rp.width = 1.0f;
    reverbFx.setParameters (rp);
    reverbFx.processStereo (l, r, num);

    const float level = std::pow (get (master), 2.0f) * 1.6f * std::pow (get (expression) * cc11, 1.5f);
    outL.setTargetValue (level * juce::jmin (1.0f, 1.0f - get (pan)));
    outR.setTargetValue (level * juce::jmin (1.0f, 1.0f + get (pan)));
    for (int i = 0; i < num; ++i) {
        const float mid = 0.5f * (l[i] + r[i]), side = 0.5f * (l[i] - r[i]) * get (width);
        l[i] = std::tanh ((mid + side) * outL.getNextValue());   // limitador suave
        r[i] = std::tanh ((mid - side) * outR.getNextValue());
    }
}

void Processor::getStateInformation (juce::MemoryBlock& dest)
{
    auto tree = state.copyState();
    tree.setProperty ("preset", current, nullptr);
    for (int i = 0; i < 3; ++i) tree.setProperty ("file" + juce::String (i), files[(size_t) i], nullptr);
    for (int i = 0; i < 4; ++i) tree.setProperty ("slot" + juce::String (i), slots[(size_t) i], nullptr);
    if (auto xml = tree.createXml()) copyXmlToBinary (*xml, dest);
}
void Processor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName ("CD")) return;
    auto tree = juce::ValueTree::fromXml (*xml);
    state.replaceState (tree);
    current = juce::jlimit (0, 11, (int) tree.getProperty ("preset", 0));
    for (int i = 0; i < 4; ++i) slots[(size_t) i] = (int) tree.getProperty ("slot" + juce::String (i), slots[(size_t) i]);
    for (int i = 0; i < 3; ++i) {
        const auto path = tree.getProperty ("file" + juce::String (i)).toString();
        if (juce::File::isAbsolutePath (path)) importBank (i, juce::File (path));
    }
}

#ifdef JucePlugin_PluginCode
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processor(); }
#endif
