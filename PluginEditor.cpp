#include "PluginEditor.h"

namespace
{
constexpr int W = 1120, M = 18;

int labW(const juce::String& s) { return juce::Font(8.5f).getStringWidth(s) + 2; }

bool isBigKnob(const Ctl& c, int synth) { return synth == 1 && c.type == 'k' && juce::String(c.sec) == "Output"; }

int ctlW(const Ctl& c, int synth)
{
    int w = 28;
    if (c.type == 'k')      w = isBigKnob(c, synth) ? 60 : (synth == 0 ? 38 : 36);
    else if (c.type == 's') w = 24;
    else if (c.type == 'b') w = 28;
    else
    {
        const auto o = juce::StringArray::fromTokens(c.opts, "|", "");
        int m = 28;
        for (auto& s : o) m = juce::jmax(m, labW(s) + 6);
        w = m;
    }
    return juce::jmax(w, labW(c.label));
}

int compH(const Ctl& c, int synth)
{
    if (c.type == 'k') return isBigKnob(c, synth) ? 56 : 34;
    if (c.type == 's') return 56;
    if (c.type == 'b') return 30;
    return juce::StringArray::fromTokens(c.opts, "|", "").size() * 14;
}

int compW(const Ctl& c, int synth)
{
    if (c.type == 'k') return isBigKnob(c, synth) ? 56 : 34;
    if (c.type == 's') return 24;
    if (c.type == 'b') return 22;
    return ctlW(c, synth);
}
} // namespace

VolterraEditor::VolterraEditor(VolterraAudioProcessor& p)
    : AudioProcessorEditor(&p), proc(p),
      kb(p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    static const char* nm[3] = { "PROPHET-5", "JUPITER-8", "JUNO-106" };
    for (int i = 0; i < 3; ++i)
    {
        synthBtn[i].setButtonText(nm[i]);
        synthBtn[i].setLookAndFeel(&look);
        synthBtn[i].onClick = [this, i] { if (synthAtt) synthAtt->setValueAsCompleteGesture((float) i); };
        addAndMakeVisible(synthBtn[i]);
    }
    tapeBtn.setLookAndFeel(&look);
    tapeBtn.onClick = [this] { if (attAtt) attAtt->setValueAsCompleteGesture(tapeOn ? 0.f : 1.f); };
    addAndMakeVisible(tapeBtn);

    kb.setAvailableRange(36, 84);
    kb.setScrollButtonsVisible(false);
    addAndMakeVisible(kb);

    for (auto* w : { &bendW, &modW })
    {
        w->setSliderStyle(juce::Slider::LinearVertical);
        w->setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
        w->setRange(0.0, 1.0);
        w->getProperties().set("wheel", true);
        w->setLookAndFeel(&look);
        addAndMakeVisible(*w);
    }
    bendW.setValue(.5, juce::dontSendNotification);
    bendW.onValueChange = [this] { proc.bend.store((float) bendW.getValue()); };
    bendW.onDragEnd = [this] { bendW.setValue(.5, juce::sendNotification); };
    modW.setValue(0.0, juce::dontSendNotification);
    modW.onValueChange = [this] { proc.modWheel.store((float) modW.getValue()); };

    // tape controls (created once)
    for (int k = 0; k < kNumTape; ++k)
    {
        auto* par = proc.apvts.getParameter(kTape[k].id);
        if (kTape[k].type == 'k')
        {
            auto s = std::make_unique<juce::Slider>(juce::Slider::RotaryVerticalDrag, juce::Slider::NoTextBox);
            s->setRotaryParameters(1.25f * dsp::kPi, 2.75f * dsp::kPi, true);
            s->setLookAndFeel(&look);
            s->setDoubleClickReturnValue(true, kTape[k].def);
            tsAtt.push_back(std::make_unique<juce::SliderParameterAttachment>(*par, *s));
            addAndMakeVisible(*s);
            tComps.push_back(std::move(s));
        }
        else if (kTape[k].type == 'm')
        {
            auto sg = std::make_unique<Seg>(*par, juce::StringArray::fromTokens(kTape[k].opts, "|", ""), look);
            addAndMakeVisible(*sg);
            tComps.push_back(std::move(sg));
        }
        else
        {
            auto t = std::make_unique<juce::ToggleButton>();
            t->setLookAndFeel(&look);
            tbAtt.push_back(std::make_unique<juce::ButtonParameterAttachment>(*par, *t));
            addAndMakeVisible(*t);
            tComps.push_back(std::move(t));
        }
    }

    setSize(W, 600);
    synthAtt = std::make_unique<juce::ParameterAttachment>(*proc.apvts.getParameter("synth"),
                   [this](float v) { synth = juce::jlimit(0, 2, (int)(v + .5f)); build(); });
    attAtt = std::make_unique<juce::ParameterAttachment>(*proc.apvts.getParameter("tape_att"),
                   [this](float v) { tapeOn = v > .5f; build(); });
    synthAtt->sendInitialUpdate();
    attAtt->sendInitialUpdate();
    startTimerHz(30);
}

