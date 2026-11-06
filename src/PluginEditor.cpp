#include "PluginEditor.h"
#include "Sprak.h"

using namespace tb;
using namespace ArmColours;

namespace
{
juce::String U (const char* s) { return sprak::trU (s); }

void label (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& t, juce::Colour c = muted, float size = 9.5f, juce::Justification j = juce::Justification::centredLeft)
{
    g.setColour (c);
    g.setFont (juce::FontOptions (size, juce::Font::bold));
    g.drawText (sprak::tr (t), r, j, false);
}

class Logo : public juce::Component
{
public:
    std::function<void()> onClick;
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds();
        // turbinhjulet
        const auto c = juce::Point<float> (24.0f, (float) r.getCentreY());
        for (int i = 0; i < 8; ++i)
        {
            juce::Path blade;
            blade.addPieSegment (c.x - 18, c.y - 18, 36, 36, 0.0f, 0.55f, 0.35f);
            g.setColour (i % 2 ? sodium : sodiumDk);
            g.fillPath (blade, juce::AffineTransform::rotation ((float) i * juce::MathConstants<float>::twoPi / 8.0f + spin, c.x, c.y));
        }
        g.setColour (ground); g.fillEllipse (c.x - 5, c.y - 5, 10, 10);
        g.setColour (sodium);
        g.setFont (juce::FontOptions (34.0f, juce::Font::bold).withHorizontalScale (0.85f));
        g.drawText (sprak::tr ("TURBIN"), r.withTrimmedLeft (50).removeFromTop (38), juce::Justification::centredLeft);
        g.setColour (muted);
        g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
        if (TurbinProcessor::isDemo) g.setColour (sodium);
        g.drawText (TurbinProcessor::isDemo ? U ("DEMO · MASKINHALLEN · Phunkshunz AUDIO") : U ("MASKINHALLEN · Phunkshunz AUDIO"), r.withTrimmedLeft (52).withTrimmedTop (38).removeFromTop (12), juce::Justification::centredLeft);
    }
    void mouseUp (const juce::MouseEvent&) override { if (onClick) onClick(); }
    void mouseEnter (const juce::MouseEvent&) override { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    float spin = 0.0f;
};

// Ett kort: rubrik + innehåll. Barnen placeras av sidan.
struct Card : public juce::Component
{
    juce::String title, sub;
    Card (const juce::String& t, const juce::String& s = {}) : title (t), sub (s) { setInterceptsMouseClicks (false, true); }
    void paint (juce::Graphics& g) override { drawPanel (g, getLocalBounds(), title, sub); }
};

// ---------------------------------------------------------------- vågformen
class WaveView : public juce::Component, private juce::Timer
{
public:
    WaveView (TurbinProcessor& p, int o) : proc (p), osc (o), bank (TableBank::get()) { startTimerHz (20); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (ground); g.fillRoundedRectangle (r, 4.0f);
        const int table = (int) proc.apvts.getRawParameterValue (oid (osc, "tab"))->load();
        const float pos = proc.apvts.getRawParameterValue (oid (osc, "pos"))->load();
        const int warp = (int) proc.apvts.getRawParameterValue (oid (osc, "vrid"))->load();
        const float wamt = proc.apvts.getRawParameterValue (oid (osc, "vridm"))->load();
        const auto& T = bank->table (table);
        // några bildrutor bakom, i 3D-känsla
        for (int k = 3; k >= 0; --k)
        {
            const float fp = juce::jlimit (0.0f, 1.0f, pos - (float) k * 0.08f);
            juce::Path p;
            const float dx = (float) k * 6.0f, dy = (float) k * -5.0f;
            for (int i = 0; i <= 160; ++i)
            {
                const float ph = (float) i / 160.0f;
                const float v = readTable (T, fp, 2, warpPhase (warp, ph, wamt));
                const float x = r.getX() + 6 + dx + ph * (r.getWidth() - 36);
                const float y = r.getCentreY() + dy - v * (r.getHeight() * 0.38f);
                if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
            }
            g.setColour ((osc == 0 ? sodium : cold).withAlpha (k == 0 ? 1.0f : 0.18f));
            g.strokePath (p, juce::PathStrokeType (k == 0 ? 1.8f : 1.0f));
        }
        g.setColour (muted);
        g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
        g.drawText (U (tableName (table)) + "  " + juce::String (juce::roundToInt (pos * 63) + 1) + "/64", getLocalBounds().reduced (6, 3), juce::Justification::topLeft);
    }
private:
    void timerCallback() override
    {
        const float key = proc.apvts.getRawParameterValue (oid (osc, "tab"))->load() * 1000.0f + proc.apvts.getRawParameterValue (oid (osc, "pos"))->load()
                          + proc.apvts.getRawParameterValue (oid (osc, "vrid"))->load() * 100.0f + proc.apvts.getRawParameterValue (oid (osc, "vridm"))->load() * 10.0f;
        if (key != last) { last = key; repaint(); }
    }
    TurbinProcessor& proc;
    int osc;
    std::shared_ptr<const TableBank> bank;
    float last = -1;
};

// ---------------------------------------------------------------- stegverket
class StepEditor : public juce::Component, private juce::Timer
{
public:
    explicit StepEditor (TurbinProcessor& p) : proc (p) { startTimerHz (30); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (ground); g.fillRoundedRectangle (r, 4.0f);
        const int len = (int) std::lround (proc.apvts.getRawParameterValue ("steg_len")->load());
        const float w = r.getWidth() / (float) kSteps;
        const float mid = r.getCentreY();
        g.setColour (line2); g.drawHorizontalLine ((int) mid, r.getX(), r.getRight());
        const int now = proc.synth.stepIndex.load();
        for (int s = 0; s < kSteps; ++s)
        {
            const float v = proc.apvts.getRawParameterValue ("steg_" + juce::String (s + 1))->load();
            auto bar = juce::Rectangle<float> (r.getX() + s * w + 2, std::min (mid, mid - v * r.getHeight() * 0.45f), w - 4, std::fabs (v) * r.getHeight() * 0.45f);
            const bool on = s < len;
            g.setColour ((s == now ? text : cold).withAlpha (on ? 0.9f : 0.2f));
            g.fillRoundedRectangle (bar, 2.0f);
        }
        // nuvarande värde
        const float cur = proc.synth.stepNow.load();
        g.setColour (sodium);
        g.drawHorizontalLine ((int) (mid - cur * r.getHeight() * 0.45f), r.getX(), r.getX() + 6);
    }
    void mouseDown (const juce::MouseEvent& e) override { edit (e); }
    void mouseDrag (const juce::MouseEvent& e) override { edit (e); }
    void mouseUp (const juce::MouseEvent&) override { if (lastParam) lastParam->endChangeGesture(); lastParam = nullptr; }
private:
    void edit (const juce::MouseEvent& e)
    {
        const float w = (float) getWidth() / (float) kSteps;
        const int s = juce::jlimit (0, kSteps - 1, (int) ((float) e.x / w));
        const float v = juce::jlimit (-1.0f, 1.0f, ((float) getHeight() * 0.5f - (float) e.y) / ((float) getHeight() * 0.45f));
        auto* p = proc.apvts.getParameter ("steg_" + juce::String (s + 1));
        if (p != lastParam) { if (lastParam) lastParam->endChangeGesture(); p->beginChangeGesture(); lastParam = p; }
        p->setValueNotifyingHost (p->convertTo0to1 (e.mods.isRightButtonDown() ? 0.0f : v));
        repaint();
    }
    void timerCallback() override { repaint(); }
    TurbinProcessor& proc;
    juce::RangedAudioParameter* lastParam = nullptr;
};

// ---------------------------------------------------------------- en sladd i matrisen
class SlotRow : public juce::Component
{
public:
    SlotRow (TurbinProcessor& p, int i) : idx (i)
    {
        src.attach (p.apvts, mid (i, "kalla")); dst.attach (p.apvts, mid (i, "mal"));
        amt.setSliderStyle (juce::Slider::LinearBar);
        amt.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        amt.setColour (juce::Slider::trackColourId, sodium.withAlpha (0.6f));
        amt.setColour (juce::Slider::backgroundColourId, ground);
        amt.setDoubleClickReturnValue (true, 0.0);
        att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, mid (i, "mangd"), amt);
        amt.setTooltip (U ("Mängd: −100 .. +100. Dubbelklick = 0."));
        addAndMakeVisible (src); addAndMakeVisible (dst); addAndMakeVisible (amt);
    }
    void resized() override
    {
        auto r = getLocalBounds().withTrimmedLeft (22);
        src.setBounds (r.removeFromLeft (120).reduced (1)); r.removeFromLeft (4);
        dst.setBounds (r.removeFromLeft (140).reduced (1)); r.removeFromLeft (6);
        amt.setBounds (r.reduced (0, 4));
    }
    void paint (juce::Graphics& g) override
    {
        label (g, getLocalBounds().withWidth (20), juce::String (idx + 1), muted, 9.5f, juce::Justification::centredRight);
        const float v = (float) amt.getValue();
        auto b = amt.getBounds().toFloat();
        g.setColour (text.withAlpha (0.6f));
        g.drawVerticalLine ((int) b.getCentreX(), b.getY(), b.getBottom());
        label (g, amt.getBounds().reduced (4, 0), (v > 0 ? "+" : "") + juce::String (juce::roundToInt (v * 100)), text, 9.0f, juce::Justification::centredRight);
    }
private:
    int idx;
    ParamCombo src, dst;
    juce::Slider amt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

// Ratt som visar makronamnet från presetet.
class MacroKnob : public juce::Component
{
public:
    MacroKnob (TurbinProcessor& p, int m) : proc (p), index (m)
    {
        knob.attach (p.apvts, "makro" + juce::String (m + 1), "MAKRO " + juce::String (m + 1));
        knob.setAccent (m % 2 ? cold : sodium);
        addAndMakeVisible (knob);
    }
    void refresh()
    {
        const auto n = proc.macroName (index);
        knob.attach (proc.apvts, "makro" + juce::String (index + 1), n.isEmpty() ? "MAKRO " + juce::String (index + 1) : n);
    }
    void resized() override { knob.setBounds (getLocalBounds()); }
private:
    TurbinProcessor& proc;
    int index;
    Knob knob;
};
} // namespace

