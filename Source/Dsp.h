#pragma once
#include <juce_core/juce_core.h>
#include <cmath>
#include <cstdint>
#include <vector>

namespace dsp
{
constexpr float kPi = 3.14159265f;
constexpr float kTwoPi = 6.2831853f;

inline float blep(float t, float dt)
{
    if (t < dt)         { t /= dt;               return t + t - t * t - 1.f; }
    if (t > 1.f - dt)   { t = (t - 1.f) / dt;    return t * t + t + t + 1.f; }
    return 0.f;
}

// one-pole TPT coefficient
inline float tptG(float fc, float sr)
{
    fc = juce::jlimit(10.f, sr * 0.42f, fc);
    const float g = std::tan(kPi * fc / sr);
    return g / (1.f + g);
}

inline float envTime(float x) { return 0.002f * std::pow(2000.f, x); }   // 2 ms .. 4 s

// Snapshot of all engine-relevant panel values for one block
struct P
{
    float o1Semi = 0, o2Semi = 0, o1PW = .5f, o2PW = .5f;
    bool o1Saw = true, o1Pulse = false, o1Tri = false, o1Sq = false;
    bool o2Saw = true, o2Pulse = false, o2Tri = false, o2Noise = false, o2On = false, sync = false;
    float m1 = 1.f, m2 = 0.f, sub = 0.f, noise = 0.f;
    float cut = .6f, res = .15f, envAmt = .3f, keyFol = .5f;
    int poles = 4;
    float fA = .02f, fD = .4f, fS = .4f, fR = .3f, aA = .02f, aD = .4f, aS = .7f, aR = .3f;
    float lfoRate = 2.f, lfoPitch = 0.f, lfoFilt = 0.f, lfoPWM = 0.f;
    float hpfHz = 0.f, glide = 0.f, bend = 2.f, vol = .7f, vca = 1.f;
    bool uni = false, mono = false, ch1 = false, ch2 = false;
};

struct Ladder
{
    float s[4] = { 0, 0, 0, 0 };
    float y2 = 0, y4 = 0;
    float process(float x, float G, float res, int poles)
    {
        const float k  = res * (poles == 4 ? 3.9f : 1.9f);
        const float fb = (poles == 4) ? y4 : y2;
        float y = std::tanh(x - k * fb);
        for (int i = 0; i < 4; ++i)
        {
            const float v = (y - s[i]) * G;
            const float o = v + s[i];
            s[i] = o + v;
            y = o;
            if (i == 1) y2 = o;
        }
        y4 = y;
        return (poles == 4) ? y4 : y2;
    }
};

struct OnePole
{
    float s = 0;
    float lp(float x, float G) { const float v = (x - s) * G; const float y = v + s; s = y + v; return y; }
};

struct Env
{
    enum St { Idle, Atk, Dec, Sus, Rel };
    St st = Idle;
    float v = 0;
    void on()  { st = Atk; }
    void off() { if (st != Idle) st = Rel; }
    float tick(float a, float d, float s, float r, float sr)
    {
        switch (st)
        {
            case Atk: v += 1.f / (sr * juce::jmax(a, 0.001f)); if (v >= 1.f) { v = 1.f; st = Dec; } break;
            case Dec: v += (s - v) * (1.f - std::exp(-4.f / (sr * juce::jmax(d, 0.001f))));
                      if (std::abs(v - s) < 1e-4f) { v = s; st = Sus; } break;
            case Sus: v = s; break;
            case Rel: v *= std::exp(-4.f / (sr * juce::jmax(r, 0.001f))); if (v < 1e-4f) { v = 0; st = Idle; } break;
            default: break;
        }
        return v;
    }
};

struct Voice
{
    bool active = false, gate = false;
    int note = 0;
    float vel = 1.f, freq = 440.f, target = 440.f;
    uint64_t age = 0;
    float ph1 = 0, ph2 = 0, phs = 0;
    Env ae, fe;
    Ladder lad;
    OnePole hpf;
};

inline float oscGen(float ph, float dt, float pw, bool saw, bool pulse, bool tri)
{
    float s = 0.f;
    if (saw) s += 2.f * ph - 1.f - blep(ph, dt);
    if (pulse)
    {
        float t2 = ph + 1.f - pw;
        t2 -= std::floor(t2);
        s += (ph < pw ? 1.f : -1.f) + blep(ph, dt) - blep(t2, dt);
    }
    if (tri) s += 4.f * std::abs(ph - .5f) - 1.f;
    return s * 0.7f;
}

class Engine
{
public:
    void prepare(double s) { sr = (float) s; allOff(); }
    void allOff() { for (auto& v : vc) v = Voice(); lastFreq = 0.f; }

