#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout VolterraAudioProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout L;

    auto add = [&L](const juce::String& id, const juce::String& name, char type, float def, const char* opts)
    {
        if (type == 'b')
            L.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { id, 1 }, name, def > .5f));
        else if (type == 'm')
            L.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { id, 1 }, name,
                  juce::StringArray::fromTokens(opts, "|", ""), (int) def));
        else
            L.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { id, 1 }, name,
                  juce::NormalisableRange<float>(0.f, 1.f), def,
                  juce::AudioParameterFloatAttributes()
                      .withStringFromValueFunction([](float v, int) { return juce::String(juce::roundToInt(v * 100.f)) + "%"; })
                      .withValueFromStringFunction([](const juce::String& t) { return juce::jlimit(0.f, 1.f, t.getFloatValue() / 100.f); })));
    };

    L.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { "synth", 1 }, "Synth",
          juce::StringArray { "Prophet-5", "Jupiter-8", "Juno-106" }, 0));
    L.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "tape_att", 1 }, "Tape Attached", true));

    for (int i = 0; i < kNumTape; ++i)
        add(kTape[i].id, juce::String("Tape ") + kTape[i].label, kTape[i].type, kTape[i].def, kTape[i].opts);

    static const char* pre[3] = { "P5 ", "J8 ", "J106 " };
    for (int s = 0; s < 3; ++s)
    {
        const auto d = getDef(s);
        for (int i = 0; i < d.n; ++i)
            add(pid(s, i), juce::String(pre[s]) + d.ctl[i].sec + " " + d.ctl[i].label,
                d.ctl[i].type, d.ctl[i].def, d.ctl[i].opts);
    }
    return L;
}

VolterraAudioProcessor::VolterraAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "VOLTERRA", createLayout())
{
    for (int s = 0; s < 3; ++s)
    {
        rp[(size_t) s].fill(nullptr);
        const auto d = getDef(s);
        for (int i = 0; i < d.n; ++i)
            if (d.ctl[i].role != RNone)
                rp[(size_t) s][(size_t) d.ctl[i].role] = apvts.getRawParameterValue(pid(s, i));
    }
    synthP  = apvts.getRawParameterValue("synth");
    tapeAtt = apvts.getRawParameterValue("tape_att");
    for (int i = 0; i < kNumTape; ++i)
        tapeP[i] = apvts.getRawParameterValue(kTape[i].id);
}

void VolterraAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    engine.prepare(sampleRate);
    chorus.prep(sampleRate);
    tape.prep(sampleRate);
    scratch.assign((size_t) juce::jmax(samplesPerBlock, 4096), 0.f);
    lastSynth = -1;
}