// ---------------------------------------------------------------- sidorna
class Page : public juce::Component
{
public:
    explicit Page (TurbinProcessor& p) : proc (p) {}
protected:
    Knob& knob (const juce::String& id, const juce::String& name, juce::Colour c = sodium, const juce::String& tip = {})
    {
        auto k = std::make_unique<Knob>();
        k->attach (proc.apvts, id, name); k->setAccent (c);
        if (tip.isNotEmpty()) k->slider.setTooltip (tip);
        addAndMakeVisible (*k);
        knobs.push_back (std::move (k));
        return *knobs.back();
    }
    ParamCombo& combo (const juce::String& id, const juce::String& tip = {})
    {
        auto c = std::make_unique<ParamCombo>();
        c->attach (proc.apvts, id);
        if (tip.isNotEmpty()) c->setTooltip (tip);
        addAndMakeVisible (*c);
        combos.push_back (std::move (c));
        return *combos.back();
    }
    ParamToggle& toggle (const juce::String& id, const juce::String& text, const juce::String& tip = {})
    {
        auto t = std::make_unique<ParamToggle> (text);
        t->attach (proc.apvts, id);
        if (tip.isNotEmpty()) t->setTooltip (tip);
        addAndMakeVisible (*t);
        toggles.push_back (std::move (t));
        return *toggles.back();
    }
    Card& card (const juce::String& t, const juce::String& s = {})
    {
        auto c = std::make_unique<Card> (t, s);
        addAndMakeVisible (*c, 0);
        cards.push_back (std::move (c));
        return *cards.back();
    }
    // Tärning uppe till höger på ett kort.
    void dice (Card& c, const char* section, juce::Colour col = sodium)
    {
        auto d = std::make_unique<DiceButton> (sprak::trU ("Slumpa ") + c.title + sprak::trU (" inom gränser som låter bra. ÅNGRA tar tillbaka."));
        d->accent = col;
        d->onClick = [this, section] { proc.randomise (section); };
        c.sub = {};
        addAndMakeVisible (*d);
        dices.push_back ({ &c, std::move (d) });
    }
    void placeDice()
    {
        for (auto& [c, d] : dices) { d->setBounds (c->getRight() - 32, c->getY() + 6, 22, 22); d->toFront (false); }
    }
    std::vector<std::pair<Card*, std::unique_ptr<DiceButton>>> dices;
    static void row (juce::Rectangle<int> r, std::initializer_list<juce::Component*> cs, int w = 58)
    {
        for (auto* c : cs) { c->setBounds (r.removeFromLeft (w).withSizeKeepingCentre (std::min (w, 58), std::min (r.getHeight(), 62))); }
    }
    TurbinProcessor& proc;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<std::unique_ptr<ParamCombo>> combos;
    std::vector<std::unique_ptr<ParamToggle>> toggles;
    std::vector<std::unique_ptr<Card>> cards;
};

