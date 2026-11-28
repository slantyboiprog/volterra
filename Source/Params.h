#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// What a panel control does inside the shared engine. RNone = panel-only (stored, not yet wired).
enum Role {
    RNone = 0, RGlide, RO1Freq, RO1PW, RO1Saw, RO1Pulse, RO1Tri, RO1Wave, RO1Range,
    RO2Freq, RO2Fine, RO2PW, RO2Saw, RO2Pulse, RO2Tri, RO2Wave, RO2Range, RSync,
    RSub, RNoise, RMix1, RMix2, RCut, RRes, REnvAmt, RKeyFol,
    RFA, RFD, RFS, RFR, RAA, RAD, RAS, RAR,
    RLfoRate, RLfoPitch, RLfoFilt, RLfoPWM, RUnison, RAssign, RVol, RHpf, RPoles,
    RChor1, RChor2, RBend, RVca, NumRoles
};

// type: k = knob, s = slider, b = button, m = multi-switch ("a|b|c", def = default index)
struct Ctl { const char* sec; const char* label; char type; float def; const char* opts; int role; };
struct SynthDef { const char* name; const Ctl* ctl; int n; const char* breakAfter; };

inline const Ctl kProphet[] = {
    {"Controllers","Glide",'k',0.f,"",RGlide},
    {"Controllers","Tune",'k',.5f,"",RNone},
    {"Controllers","Gl.On",'b',0.f,"",RNone},

    {"Oscillator A","Freq",'k',.5f,"",RO1Freq},
    {"Oscillator A","PW",'k',.5f,"",RO1PW},
    {"Oscillator A","Saw",'b',1.f,"",RO1Saw},
    {"Oscillator A","Pulse",'b',0.f,"",RO1Pulse},
    {"Oscillator A","Sync",'b',0.f,"",RSync},

    {"Oscillator B","Freq",'k',.5f,"",RO2Freq},
    {"Oscillator B","Fine",'k',.5f,"",RO2Fine},
    {"Oscillator B","PW",'k',.5f,"",RO2PW},
    {"Oscillator B","Saw",'b',1.f,"",RO2Saw},
    {"Oscillator B","Tri",'b',0.f,"",RO2Tri},
    {"Oscillator B","Pulse",'b',0.f,"",RO2Pulse},
    {"Oscillator B","LoFreq",'b',0.f,"",RNone},
    {"Oscillator B","Keybd",'b',1.f,"",RNone},

    {"Mixer","Osc A",'k',.7f,"",RMix1},
    {"Mixer","Osc B",'k',.5f,"",RMix2},
    {"Mixer","Noise",'k',0.f,"",RNoise},

    {"Filter","Cutoff",'k',.6f,"",RCut},
    {"Filter","Reson",'k',.15f,"",RRes},
    {"Filter","Env",'k',.3f,"",REnvAmt},
    {"Filter","Keybd",'m',1.f,"Off|1/2|Full",RKeyFol},

    {"Filter envelope","A",'k',.02f,"",RFA},
    {"Filter envelope","D",'k',.4f,"",RFD},
    {"Filter envelope","S",'k',.4f,"",RFS},
    {"Filter envelope","R",'k',.3f,"",RFR},

    {"Amp envelope","A",'k',.02f,"",RAA},
    {"Amp envelope","D",'k',.4f,"",RAD},
    {"Amp envelope","S",'k',.7f,"",RAS},
    {"Amp envelope","R",'k',.3f,"",RAR},

    {"Poly-Mod","FiltEnv",'k',0.f,"",RNone},
    {"Poly-Mod","Osc B",'k',0.f,"",RNone},
    {"Poly-Mod","Freq A",'b',0.f,"",RNone},
    {"Poly-Mod","PW A",'b',0.f,"",RNone},
    {"Poly-Mod","Filter",'b',0.f,"",RNone},

    {"Wheel-Mod","LFO",'k',.4f,"",RLfoRate},
    {"Wheel-Mod","Mix",'k',0.f,"",RNone},
    {"Wheel-Mod","Shape",'m',0.f,"Tri|Saw|Sq",RNone},
    {"Wheel-Mod","Freq A",'b',0.f,"",RNone},
    {"Wheel-Mod","Freq B",'b',0.f,"",RNone},
    {"Wheel-Mod","PW",'b',0.f,"",RNone},
    {"Wheel-Mod","Filter",'b',0.f,"",RNone},

    {"Output","Unison",'b',0.f,"",RUnison},
    {"Output","Release",'b',0.f,"",RNone},
    {"Output","Preset",'m',0.f,"Man|1|2|3",RNone},
    {"Output","Volume",'k',.7f,"",RVol},
};