bool VolterraAudioProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void VolterraAudioProcessor::readParams(dsp::P& p, int s)
{
    auto& r = rp[(size_t) s];
    auto has = [&](int k) { return r[(size_t) k] != nullptr; };
    auto g = [&](int k, float d) { auto* q = r[(size_t) k]; return q != nullptr ? q->load() : d; };

    p.o1Semi = (has(RO1Freq) ? (g(RO1Freq, .5f) - .5f) * 24.f : 0.f)
             + (has(RO1Range) ? (g(RO1Range, 1.f) - 1.f) * 12.f : 0.f);
    p.o2Semi = (has(RO2Freq) ? (g(RO2Freq, .5f) - .5f) * 24.f : 0.f)
             + (has(RO2Range) ? (g(RO2Range, 1.f) - 1.f) * 12.f : 0.f)
             + (has(RO2Fine) ? (g(RO2Fine, .5f) - .5f) * 2.f : 0.f);
    p.o1PW = g(RO1PW, .5f);
    p.o2PW = g(RO2PW, .5f);

    if (has(RO1Wave))
    {
        const int w = (int)(g(RO1Wave, 1.f) + .5f);
        p.o1Tri = (w == 0); p.o1Saw = (w == 1); p.o1Pulse = (w >= 2); p.o1Sq = (w == 3);
    }
    else
    {
        p.o1Saw = g(RO1Saw, 1.f) > .5f; p.o1Pulse = g(RO1Pulse, 0.f) > .5f;
        p.o1Tri = g(RO1Tri, 0.f) > .5f; p.o1Sq = false;
    }

    p.o2On = has(RMix2);
    p.o2Noise = false;
    if (has(RO2Wave))
    {
        const int w = (int)(g(RO2Wave, 1.f) + .5f);
        p.o2Tri = (w == 0); p.o2Saw = (w == 1); p.o2Pulse = (w == 2); p.o2Noise = (w == 3);
    }
    else
    {
        p.o2Saw = g(RO2Saw, 1.f) > .5f; p.o2Pulse = g(RO2Pulse, 0.f) > .5f; p.o2Tri = g(RO2Tri, 0.f) > .5f;
    }
    p.sync = g(RSync, 0.f) > .5f;

    p.m1 = g(RMix1, 1.f);
    p.m2 = g(RMix2, 0.f);
    p.sub = g(RSub, 0.f);
    p.noise = g(RNoise, 0.f);

    p.cut = g(RCut, .6f);
    p.res = g(RRes, .15f);
    p.envAmt = g(REnvAmt, .3f);
    p.keyFol = (s == 0) ? g(RKeyFol, 1.f) * .5f : g(RKeyFol, .5f);
    p.poles = has(RPoles) ? (((int)(g(RPoles, 1.f) + .5f) == 1) ? 4 : 2) : 4;

    p.aA = g(RAA, .02f); p.aD = g(RAD, .4f); p.aS = g(RAS, .7f); p.aR = g(RAR, .3f);
    p.fA = has(RFA) ? g(RFA, .02f) : p.aA;
    p.fD = has(RFD) ? g(RFD, .4f)  : p.aD;
    p.fS = has(RFS) ? g(RFS, .4f)  : p.aS;
    p.fR = has(RFR) ? g(RFR, .3f)  : p.aR;

    p.lfoRate = .1f * std::pow(200.f, g(RLfoRate, .4f));
    p.lfoPitch = g(RLfoPitch, 0.f) * 2.f;
    p.lfoFilt = g(RLfoFilt, 0.f);
    p.lfoPWM = has(RLfoPWM) ? g(RLfoPWM, .3f) : 0.f;

    p.hpfHz = 0.f;
    if (has(RHpf))
    {
        const float v = g(RHpf, 0.f);
        if (s == 2) { static const float t[4] = { 0.f, 100.f, 250.f, 600.f }; p.hpfHz = t[juce::jlimit(0, 3, (int)(v + .5f))]; }
        else p.hpfHz = v < .02f ? 0.f : 20.f * std::exp2(v * 7.f);
    }

    p.vol = g(RVol, .7f);
    p.vca = g(RVca, .7f) / .7f;   // VCA Level: default position = unity, fully up = +3 dB
    p.glide = g(RGlide, 0.f);
    p.bend = has(RBend) ? g(RBend, .17f) * 12.f : 2.f;

    const int as = has(RAssign) ? (int)(g(RAssign, 0.f) + .5f) : -1;
    p.uni = (g(RUnison, 0.f) > .5f) || as == 2;
    p.mono = (as == 3);
    p.ch1 = (s == 2) && g(RChor1, 0.f) > .5f;
    p.ch2 = (s == 2) && g(RChor2, 0.f) > .5f;
}

void VolterraAudioProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buf.getNumSamples();
    buf.clear();
    keyboardState.processNextMidiBuffer(midi, 0, n, true);

    const int s = juce::jlimit(0, 2, (int)(synthP->load() + .5f));
    if (s != lastSynth) { engine.allOff(); lastSynth = s; }

    dsp::P p;
    readParams(p, s);
    if (scratch.size() < (size_t) n) scratch.resize((size_t) n, 0.f);

    int pos = 0;
    auto renderTo = [&](int upto)
    {
        if (upto > pos)
        {
            engine.render(scratch.data() + pos, upto - pos, p, bend.load(), modWheel.load());
            pos = upto;
        }
    };

    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        renderTo(juce::jlimit(0, n, meta.samplePosition));
        if (m.isNoteOn())                      engine.noteOn(m.getNoteNumber(), m.getFloatVelocity(), p);
        else if (m.isNoteOff())                engine.noteOff(m.getNoteNumber());
        else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allOff();
        else if (m.isPitchWheel())             bend.store((float) m.getPitchWheelValue() / 16383.f);
        else if (m.isControllerOfType(1))      modWheel.store((float) m.getControllerValue() / 127.f);
    }
    renderTo(n);

    float* L = buf.getWritePointer(0);
    float* R = buf.getNumChannels() > 1 ? buf.getWritePointer(1) : buf.getWritePointer(0);

    for (int i = 0; i < n; ++i)
    {
        const float x = std::tanh(scratch[(size_t) i]);
        if (s == 2) chorus.process(x, p.ch1, p.ch2, L[i], R[i]);
        else        { L[i] = x; R[i] = x; }
    }

    if (tapeAtt->load() > .5f && tapeP[8]->load() > .5f && buf.getNumChannels() > 1)
    {
        dsp::TP t;
        t.drive = tapeP[0]->load(); t.bias = tapeP[1]->load(); t.tone = tapeP[2]->load();
        t.wow = tapeP[3]->load();   t.flut = tapeP[4]->load(); t.mix = tapeP[5]->load();
        t.out = tapeP[6]->load();   t.speed = (int)(tapeP[7]->load() + .5f);
        tape.process(L, R, n, t);
        tapeLevel.store(tape.meter);
    }
    else
        tapeLevel.store(0.f);
}