    void noteOn(int note, float vel, const P& p)
    {
        const float f = 440.f * std::exp2((note - 69) / 12.f);
        if (p.mono) for (auto& v : vc) if (v.active && v.gate) { v.gate = false; v.ae.off(); v.fe.off(); }
        static const float cents[4] = { -12.f, -4.f, 4.f, 12.f };
        const int count = p.uni ? 4 : 1;
        for (int k = 0; k < count; ++k)
        {
            Voice* v = alloc();
            const float dm = p.uni ? std::exp2(cents[k] / 1200.f) : 1.f;
            v->note = note; v->vel = vel; v->gate = true; v->active = true; v->age = ++counter;
            v->target = f * dm;
            v->freq = (p.glide > .01f && lastFreq > 0.f) ? lastFreq * dm : v->target;
            if (p.uni) { v->ph1 = rnd01(); v->ph2 = rnd01(); v->phs = rnd01(); }
            v->lad = Ladder();
            v->ae.on(); v->fe.on();
        }
        lastFreq = f;
    }

    void noteOff(int note)
    {
        for (auto& v : vc)
            if (v.active && v.gate && v.note == note) { v.gate = false; v.ae.off(); v.fe.off(); }
    }

    void render(float* out, int n, const P& p, float pb, float mw)
    {
        const float bendMul = std::exp2(p.bend * (pb * 2.f - 1.f) / 12.f);
        const float o1m = std::exp2(p.o1Semi / 12.f), o2m = std::exp2(p.o2Semi / 12.f);
        const float baseCut = 20.f * std::exp2(p.cut * 10.f);
        const float gl = p.glide < .01f ? 1.f : 1.f - std::exp(-1.f / (sr * (0.005f + p.glide * p.glide * 2.f)));
        const float lfoDepth = p.lfoPitch + mw * 1.5f;
        const float hpG = p.hpfHz > 0.f ? tptG(p.hpfHz, sr) : 0.f;
        const float aA = envTime(p.aA), aD = envTime(p.aD), aR = envTime(p.aR);
        const float fA = envTime(p.fA), fD = envTime(p.fD), fR = envTime(p.fR);
        const float pw1base = p.o1Sq ? .5f : p.o1PW;

        for (int i = 0; i < n; ++i)
        {
            lfoPh += p.lfoRate / sr; if (lfoPh >= 1.f) lfoPh -= 1.f;
            const float lfo = std::sin(kTwoPi * lfoPh);
            const float lfoMul = std::exp2(lfoDepth * lfo / 12.f);
            const float pw1 = juce::jlimit(.05f, .95f, pw1base + p.lfoPWM * lfo * .4f);
            const float pw2 = juce::jlimit(.05f, .95f, p.o2PW + p.lfoPWM * lfo * .4f);
            float sum = 0.f;

            for (auto& v : vc)
            {
                if (! v.active) continue;
                v.freq += (v.target - v.freq) * gl;
                const float f = v.freq * bendMul * lfoMul;
                const float dt1 = juce::jmin(.45f, f * o1m / sr);
                const float dt2 = juce::jmin(.45f, f * o2m / sr);

                float s1 = oscGen(v.ph1, dt1, pw1, p.o1Saw, p.o1Pulse, p.o1Tri);
                v.ph1 += dt1;
                if (v.ph1 >= 1.f) { v.ph1 -= 1.f; if (p.sync) v.ph2 = 0.f; }

                float s2 = 0.f;
                if (p.o2On)
                {
                    s2 = p.o2Noise ? rnd() * .6f : oscGen(v.ph2, dt2, pw2, p.o2Saw, p.o2Pulse, p.o2Tri);
                    v.ph2 += dt2; if (v.ph2 >= 1.f) v.ph2 -= 1.f;
                }
                v.phs += dt1 * .5f; if (v.phs >= 1.f) v.phs -= 1.f;
                const float sb = v.phs < .5f ? .5f : -.5f;

                float mix = s1 * p.m1 + s2 * p.m2 + sb * p.sub + rnd() * p.noise * .5f;

                const float ae = v.ae.tick(aA, aD, p.aS, aR, sr);
                const float fe = v.fe.tick(fA, fD, p.fS, fR, sr);
                const float cutHz = baseCut * std::exp2(p.envAmt * fe * 5.f + p.lfoFilt * lfo * 2.f
                                                         + p.keyFol * (v.note - 60) / 12.f);
                float y = v.lad.process(mix, tptG(cutHz, sr), p.res, p.poles);
                if (hpG > 0.f) y -= v.hpf.lp(y, hpG);
                y *= ae * (0.5f + 0.5f * v.vel);
                if (v.ae.st == Env::Idle) v.active = false;
                sum += y;
            }
            out[i] = sum * p.vol * p.vca * .9f;
        }
    }

private:
    Voice* alloc()
    {
        for (auto& v : vc) if (! v.active) return &v;
        Voice* o = &vc[0];
        for (auto& v : vc) if (v.age < o->age) o = &v;
        return o;
    }
    float rnd() { rng = rng * 1664525u + 1013904223u; return (float)(rng >> 8) * (1.f / 8388608.f) - 1.f; }
    float rnd01() { return rnd() * .5f + .5f; }