VolterraEditor::~VolterraEditor()
{
    stopTimer();
    synthAtt.reset(); attAtt.reset();
    sAtt.clear(); bAtt.clear(); tsAtt.clear(); tbAtt.clear();
    comps.clear(); tComps.clear();
    for (auto& b : synthBtn) b.setLookAndFeel(nullptr);
    tapeBtn.setLookAndFeel(nullptr);
    bendW.setLookAndFeel(nullptr);
    modW.setLookAndFeel(nullptr);
}

void VolterraEditor::build()
{
    sAtt.clear(); bAtt.clear(); comps.clear();
    secs.clear(); lbls.clear(); tLbls.clear();
    look.th = &kThemes[synth];
    const auto def = getDef(synth);

    struct Sec { juce::String title; std::vector<int> idx; int w = 0, h = 0; };
    std::vector<Sec> all;
    for (int i = 0; i < def.n; ++i)
    {
        if (all.empty() || all.back().title != def.ctl[i].sec)
        {
            all.emplace_back();
            all.back().title = def.ctl[i].sec;
        }
        all.back().idx.push_back(i);
    }

    std::vector<std::vector<int>> rows(1);
    for (int si = 0; si < (int) all.size(); ++si)
    {
        rows.back().push_back(si);
        if (def.breakAfter != nullptr && all[(size_t) si].title == def.breakAfter) rows.emplace_back();
    }

    const int pad = 5, gap = 4, availW = W - 2 * M - 20;
    int y = 44 + 10;

    for (auto& row : rows)
    {
        if (row.empty()) continue;
        int sumW = 0, rowH = 0;
        for (int si : row)
        {
            auto& s = all[(size_t) si];
            s.w = 2 * pad;
            int mh = 0;
            for (int i : s.idx) { s.w += ctlW(def.ctl[i], synth); mh = juce::jmax(mh, compH(def.ctl[i], synth) + 13); }
            s.h = 2 + 14 + mh + 6;
            sumW += s.w;
            rowH = juce::jmax(rowH, s.h);
        }
        const int gaps = gap * ((int) row.size() - 1);
        const float f = juce::jmin(1.f, (float)(availW - gaps) / (float) sumW);
        const float extra = juce::jmax(0.f, (float)(availW - gaps) - (float) sumW * f);
        auto isOut = [&](const Sec& s) { return synth != 0 && s.title == "Output"; };
        int growers = 0;
        for (int si : row) if (! isOut(all[(size_t) si])) ++growers;
        const float per = growers > 0 ? extra / (float) growers : 0.f;

        float x = (float)(M + 10);
        for (int si : row)
        {
            auto& s = all[(size_t) si];
            const float sw = (float) s.w * f + (isOut(s) ? 0.f : per);
            const juce::Rectangle<int> sr((int) x, y, (int) sw, s.h);
            secs.push_back({ sr, s.title });

            float sumC = 0.f;
            for (int i : s.idx) sumC += (float) ctlW(def.ctl[i], synth) * f;
            const float gc = (sw - sumC) / (float)(s.idx.size() + 1);
            float cx = x + gc;

            for (int i : s.idx)
            {
                const Ctl& c = def.ctl[i];
                const float cw = (float) ctlW(c, synth) * f;
                const int ch = compH(c, synth), cwid = compW(c, synth);
                const int top = sr.getBottom() - 4 - (ch + 13);
                const juce::Rectangle<int> cb((int)(cx + (cw - (float) cwid) * .5f), top, cwid, ch);
                lbls.push_back({ juce::Rectangle<int>((int) cx - 4, top + ch + 1, (int) cw + 8, 12), c.label });

                auto* par = proc.apvts.getParameter(pid(synth, i));
                if (c.type == 'k' || c.type == 's')
                {
                    auto sl = std::make_unique<juce::Slider>(c.type == 'k' ? juce::Slider::RotaryVerticalDrag
                                                                           : juce::Slider::LinearVertical,
                                                             juce::Slider::NoTextBox);
                    if (c.type == 'k') sl->setRotaryParameters(1.25f * dsp::kPi, 2.75f * dsp::kPi, true);
                    sl->setLookAndFeel(&look);
                    sl->setDoubleClickReturnValue(true, c.def);
                    sl->setBounds(cb);
                    sAtt.push_back(std::make_unique<juce::SliderParameterAttachment>(*par, *sl));
                    addAndMakeVisible(*sl);
                    comps.push_back(std::move(sl));
                }
                else if (c.type == 'b')
                {
                    auto t = std::make_unique<juce::ToggleButton>();
                    t->setLookAndFeel(&look);
                    t->setBounds(cb);
                    bAtt.push_back(std::make_unique<juce::ButtonParameterAttachment>(*par, *t));
                    addAndMakeVisible(*t);
                    comps.push_back(std::move(t));
                }
                else
                {
                    auto sg = std::make_unique<Seg>(*par, juce::StringArray::fromTokens(c.opts, "|", ""), look);
                    sg->setBounds(cb);
                    addAndMakeVisible(*sg);
                    comps.push_back(std::move(sg));
                }
                cx += cw + gc;
            }
            x += sw + (float) gap;
        }
        y += rowH + 8;
    }

    panelR = { M, 44, W - 2 * M, (y - 8 + 10) - 44 };

    // top bar
    brandR = { M, 7, 130, 30 };
    for (int i = 0; i < 3; ++i)
    {
        synthBtn[i].setBounds(M + 142 + i * 122, 7, 118, 30);
        synthBtn[i].setToggleState(i == synth, juce::dontSendNotification);
    }
    plateR = { M + 142 + 3 * 122 + 6, 7, 270, 30 };
    tapeBtn.setBounds(W - M - 150, 7, 150, 30);
    tapeBtn.setButtonText(tapeOn ? "TAPE: ATTACHED" : "TAPE: DETACHED");
    tapeBtn.setToggleState(tapeOn, juce::dontSendNotification);

    // keys + wheels
    keysR = { M, panelR.getBottom() + 8, W - 2 * M, 118 };
    bendW.setBounds(keysR.getX() + 10, keysR.getY() + 6, 26, 90);
    modW.setBounds(keysR.getX() + 42, keysR.getY() + 6, 26, 90);
    kb.setBounds(keysR.getX() + 80, keysR.getY() + 6, keysR.getWidth() - 88, 106);
    kb.setKeyWidth((float) kb.getWidth() / 29.f);
    kb.setColour(juce::MidiKeyboardComponent::keyDownOverlayColourId, look.th->acc.withAlpha(.8f));
    kb.setColour(juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, look.th->acc.withAlpha(.25f));

    // tape
    int bottom = keysR.getBottom();
    for (auto& c : tComps) c->setVisible(tapeOn);
    if (tapeOn)
    {
        tapeR = { M, keysR.getBottom() + 8, W - 2 * M, 98 };
        bottom = tapeR.getBottom();
        int tw = 0;
        for (int k = 0; k < kNumTape; ++k)
            tw += (kTape[k].type == 'k' ? 40 : kTape[k].type == 'm' ? 36 : 34) + 6;
        const int total = 56 + 2 * 72 + 90 + 14 + tw;
        const int x0 = tapeR.getCentreX() - total / 2;
        reel1R = { x0 + 56, tapeR.getY() + 15, 68, 68 };
        reel2R = { x0 + 56 + 72, tapeR.getY() + 15, 68, 68 };
        vuR    = { x0 + 56 + 144 + 4, tapeR.getY() + 22, 86, 54 };
        int cx = vuR.getRight() + 14;
        for (int k = 0; k < kNumTape; ++k)
        {
            const int w = kTape[k].type == 'k' ? 40 : kTape[k].type == 'm' ? 36 : 34;
            const int top = tapeR.getY() + 22;
            juce::Rectangle<int> cb;
            if (kTape[k].type == 'k')      cb = { cx + 3, top, 34, 34 };
            else if (kTape[k].type == 'm') cb = { cx, top, 36, 28 };
            else                           cb = { cx + 6, top, 22, 30 };
            tComps[(size_t) k]->setBounds(cb);
            tLbls.push_back({ juce::Rectangle<int>(cx - 4, top + 36, w + 8, 12), kTape[k].label });
            cx += w + 6;
        }
    }
    hintR = { M, bottom + 4, W - 2 * M, 14 };
    setSize(W, bottom + 24);
    repaint();
}