class MotorPage : public Page
{
public:
    explicit MotorPage (TurbinProcessor& p) : Page (p), waveA (p, 0), waveB (p, 1)
    {
        for (int o = 0; o < 2; ++o)
        {
            auto& c = card (o == 0 ? "KAMMARE A" : "KAMMARE B", U ("vågtabell"));
            oc[o] = &c;
            const auto col = o == 0 ? sodium : cold;
            tab[o] = &combo (oid (o, "tab"), U ("Vilken vågtabell. Alla 24 är framräknade i TURBIN."));
            warp[o] = &combo (oid (o, "vrid"), U ("Vridning av fasen: BÖJ, SPEGEL, SYNK eller KVANT."));
            ok[o][0] = &knob (oid (o, "pos"), "POSITION", col, U ("Var i tabellen: 64 bildrutor som glider in i varandra."));
            ok[o][1] = &knob (oid (o, "vridm"), "VRID", col);
            ok[o][2] = &knob (oid (o, "niva"), U ("NIVÅ"), col);
            ok[o][3] = &knob (oid (o, "okt"), "OKTAV", col);
            ok[o][4] = &knob (oid (o, "semi"), "HALVTON", col);
            ok[o][5] = &knob (oid (o, "fin"), "FIN", col);
            ok[o][6] = &knob (oid (o, "uni"), "UNISON", col, U ("1–7 röster per ton."));
            ok[o][7] = &knob (oid (o, "det"), "DETUNE", col);
            ok[o][8] = &knob (oid (o, "sprid"), "STEREO", col);
        }
        addAndMakeVisible (waveA); addAndMakeVisible (waveB);
        navCard = &card ("NAV", U ("fasmodulering"));
        nav[0] = &knob ("nav_kvot", "KVOT", concrete, U ("Navets frekvens i förhållande till tonen."));
        nav[1] = &knob ("nav_a", U ("NAV → A"), concrete); nav[2] = &knob ("nav_b", U ("NAV → B"), concrete); nav[3] = &knob ("b_till_a", U ("B → A"), concrete, U ("Kammare B fasmodulerar kammare A."));
        brusCard = &card ("BRUS");
        brus[0] = &knob ("brus", U ("NIVÅ"), steel); brus[1] = &knob ("brusfarg", U ("FÄRG"), steel);
        drivCard = &card ("DRIV");
        drivTyp = &combo ("driv_typ");
        driv = &knob ("driv", "DRIV", concrete);
        rostCard = &card (U ("RÖSTER"));
        rostLage = &combo ("rostlage", U ("POLY, MONO eller LEGATO (glider utan att starta om envelopen)."));
        rost[0] = &knob ("glid", "GLID"); rost[1] = &knob ("bojning", U ("BÖJNING")); rost[2] = &knob ("poly", "POLY"); rost[3] = &knob ("niva", U ("NIVÅ")); rost[4] = &knob ("anslag", "ANSLAG");
        for (int f = 0; f < 2; ++f)
        {
            fc[f] = &card (f == 0 ? "FILTER 1" : "FILTER 2");
            ftyp[f] = &combo (fid (f, "typ"), U ("LP 12/24, BP, HP, NOTCH, STEGE (fyrpolig), KAM (stämd) eller FORMANT (vokaler)."));
            fk[f][0] = &knob (fid (f, "frek"), "FREKVENS", cold); fk[f][1] = &knob (fid (f, "res"), "RESONANS", cold);
            fk[f][2] = &knob (fid (f, "env"), "ENV 2", cold); fk[f][3] = &knob (fid (f, "key"), "TANGENT", cold);
        }
        rutt = &combo ("rutt", U ("SERIE: filter 1 sen 2. PARALLELL: båda på samma signal."));
        ampCard = &card ("AMP", "envelope");
        dice (*oc[0], "a", sodium); dice (*oc[1], "b", cold); dice (*navCard, "nav", concrete); dice (*brusCard, "brus", steel);
        dice (*drivCard, "driv", concrete); dice (*fc[0], "f1", cold); dice (*fc[1], "f2", cold); dice (*ampCard, "amp", sodium);
        amp[0] = &knob ("amp_a", "ATTACK", sodium); amp[1] = &knob ("amp_d", "DECAY", sodium); amp[2] = &knob ("amp_s", "SUSTAIN", sodium); amp[3] = &knob ("amp_r", "RELEASE", sodium);
    }