    Voice vc[8];
    float sr = 44100.f, lfoPh = 0.f, lastFreq = 0.f;
    uint64_t counter = 0;
    uint32_t rng = 22222u;
};

struct ModDelay
{
    std::vector<float> b;
    int w = 0;
    void prep(int n) { b.assign((size_t) n, 0.f); w = 0; }
    void push(float x) { b[(size_t) w] = x; w = (w + 1) % (int) b.size(); }
    float read(float d) const
    {
        float rp = (float)(w - 1) - d;
        while (rp < 0.f) rp += (float) b.size();
        const int i0 = (int) rp;
        const int i1 = (i0 + 1) % (int) b.size();
        const float fr = rp - (float) i0;
        return b[(size_t) i0] * (1.f - fr) + b[(size_t) i1] * fr;
    }
};

struct Chorus
{
    ModDelay dl, dr;
    float ph = 0.f, sr = 44100.f;
    void prep(double s) { sr = (float) s; dl.prep(4096); dr.prep(4096); }
    void process(float x, bool c1, bool c2, float& L, float& R)
    {
        dl.push(x); dr.push(x);
        if (! c1 && ! c2) { L = R = x; return; }
        const float rate  = (c1 && c2) ? 8.f : (c2 ? .83f : .5f);
        const float depth = (c1 && c2) ? .0004f : (c2 ? .0022f : .0018f);
        ph += rate / sr; if (ph >= 1.f) ph -= 1.f;
        const float m = std::sin(kTwoPi * ph);
        const float wl = dl.read((.0035f + depth * m) * sr);
        const float wr = dr.read((.0035f - depth * m) * sr);
        L = x * .6f + wl * .5f;
        R = x * .6f + wr * .5f;
    }
};

struct TP { float drive = .4f, bias = .5f, tone = .6f, wow = .2f, flut = .2f, mix = .6f, out = .5f; int speed = 1; };

struct Tape
{
    ModDelay d[2];
    float lp[2] = { 0, 0 };
    float phW = 0, phF = 0, meter = 0, sr = 44100.f;
    void prep(double s) { sr = (float) s; d[0].prep(4096); d[1].prep(4096); lp[0] = lp[1] = 0.f; }

    void process(float* l, float* r, int n, const TP& t)
    {
        const float drv  = 1.f + t.drive * 10.f * (t.speed ? .8f : 1.f);
        const float b    = t.bias * .4f;
        const float fc   = juce::jlimit(800.f, 18000.f, 1500.f * std::exp2(t.tone * 3.5f) * (t.speed ? 1.6f : 1.f));
        const float a    = 1.f - std::exp(-kTwoPi * fc / sr);
        const float comp = 1.f / std::sqrt(drv);
        const float og   = .5f + t.out;
        const float baseD = .002f * sr, wowD = .0015f * sr * t.wow, fluD = .0003f * sr * t.flut;
        float* ch[2] = { l, r };
        for (int i = 0; i < n; ++i)
        {
            phW += .6f / sr;  if (phW >= 1.f) phW -= 1.f;
            phF += 6.5f / sr; if (phF >= 1.f) phF -= 1.f;
            const float del = baseD + wowD * std::sin(kTwoPi * phW) + fluD * std::sin(kTwoPi * phF);
            for (int c = 0; c < 2; ++c)
            {
                const float x = ch[c][i];
                const float y = (std::tanh(drv * x + b) - std::tanh(b)) * comp;
                lp[c] += a * (y - lp[c]);
                d[c].push(lp[c]);
                const float w = d[c].read(del);
                const float o = (x * (1.f - t.mix) + w * t.mix) * og;
                ch[c][i] = o;
                meter = juce::jmax(std::abs(o), meter * .9995f);
            }
        }
    }
};
} // namespace dsp