inline const Ctl kJupiter[] = {
    {"Controllers","Porta",'k',0.f,"",RGlide},
    {"Controllers","Bend",'k',.17f,"",RBend},
    {"Controllers","Hold",'b',0.f,"",RNone},
    {"Controllers","Tempo",'k',.5f,"",RNone},

    {"Assign mode","Mode",'m',0.f,"Poly 1|Poly 2|Unison|Solo",RAssign},

    {"LFO","Rate",'k',.4f,"",RLfoRate},
    {"LFO","Delay",'k',0.f,"",RNone},
    {"LFO","Wave",'m',0.f,"Sin|Saw|Sq|Rnd",RNone},

    {"VCO modulator","LFO",'k',0.f,"",RLfoPitch},
    {"VCO modulator","Env",'k',0.f,"",RNone},
    {"VCO modulator","Dest",'m',0.f,"Both|VCO1|VCO2",RNone},

    {"VCO-1","Range",'m',1.f,"16'|8'|4'|2'",RO1Range},
    {"VCO-1","Wave",'m',1.f,"Tri|Saw|Pulse|Sq",RO1Wave},
    {"VCO-1","PW",'k',.5f,"",RO1PW},
    {"VCO-1","PWM",'m',0.f,"Man|LFO|Env",RNone},
    {"VCO-1","Keyfol",'b',1.f,"",RNone},

    {"VCO-2","Range",'m',1.f,"16'|8'|4'|2'",RO2Range},
    {"VCO-2","Wave",'m',1.f,"Tri|Saw|Pulse|Noise",RO2Wave},
    {"VCO-2","PW",'k',.5f,"",RO2PW},
    {"VCO-2","Fine",'k',.5f,"",RO2Fine},
    {"VCO-2","X-mod",'k',0.f,"",RNone},
    {"VCO-2","Sync",'b',0.f,"",RSync},
    {"VCO-2","Low",'b',0.f,"",RNone},

    {"Output","Volume",'k',.7f,"",RVol},

    {"Mixer","VCO-1",'k',.7f,"",RMix1},
    {"Mixer","VCO-2",'k',.5f,"",RMix2},
    {"Mixer","Noise",'k',0.f,"",RNoise},

    {"HPF","Freq",'k',0.f,"",RHpf},

    {"VCF","Cutoff",'k',.6f,"",RCut},
    {"VCF","Reson",'k',.15f,"",RRes},
    {"VCF","Env",'k',.3f,"",REnvAmt},
    {"VCF","KeyFol",'k',.5f,"",RKeyFol},
    {"VCF","LFO",'k',0.f,"",RLfoFilt},
    {"VCF","Slope",'m',1.f,"12dB|24dB",RPoles},

    {"VCA","Level",'k',.7f,"",RVca},
    {"VCA","Mode",'m',0.f,"Env-2|Gate",RNone},
    {"VCA","LFO",'k',0.f,"",RNone},

    {"Envelope 1","A",'k',.02f,"",RFA},
    {"Envelope 1","D",'k',.4f,"",RFD},
    {"Envelope 1","S",'k',.4f,"",RFS},
    {"Envelope 1","R",'k',.3f,"",RFR},

    {"Envelope 2","A",'k',.02f,"",RAA},
    {"Envelope 2","D",'k',.4f,"",RAD},
    {"Envelope 2","S",'k',.7f,"",RAS},
    {"Envelope 2","R",'k',.3f,"",RAR},

    {"Arpeggio","On",'b',0.f,"",RNone},
    {"Arpeggio","Mode",'m',0.f,"Up|Down|U&D|Rnd",RNone},
    {"Arpeggio","Range",'m',0.f,"1|2|3",RNone},
    {"Arpeggio","Rate",'k',.5f,"",RNone},
};