    void resized() override
    {
        for (int o = 0; o < 2; ++o)
        {
            auto r = juce::Rectangle<int> (0, o * 258, 430, 250);
            oc[o]->setBounds (r);
            auto in = r.reduced (10, 8).withTrimmedTop (22);
            auto top = in.removeFromTop (88);
            (o == 0 ? waveA : waveB).setBounds (top.removeFromLeft (190));
            top.removeFromLeft (8);
            tab[o]->setBounds (top.removeFromTop (24).withWidth (212));
            top.removeFromTop (6);
            warp[o]->setBounds (top.removeFromTop (24).withWidth (82));
            ok[o][0]->setBounds (r.getX() + 298, r.getY() + 58, 58, 62);
            ok[o][1]->setBounds (r.getX() + 360, r.getY() + 58, 58, 62);
            in.removeFromTop (6);
            row (in.removeFromTop (64), { ok[o][2], ok[o][3], ok[o][4], ok[o][5], ok[o][6], ok[o][7], ok[o][8] });
        }
        auto mc = juce::Rectangle<int> (440, 0, 320, 516);
        navCard->setBounds (mc.removeFromTop (110));
        row (navCard->getBounds().reduced (12, 0).withTrimmedTop (32).withHeight (66), { nav[0], nav[1], nav[2], nav[3] }, 74);
        mc.removeFromTop (8);
        auto bd = mc.removeFromTop (110);
        brusCard->setBounds (bd.removeFromLeft (150));
        row (brusCard->getBounds().reduced (10, 0).withTrimmedTop (32).withHeight (66), { brus[0], brus[1] }, 64);
        bd.removeFromLeft (8);
        drivCard->setBounds (bd);
        drivTyp->setBounds (bd.getX() + 12, bd.getY() + 36, 80, 24);
        driv->setBounds (bd.getX() + 98, bd.getY() + 34, 58, 62);
        mc.removeFromTop (8);
        rostCard->setBounds (mc);
        rostLage->setBounds (mc.getX() + 12, mc.getY() + 36, 110, 24);
        row (mc.reduced (12, 0).withTrimmedTop (72).withHeight (66), { rost[0], rost[1], rost[2] }, 74);
        row (mc.reduced (12, 0).withTrimmedTop (150).withHeight (66), { rost[3], rost[4] }, 74);

        auto rc = juce::Rectangle<int> (770, 0, 320, 516);
        for (int f = 0; f < 2; ++f)
        {
            auto c = rc.removeFromTop (150);
            fc[f]->setBounds (c);
            ftyp[f]->setBounds (c.getRight() - 118, c.getY() + 6, 106, 22);
            row (c.reduced (12, 0).withTrimmedTop (40).withHeight (66), { fk[f][0], fk[f][1], fk[f][2], fk[f][3] }, 74);
            rc.removeFromTop (8);
        }
        rutt->setBounds (fc[1]->getX() + 12, fc[1]->getBottom() - 30, 110, 22);
        ampCard->setBounds (rc);
        row (rc.reduced (12, 0).withTrimmedTop (40).withHeight (66), { amp[0], amp[1], amp[2], amp[3] }, 74);
        // filtertypen flyttas vänster om tärningen
        for (int f = 0; f < 2; ++f) ftyp[f]->setBounds (fc[f]->getRight() - 146, fc[f]->getY() + 6, 106, 22);
        placeDice();
    }

private:
    WaveView waveA, waveB;
    Card* oc[2] {}; ParamCombo* tab[2] {}; ParamCombo* warp[2] {}; Knob* ok[2][9] {};
    Card *navCard {}, *brusCard {}, *drivCard {}, *rostCard {}, *ampCard {}, *fc[2] {};
    Knob* nav[4] {}; Knob* brus[2] {}; ParamCombo* drivTyp {}; Knob* driv {}; ParamCombo* rostLage {}; Knob* rost[5] {};
    ParamCombo* ftyp[2] {}; Knob* fk[2][4] {}; ParamCombo* rutt {}; Knob* amp[4] {};
};