void VolterraEditor::timerCallback()
{
    if (! tapeOn) return;
    if (proc.apvts.getRawParameterValue("tape_on")->load() > .5f) reel += .12f;
    needle += (juce::jlimit(0.f, 1.5f, proc.tapeLevel.load()) - needle) * .3f;
    repaint(tapeR);
}

void VolterraEditor::paint(juce::Graphics& g)
{
    const auto& t = kThemes[synth];
    juce::ColourGradient wood(t.wood1, 0.f, 0.f, t.wood1, (float) getWidth(), 0.f, false);
    wood.addColour(.5, t.wood2);
    g.setGradientFill(wood);
    g.fillAll();

    // brand + name plates
    for (auto r : { brandR, plateR })
    {
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xffececec), 0.f, (float) r.getY(),
                                               juce::Colour(0xffa3a3a3), 0.f, (float) r.getBottom(), false));
        g.fillRoundedRectangle(r.toFloat(), 3.f);
    }
    g.setColour(juce::Colour(0xff1a1a1a));
    g.setFont(juce::Font(15.f, juce::Font::bold));
    g.drawText("VOLTERRA", brandR, juce::Justification::centred);
    g.setFont(juce::Font(13.f, juce::Font::bold));
    g.drawText(getDef(synth).name, plateR, juce::Justification::centred);

    // panel + sections
    g.setColour(t.panel);
    g.fillRoundedRectangle(panelR.toFloat(), 4.f);
    for (auto& s : secs)
    {
        g.setGradientFill(juce::ColourGradient(t.panel2, 0.f, (float) s.r.getY(),
                                               juce::Colours::transparentBlack, 0.f, (float) s.r.getBottom(), false));
        g.fillRect(s.r);
        g.setColour(t.acc);
        g.fillRect(s.r.getX(), s.r.getY(), s.r.getWidth(), 2);
        g.setColour(t.txt.withAlpha(.9f));
        g.setFont(juce::Font(9.5f, juce::Font::bold));
        g.drawText(s.title, s.r.getX() + 5, s.r.getY() + 3, s.r.getWidth() - 8, 12, juce::Justification::centredLeft);
    }
    g.setColour(t.txt.withAlpha(.8f));
    g.setFont(juce::Font(8.5f));
    for (auto& l : lbls) g.drawText(l.text, l.r, juce::Justification::centred);

    // keyboard bed + wheel labels
    g.setColour(juce::Colours::black.withAlpha(.45f));
    g.fillRoundedRectangle(keysR.toFloat(), 3.f);
    g.setColour(t.txt.withAlpha(.8f));
    g.drawText("Bend", keysR.getX() + 6, keysR.getY() + 98, 34, 12, juce::Justification::centred);
    g.drawText("Mod",  keysR.getX() + 38, keysR.getY() + 98, 34, 12, juce::Justification::centred);

    // usage hint
    g.setColour(t.txt.withAlpha(.7f));
    g.setFont(juce::Font(10.f));
    g.drawText("Drag knobs and sliders up or down. Double-click a knob to reset it. Click buttons, switches and keys.",
               hintR, juce::Justification::centred);

    if (! tapeOn) return;

    // tape unit
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff8f8b80), 0.f, (float) tapeR.getY(),
                                           juce::Colour(0xff5f5c54), 0.f, (float) tapeR.getBottom(), false));
    const int tw = vuR.getRight() - reel1R.getX();
    (void) tw;
    juce::Rectangle<int> unit = tapeR.withSizeKeepingCentre(
        (tComps.back()->getRight() - reel1R.getX()) + 56 + 14 + 28, tapeR.getHeight());
    g.fillRoundedRectangle(unit.toFloat(), 5.f);
    g.setColour(juce::Colour(0xff2a2823));
    g.drawRoundedRectangle(unit.toFloat(), 5.f, 2.f);

    g.setColour(juce::Colour(0xff1a1814));
    g.setFont(juce::Font(12.f, juce::Font::bold));
    g.drawText("TAPE SAT", reel1R.getX() - 60, tapeR.getY(), 58, tapeR.getHeight(), juce::Justification::centred);

    auto drawReel = [&](juce::Rectangle<int> r)
    {
        auto f = r.toFloat();
        g.setColour(juce::Colour(0xff111111)); g.fillEllipse(f);
        g.setColour(juce::Colour(0xff3d3d3d)); g.fillEllipse(f.reduced(3.f));
        g.saveState();
        g.addTransform(juce::AffineTransform::rotation(reel, f.getCentreX(), f.getCentreY()));
        g.setColour(juce::Colour(0xff111111));
        for (int k = 0; k < 3; ++k)
        {
            juce::Path p;
            const float a0 = (float) k * dsp::kTwoPi / 3.f;
            p.addPieSegment(f.reduced(8.f), a0, a0 + 1.f, .3f);
            g.fillPath(p);
        }
        g.restoreState();
        g.setColour(juce::Colour(0xffc9a15a));
        g.fillEllipse(f.getCentreX() - 6.f, f.getCentreY() - 6.f, 12.f, 12.f);
    };
    drawReel(reel1R);
    drawReel(reel2R);

    // VU meter
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xfff3e6bd), 0.f, (float) vuR.getY(),
                                           juce::Colour(0xffd9c68f), 0.f, (float) vuR.getBottom(), false));
    g.fillRoundedRectangle(vuR.toFloat(), 4.f);
    g.saveState();
    g.reduceClipRegion(vuR);
    const float a = -.9f + juce::jlimit(0.f, 1.f, needle) * 1.8f;
    const float ncx = (float) vuR.getCentreX(), ncy = (float) vuR.getBottom() + 4.f;
    g.setColour(juce::Colour(0xffaa1111));
    g.drawLine(ncx, ncy, ncx + std::sin(a) * 44.f, ncy - std::cos(a) * 44.f, 2.f);
    g.restoreState();
    g.setColour(juce::Colours::black);
    g.drawRoundedRectangle(vuR.toFloat(), 4.f, 2.f);
    g.setFont(juce::Font(9.f, juce::Font::bold));
    g.drawText("VU", vuR.withTrimmedTop(vuR.getHeight() - 14), juce::Justification::centred);

    g.setColour(juce::Colour(0xff1a1814));
    g.setFont(juce::Font(8.5f, juce::Font::bold));
    for (auto& l : tLbls) g.drawText(l.text, l.r, juce::Justification::centred);
}
