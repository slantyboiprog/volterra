#pragma once
#include "PluginProcessor.h"

struct Theme
{
    juce::Colour wood1, wood2, panel, panel2, txt, acc, cap, led;
    bool darkCap;
};

inline const Theme kThemes[3] = {
    // Prophet-5: black panel, warm wood, red switches
    { juce::Colour(0xff6e4120), juce::Colour(0xff9a6532), juce::Colour(0xff1a1a1c), juce::Colour(0xff252528),
      juce::Colour(0xffe8e2d4), juce::Colour(0xffd13a2e), juce::Colour(0xffd9d5cb), juce::Colour(0xffff5a3c), false },
    // Jupiter-8: blue-black panel, dark walnut, amber
    { juce::Colour(0xff3b2a1d), juce::Colour(0xff5a3f2a), juce::Colour(0xff151a22), juce::Colour(0xff1f2733),
      juce::Colour(0xffdfe7f2), juce::Colour(0xffff9a2e), juce::Colour(0xffb9c7da), juce::Colour(0xffffb347), false },
    // Juno-106: slate panel, black plastic sides, orange
    { juce::Colour(0xff141414), juce::Colour(0xff222222), juce::Colour(0xff3b4048), juce::Colour(0xff2f343b),
      juce::Colour(0xfff2efe6), juce::Colour(0xffee5a3c), juce::Colour(0xff2a2a2d), juce::Colour(0xffff4a30), true }
};

class VLook : public juce::LookAndFeel_V4
{
public:
    const Theme* th = &kThemes[0];