class MotionPage : public Page
{
public:
    explicit MotionPage (TurbinProcessor& p) : Page (p), steps (p)
    {
        e2Card = &card ("ENV 2", "filter / sladdar");
        for (int i = 0; i < 4; ++i) e2[i] = &knob (juce::String ("e2_") + "adsr"[i], juce::StringArray { "ATTACK", "DECAY", "SUSTAIN", "RELEASE" }[i], cold);
        e3Card = &card ("ENV 3", "kan loopa");
        for (int i = 0; i < 4; ++i) e3[i] = &knob (juce::String ("e3_") + "adsr"[i], juce::StringArray { "ATTACK", "DECAY", "SUSTAIN", "RELEASE" }[i], concrete);
        e3loop = &toggle ("e3_loop", "LOOP", U ("Envelopen börjar om när den är klar: en långsam, formbar LFO."));
        for (int l = 0; l < 2; ++l)
        {
            lc[l] = &card (l == 0 ? "LFO 1" : "LFO 2");
            lform[l] = &combo (lfid (l, "form"));
            lsync[l] = &combo (lfid (l, "synk"), U ("FRI = egen fart. Annars i takt med låten."));
            lhast[l] = &knob (lfid (l, "hast"), "FART", sodium);
            lom[l] = &toggle (lfid (l, "om"), "OMSTART", U ("Börjar om vid varje ton (per röst). Av = följer låten, samma för alla röster."));
        }
        stepCard = &card ("STEGVERK", U ("16 steg i takt · dra för att rita, högerklick = 0"));
        addAndMakeVisible (steps);
        stepLen = &knob ("steg_len", U ("LÄNGD"), cold); stepGlid = &knob ("steg_glid", "GLID", cold);
        stepTakt = &combo ("steg_takt");
        matCard = &card ("SLADDAR", U ("16 modulationer: källa → mål"));
        dice (*e2Card, "e2", cold); dice (*e3Card, "e3", concrete); dice (*lc[0], "lfo1", sodium); dice (*lc[1], "lfo2", sodium);
        dice (*stepCard, "steg", cold); dice (*matCard, "sladdar", sodium);
        for (int i = 0; i < kSlots; ++i) { slots[(size_t) i] = std::make_unique<SlotRow> (p, i); addAndMakeVisible (*slots[(size_t) i]); }
    }
    void resized() override
    {
        auto top = juce::Rectangle<int> (0, 0, 1090, 112);
        const int w = (1090 - 24) / 4;
        e2Card->setBounds (top.removeFromLeft (w)); top.removeFromLeft (8);
        row (e2Card->getBounds().reduced (8, 0).withTrimmedTop (34).withHeight (66), { e2[0], e2[1], e2[2], e2[3] }, 64);
        e3Card->setBounds (top.removeFromLeft (w)); top.removeFromLeft (8);
        row (e3Card->getBounds().reduced (8, 0).withTrimmedTop (34).withHeight (66), { e3[0], e3[1], e3[2], e3[3] }, 64);
        e3loop->setBounds (e3Card->getRight() - 90, e3Card->getY() + 7, 50, 20);
        for (int l = 0; l < 2; ++l)
        {
            lc[l]->setBounds (top.removeFromLeft (w)); top.removeFromLeft (8);
            auto c = lc[l]->getBounds();
            lform[l]->setBounds (c.getX() + 10, c.getY() + 34, 112, 22);
            lsync[l]->setBounds (c.getX() + 10, c.getY() + 62, 112, 22);
            lhast[l]->setBounds (c.getX() + 128, c.getY() + 32, 58, 62);
            lom[l]->setBounds (c.getRight() - 110, c.getY() + 7, 70, 20);
        }
        auto st = juce::Rectangle<int> (0, 120, 1090, 140);
        stepCard->setBounds (st);
        steps.setBounds (st.getX() + 12, st.getY() + 30, 860, 100);
        stepTakt->setBounds (st.getX() + 884, st.getY() + 34, 80, 22);
        stepLen->setBounds (st.getX() + 884, st.getY() + 62, 58, 66);
        stepGlid->setBounds (st.getX() + 948, st.getY() + 62, 58, 66);
        auto mt = juce::Rectangle<int> (0, 268, 1090, 248);
        matCard->setBounds (mt);
        auto in = mt.reduced (10, 8).withTrimmedTop (24);
        auto left = in.removeFromLeft (in.getWidth() / 2 - 6); in.removeFromLeft (12);
        for (int i = 0; i < kSlots; ++i)
        {
            auto& col = i < 8 ? left : in;
            slots[(size_t) i]->setBounds (col.removeFromTop (26));
        }
        placeDice();
    }
private:
    StepEditor steps;
    Card *e2Card {}, *e3Card {}, *lc[2] {}, *stepCard {}, *matCard {};
    Knob *e2[4] {}, *e3[4] {}, *lhast[2] {}, *stepLen {}, *stepGlid {};
    ParamCombo *lform[2] {}, *lsync[2] {}, *stepTakt {};
    ParamToggle *e3loop {}, *lom[2] {};
    std::array<std::unique_ptr<SlotRow>, kSlots> slots;
};