juce::AudioProcessorEditor* VolterraAudioProcessor::createEditor() { return new VolterraEditor(*this); }

// ------------------------------------------------------------------ presets
juce::File VolterraAudioProcessor::getPresetDir()
{
   #if JUCE_MAC
    auto base = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Application Support");
   #else
    auto base = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
   #endif
    auto dir = base.getChildFile("Volterra").getChildFile("Presets");
    dir.createDirectory();
    return dir;
}

juce::StringArray VolterraAudioProcessor::getPresetNames() const
{
    juce::StringArray names;
    for (auto& f : getPresetDir().findChildFiles(juce::File::findFiles, false, "*.voltpreset"))
        names.add(f.getFileNameWithoutExtension());
    names.sortNatural();
    return names;
}

bool VolterraAudioProcessor::savePreset(const juce::String& rawName)
{
    const auto name = juce::File::createLegalFileName(rawName.trim());
    if (name.isEmpty()) return false;

    juce::XmlElement xml("VolterraPreset");
    xml.setAttribute("version", 1);
    xml.setAttribute("name", name);
    for (auto* prm : getParameters())
        if (auto* rp2 = dynamic_cast<juce::RangedAudioParameter*>(prm))
        {
            auto* e = xml.createNewChildElement("P");
            e->setAttribute("id", rp2->paramID);
            e->setAttribute("v", (double) rp2->getValue());
        }

    if (! xml.writeTo(getPresetDir().getChildFile(name + ".voltpreset"))) return false;
    currentPreset = name;
    return true;
}

bool VolterraAudioProcessor::loadPreset(const juce::String& name)
{
    auto xml = juce::XmlDocument::parse(getPresetDir().getChildFile(name + ".voltpreset"));
    if (xml == nullptr || ! xml->hasTagName("VolterraPreset")) return false;

    // load the synth selector first so the editor switches panel before values arrive
    for (int pass = 0; pass < 2; ++pass)
        for (auto* e : xml->getChildWithTagNameIterator("P"))
        {
            const auto id = e->getStringAttribute("id");
            if ((id == "synth") != (pass == 0)) continue;
            if (auto* prm = apvts.getParameter(id))
                prm->setValueNotifyingHost(juce::jlimit(0.f, 1.f, (float) e->getDoubleAttribute("v")));
        }
    currentPreset = name;
    return true;
}

bool VolterraAudioProcessor::deletePreset(const juce::String& name)
{
    const bool ok = getPresetDir().getChildFile(name + ".voltpreset").deleteFile();
    if (ok && currentPreset == name) currentPreset = {};
    return ok;
}

void VolterraAudioProcessor::initPreset(bool keepSynth)
{
    for (auto* prm : getParameters())
        if (auto* rp2 = dynamic_cast<juce::RangedAudioParameter*>(prm))
        {
            if (keepSynth && (rp2->paramID == "synth" || rp2->paramID == "tape_att")) continue;
            rp2->setValueNotifyingHost(rp2->getDefaultValue());
        }
    currentPreset = {};
}

void VolterraAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    apvts.state.setProperty("preset", currentPreset, nullptr);
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void VolterraAudioProcessor::setStateInformation(const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (xml != nullptr && xml->hasTagName(apvts.state.getType()))
    {
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
        currentPreset = apvts.state.getProperty("preset").toString();
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VolterraAudioProcessor(); }