    void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float, float a0, float a1,
                          juce::Slider& s) override
    {
        const float pos = (float) s.valueToProportionOfLength(s.getValue());
        const auto b = juce::Rectangle<float>((float) x, (float) y, (float) w, (float) h);
        const float d = juce::jmin(b.getWidth(), b.getHeight()) - 1.f;
        const auto c = b.getCentre();
        const bool big = d > 45.f;

        // printed scale: 11 ticks, longer at ends and centre
        g.setColour(th->txt.withAlpha(.6f));
        for (int i = 0; i < 11; ++i)
        {
            const float a = a0 + (a1 - a0) * (float) i / 10.f;
            const float r1 = d / 2.f, r0 = r1 - ((i == 0 || i == 5 || i == 10) ? 3.5f : 2.f);
            g.drawLine(c.x + std::sin(a) * r0, c.y - std::cos(a) * r0,
                       c.x + std::sin(a) * r1, c.y - std::cos(a) * r1, 1.f);
        }

        const float dk = d - (big ? 15.f : 11.f);      // knob outer diameter
        const float dc = dk - 3.f;                      // cap diameter
        const float ang = a0 + pos * (a1 - a0);

        // cast shadow
        g.setColour(juce::Colours::black.withAlpha(.5f));
        g.fillEllipse(c.x - dk / 2 + 1.5f, c.y - dk / 2 + 2.5f, dk, dk);

        // skirt
        g.setGradientFill(juce::ColourGradient(th->cap.darker(.6f), c.x - dk * .3f, c.y - dk * .35f,
                                               th->cap.darker(1.8f), c.x + dk * .45f, c.y + dk * .55f, true));
        g.fillEllipse(c.x - dk / 2, c.y - dk / 2, dk, dk);

        // cap with soft top-left highlight
        g.setGradientFill(juce::ColourGradient(th->cap.brighter(.55f), c.x - dc * .22f, c.y - dc * .3f,
                                               th->cap.darker(.55f), c.x + dc * .5f, c.y + dc * .55f, true));
        g.fillEllipse(c.x - dc / 2, c.y - dc / 2, dc, dc);

        // knurled edge
        g.setColour(juce::Colours::black.withAlpha(.18f));
        for (int i = 0; i < 24; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi * (float) i / 24.f;
            g.drawLine(c.x + std::sin(a) * (dc / 2 - 2.f), c.y - std::cos(a) * (dc / 2 - 2.f),
                       c.x + std::sin(a) * (dc / 2), c.y - std::cos(a) * (dc / 2), .8f);
        }
        g.setColour(juce::Colours::black.withAlpha(.55f));
        g.drawEllipse(c.x - dc / 2, c.y - dc / 2, dc, dc, .8f);
        g.setColour(juce::Colours::white.withAlpha(.12f));
        g.drawEllipse(c.x - dc * .3f, c.y - dc * .3f, dc * .6f, dc * .6f, .8f);

        // pointer line
        const float r1 = dc / 2.f - 1.5f, r0 = dc / 2.f * .25f;
        g.setColour(th->darkCap ? juce::Colours::white : juce::Colour(0xff111111));
        g.drawLine(c.x + std::sin(ang) * r0, c.y - std::cos(ang) * r0,
                   c.x + std::sin(ang) * r1, c.y - std::cos(ang) * r1, 2.2f);
    }

    void drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float sliderPos,
                          float, float, const juce::Slider::SliderStyle, juce::Slider& s) override
    {
        const float cx = (float) x + (float) w * .5f;
        if (s.getProperties().contains("wheel"))
        {
            auto r = juce::Rectangle<float>((float) x, (float) y, (float) w, (float) h);
            g.setColour(juce::Colour(0xff0b0b0b)); g.fillRoundedRectangle(r, 5.f);
            g.setColour(juce::Colour(0xff222222));
            for (float yy = r.getY() + 2; yy < r.getBottom() - 2; yy += 6.f) g.fillRect(r.getX() + 1, yy, r.getWidth() - 2, 3.f);
            g.setColour(juce::Colours::black.withAlpha(.5f));
            g.fillRoundedRectangle(r.getX() - 2, sliderPos - 1.f, r.getWidth() + 4, 6.f, 2.f);
            g.setColour(th->acc); g.fillRoundedRectangle(r.getX() - 2, sliderPos - 3.f, r.getWidth() + 4, 6.f, 2.f);
            return;
        }
        // slot
        g.setColour(juce::Colour(0xff050505));
        g.fillRoundedRectangle(cx - 3.f, (float) y, 6.f, (float) h, 3.f);
        g.setColour(juce::Colours::white.withAlpha(.1f));
        g.drawRoundedRectangle(cx - 3.f, (float) y, 6.f, (float) h, 3.f, .8f);
        // scale
        g.setColour(th->txt.withAlpha(.45f));
        for (float yy = (float) y; yy <= (float)(y + h) + .5f; yy += 11.f) g.fillRect(cx - 10.f, yy, 4.f, 1.f);
        // fader cap
        juce::Rectangle<float> t(cx - 10.f, sliderPos - 7.f, 20.f, 14.f);
        g.setColour(juce::Colours::black.withAlpha(.5f));
        g.fillRoundedRectangle(t.translated(1.5f, 2.5f), 2.f);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xfff6f6f6), 0, t.getY(), juce::Colour(0xff9a9a9a), 0, t.getBottom(), false));
        g.fillRoundedRectangle(t, 2.f);
        g.setColour(juce::Colours::black); g.drawRoundedRectangle(t, 2.f, 1.f);
        g.setColour(th->acc); g.fillRect(t.getX() + 1.f, t.getCentreY() - 1.5f, t.getWidth() - 2.f, 3.f);
    }

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& b, bool, bool) override
    {
        auto r = b.getLocalBounds().toFloat().reduced(1.f);
        g.setColour(juce::Colours::black.withAlpha(.5f));
        g.fillRoundedRectangle(r.translated(1.f, 1.5f), 3.f);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff4a4a4a), 0, r.getY(), juce::Colour(0xff151515), 0, r.getBottom(), false));
        g.fillRoundedRectangle(r, 3.f);
        g.setColour(juce::Colours::black); g.drawRoundedRectangle(r, 3.f, 1.f);
        auto k = r.reduced(3.f); k.setHeight(k.getHeight() * .45f);
        if (b.getToggleState()) { k.setY(r.getBottom() - 3.f - k.getHeight()); g.setColour(th->acc); }
        else g.setColour(juce::Colour(0xff6a6a6a));
        g.fillRoundedRectangle(k, 2.f);
        g.setColour(juce::Colours::white.withAlpha(.25f));
        g.drawLine(k.getX() + 2.f, k.getY() + 1.f, k.getRight() - 2.f, k.getY() + 1.f, 1.f);
    }

    void drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&, bool, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced(1.f);
        const auto st = b.getProperties()["style"].toString();
        if (st == "display")
        {
            g.setColour(juce::Colour(0xff0a0c09)); g.fillRoundedRectangle(r, 3.f);
            g.setColour(juce::Colour(0xff4a4a46)); g.drawRoundedRectangle(r, 3.f, 1.5f);
            g.setColour(th->led.withAlpha(.07f)); g.fillRoundedRectangle(r.reduced(2.f), 2.f);
            return;
        }
        if (st == "key")
        {
            g.setGradientFill(juce::ColourGradient(down ? juce::Colour(0xff9a9a9a) : juce::Colour(0xffe2e2e2), 0, r.getY(),
                                                   down ? juce::Colour(0xffc4c4c4) : juce::Colour(0xff8c8c8c), 0, r.getBottom(), false));
            g.fillRoundedRectangle(r, 3.f);
            g.setColour(juce::Colour(0xff1a1a1a)); g.drawRoundedRectangle(r, 3.f, 1.f);
            return;
        }
        g.setColour(juce::Colours::black.withAlpha(b.getToggleState() ? .65f : .4f));
        g.fillRoundedRectangle(r, 4.f);
        const auto c = juce::Point<float>(r.getX() + 12.f, r.getCentreY());
        const bool on = b.getToggleState();
        if (on) { g.setColour(th->led.withAlpha(.25f)); g.fillEllipse(c.x - 8.f, c.y - 8.f, 16.f, 16.f); }
        g.setGradientFill(juce::ColourGradient(on ? th->led.brighter(.7f) : juce::Colour(0xff5a0000), c.x - 1.f, c.y - 1.5f,
                                               on ? th->led.darker(.2f) : juce::Colour(0xff2a0000), c.x + 4.f, c.y + 4.f, true));
        g.fillEllipse(c.x - 3.5f, c.y - 3.5f, 7.f, 7.f);
        g.setColour(juce::Colours::black.withAlpha(.7f)); g.drawEllipse(c.x - 3.5f, c.y - 3.5f, 7.f, 7.f, 1.f);
    }

    void drawButtonText(juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        const auto st = b.getProperties()["style"].toString();
        if (st == "display")
        {
            g.setColour(th->led);
            g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 12.f, juce::Font::bold));
            g.drawText(b.getButtonText(), b.getLocalBounds().reduced(5, 0), juce::Justification::centred, true);
            return;
        }
        if (st == "key")
        {
            g.setColour(juce::Colour(0xff1a1a1a));
            g.setFont(juce::Font(10.5f, juce::Font::bold));
            g.drawText(b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
            return;
        }
        g.setColour(juce::Colour(0xffe9dcc6).withAlpha(b.getToggleState() ? 1.f : .8f));
        g.setFont(juce::Font(11.f, juce::Font::bold));
        g.drawText(b.getButtonText(), b.getLocalBounds().withTrimmedLeft(22), juce::Justification::centredLeft);
    }
};