class FxPage : public Page
{
public:
    explicit FxPage (TurbinProcessor& p) : Page (p)
    {
        chCard = &card ("CHORUS", U ("två röster i kvadratur"));
        ch[0] = &knob ("ch_hast", "FART", cold); ch[1] = &knob ("ch_djup", "DJUP", cold); ch[2] = &knob ("ch_mix", "MIX", cold);
        dlCard = &card ("DELAY", U ("i takt · band i återkopplingen"));
        dlTid = &combo ("dl_tid");
        dl[0] = &knob ("dl_aterk", U ("ÅTERKOPPLING"), sodium); dl[1] = &knob ("dl_ton", "TON", sodium); dl[2] = &knob ("dl_mix", "MIX", sodium);
        pp = &toggle ("dl_pingpong", "PING-PONG");
        rvCard = &card ("REVERB", U ("åttalinjers rum"));
        rv[0] = &knob ("rv_storlek", "STORLEK", concrete); rv[1] = &knob ("rv_damp", U ("DÄMPNING"), concrete); rv[2] = &knob ("rv_mix", "MIX", concrete);
        mCard = &card ("MASTER", U ("golvgaranti: limiter vid −0,3 dBFS"));
        dice (*chCard, "chorus", cold); dice (*dlCard, "delay", sodium); dice (*rvCard, "reverb", concrete);
        ms[0] = &knob ("bredd", "BREDD", steel); ms[1] = &knob ("master", "MASTER", steel);
    }
    void resized() override
    {
        auto r = juce::Rectangle<int> (0, 0, 1090, 160);
        const int w = (1090 - 24) / 4;
        chCard->setBounds (r.removeFromLeft (w)); r.removeFromLeft (8);
        row (chCard->getBounds().reduced (12, 0).withTrimmedTop (50).withHeight (66), { ch[0], ch[1], ch[2] }, 80);
        dlCard->setBounds (r.removeFromLeft (w)); r.removeFromLeft (8);
        dlTid->setBounds (dlCard->getX() + 12, dlCard->getY() + 34, 80, 22);
        pp->setBounds (dlCard->getX() + 98, dlCard->getY() + 34, 90, 22);
        row (dlCard->getBounds().reduced (12, 0).withTrimmedTop (70).withHeight (66), { dl[0], dl[1], dl[2] }, 80);
        rvCard->setBounds (r.removeFromLeft (w)); r.removeFromLeft (8);
        row (rvCard->getBounds().reduced (12, 0).withTrimmedTop (50).withHeight (66), { rv[0], rv[1], rv[2] }, 80);
        mCard->setBounds (r);
        row (mCard->getBounds().reduced (12, 0).withTrimmedTop (50).withHeight (66), { ms[0], ms[1] }, 80);
        helpArea = { 0, 176, 1090, 300 };
        placeDice();
    }
    void paint (juce::Graphics& g) override
    {
        g.setColour (muted);
        g.setFont (juce::FontOptions (12.5f));
        g.drawFittedText (U ("Effekterna går också att styra med sladdar: välj CHORUS, DELAY eller REVERB som mål, med en makro, STEGVERKET, modhjulet eller en LFO som inte startar om som källa.\n\n"
                             "Allt under –0,3 dBFS släpps igenom orört. Toppar över det tas av limitern, så TURBIN klipper aldrig i Bitwig."),
                          helpArea.reduced (12, 0), juce::Justification::topLeft, 6);
    }
private:
    Card *chCard {}, *dlCard {}, *rvCard {}, *mCard {};
    Knob *ch[3] {}, *dl[3] {}, *rv[3] {}, *ms[2] {};
    ParamCombo* dlTid {};
    ParamToggle* pp {};
    juce::Rectangle<int> helpArea;
};

// ---------------------------------------------------------------- innehållet
class TurbinContent : public juce::Component, private juce::Timer
{
public:
    explicit TurbinContent (TurbinProcessor& p) : proc (p), motor (p), motion (p), fxPage (p)
    {
        logo.onClick = [this] { about.setVisible (true); about.toFront (false); };
        addAndMakeVisible (logo);
        catBox.addItemList (presetCategories(), 1);
        catBox.onChange = [this] { fillPresets(); };
        catBox.setTooltip (U ("Kategori"));
        addAndMakeVisible (catBox);
        presetBox.onChange = [this] { const int id = presetBox.getSelectedId(); if (id > 0) proc.applyPreset (id - 1); };
        addAndMakeVisible (presetBox);
        prevBtn.onClick = [this] { step (-1); }; nextBtn.onClick = [this] { step (1); };
        addAndMakeVisible (prevBtn); addAndMakeVisible (nextBtn);
        spinBtn.setColour (juce::TextButton::buttonColourId, sodium);
        spinBtn.setColour (juce::TextButton::textColourOffId, ground);
        spinBtn.setTooltip (U ("SNURRA: ett nytt ljud ur ett slumpat fabriksljud. Alltid inom gränser som låter bra."));
        spinBtn.onClick = [this] { proc.spin (1.0f); };
        addAndMakeVisible (spinBtn);
        allBtn.setColour (juce::TextButton::buttonColourId, sodium.withAlpha (0.3f));
        allBtn.setTooltip (U ("Slumpa allt, inom gränser som låter bra. Makrona behålls. ÅNGRA tar tillbaka."));
        allBtn.onClick = [this] { proc.randomise ("allt"); };
        undoBtn.setTooltip (U ("Tillbaka till hur det var före senaste slumpen, SNURRA eller presetet."));
        undoBtn.onClick = [this] { proc.undo(); };
        addAndMakeVisible (allBtn); addAndMakeVisible (undoBtn);
        saveBtn.setTooltip (U ("Spara ljudet i Musik/Phunkshunz/TURBIN Presets."));
        saveBtn.onClick = [this] { askSave(); };
        addAndMakeVisible (saveBtn);
        userBox.setTextWhenNothingSelected ("EGNA");
        userBox.onChange = [this] { const int i = userBox.getSelectedId() - 1; if (i >= 0 && i < userFiles.size()) proc.loadUserPreset (userFiles[i]); userBox.setSelectedId (0, juce::dontSendNotification); };
        addAndMakeVisible (userBox);
        fillUser();
        for (int m = 0; m < kMacros; ++m) { macros[(size_t) m] = std::make_unique<MacroKnob> (p, m); addAndMakeVisible (*macros[(size_t) m]); }
        for (int t = 0; t < 3; ++t)
        {
            tabs[t].setButtonText (juce::StringArray { "MOTOR", U ("RÖRELSE"), "EFFEKTER" }[t]);
            tabs[t].setRadioGroupId (77);
            tabs[t].setClickingTogglesState (true);
            tabs[t].onClick = [this, t] { showPage (t); };
            addAndMakeVisible (tabs[t]);
        }
        addChildComponent (motor); addChildComponent (motion); addChildComponent (fxPage);
        tabs[0].setToggleState (true, juce::dontSendNotification);
        showPage (0);
        addChildComponent (about);
        syncPresetUi();
        if (TurbinProcessor::isDemo) setupDemo();
        startTimerHz (30);
    }