inline const Ctl kJuno[] = {
    {"Controllers","Bender",'s',.17f,"",RBend},
    {"Controllers","Porta",'s',0.f,"",RGlide},
    {"Controllers","Hold",'b',0.f,"",RNone},
    {"Controllers","Transp",'b',0.f,"",RNone},

    {"LFO","Rate",'s',.4f,"",RLfoRate},
    {"LFO","Delay",'s',0.f,"",RNone},
    {"LFO","Man",'b',0.f,"",RNone},

    {"DCO","LFO",'s',0.f,"",RLfoPitch},
    {"DCO","PWM",'s',.3f,"",RLfoPWM},
    {"DCO","Mode",'m',2.f,"Env|Man|LFO",RNone},
    {"DCO","Range",'m',1.f,"16'|8'|4'",RO1Range},
    {"DCO","Pulse",'b',1.f,"",RO1Pulse},
    {"DCO","Saw",'b',1.f,"",RO1Saw},
    {"DCO","Sub",'s',.4f,"",RSub},
    {"DCO","Noise",'s',0.f,"",RNoise},

    {"HPF","Freq",'m',0.f,"0|1|2|3",RHpf},

    {"VCF","Freq",'s',.6f,"",RCut},
    {"VCF","Res",'s',.15f,"",RRes},
    {"VCF","Env",'s',.3f,"",REnvAmt},
    {"VCF","LFO",'s',0.f,"",RLfoFilt},
    {"VCF","Kybd",'s',.5f,"",RKeyFol},
    {"VCF","Env\xC2\xB1",'b',0.f,"",RNone},

    {"VCA","Level",'s',.7f,"",RVca},
    {"VCA","Mode",'m',0.f,"Env|Gate",RNone},

    {"Envelope","A",'s',.02f,"",RAA},
    {"Envelope","D",'s',.4f,"",RAD},
    {"Envelope","S",'s',.7f,"",RAS},
    {"Envelope","R",'s',.3f,"",RAR},

    {"Chorus","I",'b',1.f,"",RChor1},
    {"Chorus","II",'b',0.f,"",RChor2},

    {"Arpeggio","On",'b',0.f,"",RNone},
    {"Arpeggio","Mode",'m',0.f,"Up|U&D|Down",RNone},
    {"Arpeggio","Range",'m',0.f,"1|2|3",RNone},
    {"Arpeggio","Rate",'s',.5f,"",RNone},

    {"Output","Vol",'s',.7f,"",RVol},
};

inline SynthDef getDef(int s)
{
    static const SynthDef d[3] = {
        { "Prophet-5  Rev 3",              kProphet, (int)(sizeof(kProphet) / sizeof(Ctl)), "Filter" },
        { "Jupiter-8  8-Voice Polyphonic", kJupiter, (int)(sizeof(kJupiter) / sizeof(Ctl)), "Output" },
        { "Juno-106  Programmable Poly",   kJuno,    (int)(sizeof(kJuno)    / sizeof(Ctl)), nullptr }
    };
    return d[juce::jlimit(0, 2, s)];
}

inline juce::String pid(int synth, int i) { return "s" + juce::String(synth) + "_" + juce::String(i); }

struct TapeCtl { const char* id; const char* label; char type; float def; const char* opts; };
inline const TapeCtl kTape[] = {
    {"tape_drive","Drive",'k',.4f,""},
    {"tape_bias","Bias",'k',.5f,""},
    {"tape_tone","Tone",'k',.6f,""},
    {"tape_wow","Wow",'k',.2f,""},
    {"tape_flutter","Flutter",'k',.2f,""},
    {"tape_mix","Mix",'k',.6f,""},
    {"tape_out","Output",'k',.5f,""},
    {"tape_speed","Speed",'m',1.f,"7.5|15"},
    {"tape_on","Power",'b',1.f,""},
};
inline constexpr int kNumTape = 9;