// Segmented multi-position switch bound to a choice parameter
class Seg : public juce::Component
{
public:
    Seg(juce::RangedAudioParameter& p, juce::StringArray o, VLook& l)
        : opts(std::move(o)), look(l),
          att(p, [this](float v) { idx = (int)(v + .5f); repaint(); })
    {
        att.sendInitialUpdate();
    }

    void paint(juce::Graphics& g) override
    {
        const int n = opts.size();
        if (n == 0) return;
        const float ch = (float) getHeight() / (float) n;
        g.setFont(juce::Font(8.5f));
        for (int i = 0; i < n; ++i)
        {
            auto r = juce::Rectangle<float>(0.f, (float) i * ch + 1.f, (float) getWidth(), ch - 2.f);
            const bool on = (i == idx);
            g.setColour(on ? look.th->acc : juce::Colours::black.withAlpha(.4f));
            g.fillRoundedRectangle(r, 2.f);
            g.setColour(on ? juce::Colours::white : look.th->txt.withAlpha(.65f));
            g.drawText(opts[i], r.toNearestInt(), juce::Justification::centred);
        }
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        const int n = opts.size();
        if (n == 0) return;
        const int i = juce::jlimit(0, n - 1, (int)((float) e.y / ((float) getHeight() / (float) n)));
        att.setValueAsCompleteGesture((float) i);
    }

private:
    juce::StringArray opts;
    VLook& look;
    int idx = 0;
    juce::ParameterAttachment att;
};

class VolterraEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit VolterraEditor(VolterraAudioProcessor&);
    ~VolterraEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override {}

private:
    void build();
    void timerCallback() override;
    void stepPreset(int dir);
    void showPresetMenu();
    void promptSave();
    void promptDelete();
    void promptReset();
    void showReadout(juce::Slider*);
    void mouseEnter(const juce::MouseEvent&) override;
    void mouseExit(const juce::MouseEvent&) override;
    juce::String readout;

    struct SecRect { juce::Rectangle<int> r; juce::String title; };
    struct Lbl { juce::Rectangle<int> r; juce::String text; };

    VolterraAudioProcessor& proc;
    VLook look;
    int synth = 0;
    bool tapeOn = true;

    std::vector<SecRect> secs;
    std::vector<Lbl> lbls, tLbls;
    std::vector<std::unique_ptr<juce::SliderParameterAttachment>> sAtt;
    std::vector<std::unique_ptr<juce::ButtonParameterAttachment>> bAtt;
    std::vector<std::unique_ptr<juce::Component>> comps;

    std::vector<std::unique_ptr<juce::SliderParameterAttachment>> tsAtt;
    std::vector<std::unique_ptr<juce::ButtonParameterAttachment>> tbAtt;
    std::vector<std::unique_ptr<juce::Component>> tComps;

    juce::TextButton synthBtn[3], tapeBtn, presetPrev, presetNext, presetName, presetSave, resetBtn;
    int savedFlash = 0;
    juce::MidiKeyboardComponent kb;
    juce::Slider bendW, modW;

    juce::Rectangle<int> brandR, plateR, panelR, keysR, tapeR, reel1R, reel2R, vuR, hintR;
    float reel = 0.f, needle = 0.f;

    std::unique_ptr<juce::ParameterAttachment> synthAtt, attAtt;
};