    // ---------------- demo ----------------
    // Öppet: ljudlistan (16 ljud) och de åtta makrona. Sidorna går att titta på men inte vrida på.
    void setupDemo()
    {
        spinBtn.setVisible (false); saveBtn.setVisible (false); // köpknappen sitter där
        demoLocked = { &userBox, &allBtn, &undoBtn, &motor, &motion, &fxPage };
        const auto tip = U ("Finns i fullversionen");
        for (auto* c : demoLocked)
        {
            c->setEnabled (false);
            c->setAlpha (c == &motor || c == &motion || c == &fxPage ? 0.55f : 0.35f);
            if (auto* t = dynamic_cast<juce::SettableTooltipClient*> (c)) t->setTooltip (tip);
        }
        buyBtn.setButtonText (U ("KÖP FULLVERSION"));
        buyBtn.setTooltip (U ("Lås upp allt i TURBIN: €20, eller alla 13 maskiner för €89"));
        buyBtn.setColour (juce::TextButton::buttonColourId, sodium);
        buyBtn.setColour (juce::TextButton::textColourOffId, juce::Colours::black);
        buyBtn.onClick = [] { juce::URL ("https://payhip.com/b/kCEl0").launchInDefaultBrowser(); };
        addAndMakeVisible (buyBtn);
    }

    void paintOverChildren (juce::Graphics& g) override
    {
        if (! TurbinProcessor::isDemo || about.isVisible()) return;
        for (auto* c : demoLocked)
        {
            if (! c->isVisible() || c->getWidth() < 12) continue;
            const auto b = c->getBounds().toFloat();
            const bool page = c == &motor || c == &motion || c == &fxPage;
            const float w = page ? 16.0f : 8.0f, h = page ? 12.0f : 6.0f;
            juce::Rectangle<float> body (b.getRight() - w - (page ? 14.0f : 1.0f), b.getY() + (page ? 14.0f : 5.0f), w, h);
            g.setColour (sodium);
            g.fillRoundedRectangle (body, 1.2f);
            juce::Path shackle;
            shackle.addCentredArc (body.getCentreX(), body.getY(), w * 0.32f, w * 0.38f, 0.0f,
                                   -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, true);
            g.strokePath (shackle, juce::PathStrokeType (page ? 2.2f : 1.3f));
            if (page)
            {
                g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
                g.drawText (U ("Finns i fullversionen"), body.toNearestInt().translated (-170, 0).withWidth (162), juce::Justification::centredRight);
            }
        }
    }

    void resized() override
    {
        logo.setBounds (12, 8, 230, 54);
        catBox.setBounds (256, 18, 110, 28);
        presetBox.setBounds (372, 18, 250, 28);
        prevBtn.setBounds (626, 18, 30, 28); nextBtn.setBounds (660, 18, 30, 28);
        spinBtn.setBounds (700, 14, 100, 36);
        saveBtn.setBounds (808, 18, 70, 28);
        userBox.setBounds (884, 18, 110, 28);
        meterArea = { 1004, 18, 84, 28 };
        auto mr = juce::Rectangle<int> (12, 70, 1076, 88);
        macroArea = mr;
        auto inner = mr.reduced (14, 6).withTrimmedLeft (70);
        const int w = inner.getWidth() / kMacros;
        for (auto& m : macros) m->setBounds (inner.removeFromLeft (w).withSizeKeepingCentre (70, 72));
        for (int t = 0; t < 3; ++t) tabs[t].setBounds (12 + t * 112, 166, 106, 26);
        allBtn.setBounds (902, 166, 110, 26);
        undoBtn.setBounds (1016, 166, 72, 26);
        buyBtn.setBounds (700, 14, 178, 36); // demo: i stället för SNURRA och SPARA
        const auto page = juce::Rectangle<int> (5, 198, 1090, 516);
        motor.setBounds (page); motion.setBounds (page); fxPage.setBounds (page);
        about.setBounds (getLocalBounds());
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (ground);
        drawPanel (g, macroArea, {}, {});
        label (g, macroArea.reduced (14, 0).withWidth (70), "MAKRON", sodium, 12.0f);
        // nivå och röster
        g.setColour (raised); g.fillRoundedRectangle (meterArea.toFloat(), 4.0f);
        const float m = juce::jlimit (0.0f, 1.0f, proc.synth.meter.load());
        g.setColour ((m > 0.95f ? concrete : cold).withAlpha (0.85f));
        g.fillRoundedRectangle (meterArea.reduced (3).withWidth ((int) ((meterArea.getWidth() - 6) * m)).toFloat(), 3.0f);
        label (g, meterArea, juce::String (proc.synth.activeVoices.load()) + U (" röster"), text, 9.5f, juce::Justification::centred);
        label (g, { 360, 4, 400, 12 }, proc.patchName(), muted, 9.0f);
    }

private:
    void showPage (int t)
    {
        motor.setVisible (t == 0); motion.setVisible (t == 1); fxPage.setVisible (t == 2);
    }
    void fillPresets()
    {
        presetBox.clear (juce::dontSendNotification);
        const auto cat = catBox.getText();
        const auto& all = presets();
        for (size_t i = 0; i < all.size(); ++i) if (all[i].category == cat && TurbinProcessor::presetAllowed ((int) i)) presetBox.addItem (all[i].name, (int) i + 1);
        const int cp = proc.currentPreset.load();
        if (cp >= 0 && (size_t) cp < all.size() && all[(size_t) cp].category == cat) presetBox.setSelectedId (cp + 1, juce::dontSendNotification);
    }
    void syncPresetUi()
    {
        const int cp = proc.currentPreset.load();
        const auto& all = presets();
        if (cp >= 0 && (size_t) cp < all.size())
        {
            if (catBox.getText() != all[(size_t) cp].category) { catBox.setText (all[(size_t) cp].category, juce::dontSendNotification); fillPresets(); }
            presetBox.setSelectedId (cp + 1, juce::dontSendNotification);
        }
        else presetBox.setText (proc.patchName(), juce::dontSendNotification);
        for (auto& m : macros) m->refresh();
    }
    void step (int d)
    {
        if (TurbinProcessor::isDemo)
        {
            const auto& v = TurbinProcessor::demoPresets();
            const int n = (int) v.size();
            const auto it = std::find (v.begin(), v.end(), proc.currentPreset.load());
            const int pos = it == v.end() ? (d > 0 ? -1 : 0) : (int) (it - v.begin());
            proc.applyPreset (v[(size_t) ((pos + d + n) % n)]);
            return;
        }
        const int n = (int) presets().size();
        int cp = proc.currentPreset.load();
        if (cp < 0) cp = 0;
        proc.applyPreset ((cp + d + n) % n);
    }
    void fillUser()
    {
        userFiles = proc.userPresets();
        userBox.clear (juce::dontSendNotification);
        for (int i = 0; i < userFiles.size(); ++i) userBox.addItem (userFiles[i].getFileNameWithoutExtension(), i + 1);
    }
    void askSave()
    {
        auto* w = new juce::AlertWindow (U ("Spara ljud"), U ("Vad ska ljudet heta?"), juce::MessageBoxIconType::NoIcon, this);
        w->addTextEditor ("namn", proc.patchName());
        w->addButton ("SPARA", 1, juce::KeyPress (juce::KeyPress::returnKey));
        w->addButton ("AVBRYT", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        w->enterModalState (true, juce::ModalCallbackFunction::create ([this, w] (int r)
        {
            if (r == 1)
            {
                const auto name = w->getTextEditorContents ("namn").trim();
                if (name.isNotEmpty() && proc.saveUserPreset (name)) fillUser();
            }
        }), true);
    }
    void timerCallback() override
    {
        const int v = proc.nameVersion.load();
        if (v != lastVersion) { lastVersion = v; syncPresetUi(); repaint(); }
        undoBtn.setEnabled (proc.canUndo());
        logo.spin += 0.02f + 0.25f * proc.synth.meter.load();
        logo.repaint();
        repaint (meterArea);
    }

    TurbinProcessor& proc;
    Logo logo;
    juce::ComboBox catBox, presetBox, userBox;
    juce::TextButton buyBtn;
    std::vector<juce::Component*> demoLocked;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, spinBtn { "SNURRA" }, saveBtn { "SPARA" }, allBtn { "SLUMPA ALLT" }, undoBtn { sprak::trU ("ÅNGRA") };
    std::array<std::unique_ptr<MacroKnob>, kMacros> macros;
    juce::TextButton tabs[3];
    MotorPage motor;
    MotionPage motion;
    FxPage fxPage;
    AboutOverlay about { "TURBIN", U ("kraftverket i Maskinhallen") + " · v1.1" };
    juce::Rectangle<int> meterArea, macroArea;
    juce::Array<juce::File> userFiles;
    int lastVersion = -1;
};

TurbinEditor::TurbinEditor (TurbinProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);
    sprak::laddaOm();
    byggPanel();
    sprakKnapp.accent = sodium;
    sprakKnapp.onClick = [this]
    {
        sprak::sattEngelska (! sprak::engelska());
        // bygg om panelen efter klicket, aldrig mitt i det
        juce::Component::SafePointer<TurbinEditor> self (this);
        juce::MessageManager::callAsync ([self] { if (self != nullptr) self->byggPanel(); });
    };
    addAndMakeVisible (sprakKnapp);
    if (! TurbinProcessor::isDemo) addChildComponent (licensRuta);
    setResizable (true, true);
    setResizeLimits (kW * 3 / 4, kH * 3 / 4, kW * 3 / 2, kH * 3 / 2);
    getConstrainer()->setFixedAspectRatio ((double) kW / kH);
    setSize (kW, kH);
}

TurbinEditor::~TurbinEditor() { setLookAndFeel (nullptr); }

void TurbinEditor::byggPanel()
{
    content.reset();
    content = std::make_unique<TurbinContent> (proc);
    sprak::oversattAllt (*content);
    addAndMakeVisible (*content);
    content->setBounds (0, 0, kW, kH);
    sprakKnapp.toFront (false);
    licensRuta.texter();
    licensRuta.toFront (false);
    sprakKnapp.repaint();
    if (getWidth() > 0) resized();
}

void TurbinEditor::resized()
{
    content->setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) kW));
    // SV | EN, i samma skala som panelen
    sprakKnapp.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) kW));
    sprakKnapp.setBounds (12 + 188, 8 + 10, 38, 14);
    licensRuta.setBounds (getLocalBounds());
    licensRuta.toFront (false);
}
