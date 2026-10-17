#include "PluginEditor.h"

using namespace valv;

namespace
{
constexpr int kW = 1080, kH = 704;
}

ValvEditor::ValvEditor (ValvProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      diceOsc (juce::String::fromUTF8 ("Slumpa OSC")), diceFilter (juce::String::fromUTF8 ("Slumpa FILTER")),
      diceEnv (juce::String::fromUTF8 ("Slumpa KUVERT")), diceLfo (juce::String::fromUTF8 ("Slumpa LFO")),
      diceFx (juce::String::fromUTF8 ("Slumpa EFFEKT")),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    using namespace ValvColours;
    setLookAndFeel (&lnf);

    // överst: bläddra, tärning, ångra
    prevBtn.setButtonText (juce::String::fromUTF8 ("◀"));
    nextBtn.setButtonText (juce::String::fromUTF8 ("▶"));
    undoBtn.setButtonText (juce::String::fromUTF8 ("ÅNGRA"));
    prevBtn.onClick = [this] { step (-1); };
    nextBtn.onClick = [this] { step (1); };
    undoBtn.onClick = [this] { proc.undo(); };
    undoBtn.setTooltip (juce::String::fromUTF8 ("Backar senaste tärningsslaget eller ljudbytet"));
    for (auto* c : { (juce::Component*) &prevBtn, (juce::Component*) &nextBtn, (juce::Component*) &undoBtn, (juce::Component*) &presetBox })
        addAndMakeVisible (c);
    presetBox.setJustificationType (juce::Justification::centredLeft);
    refreshPresetBox();
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id > 0 && id - 1 != proc.currentPreset.load()) proc.loadPreset (id - 1);
    };
    bigDice.setColour (sodium);
    bigDice.onClick = [this] { proc.dice (ValvProcessor::DiceAll); };
    addAndMakeVisible (bigDice);

    // VALVET
    for (auto& g : presetGroups())
    {
        auto* b = groupBtns.add (new juce::TextButton (g));
        b->setClickingTogglesState (false);
        b->onClick = [this, g] { showGroup (g); };
        b->setTooltip (groupInfo (g));
        addAndMakeVisible (b);
    }
    list.setModel (this);
    list.setRowHeight (26);
    list.setColour (juce::ListBox::backgroundColourId, panel);
    list.setOutlineThickness (0);
    addAndMakeVisible (list);

    // rattar
    const auto& defs = paramDefs();
    for (int k = 0; k < NumParams; ++k)
    {
        const auto kind = defs[(size_t) k].kind;
        if (kind != Kind::Float && kind != Kind::Int) continue;
        auto kn = std::make_unique<Knob>();
        kn->attach (proc.apvts, ValvProcessor::idOf (k), juce::String::fromUTF8 (defs[(size_t) k].name));
        addAndMakeVisible (*kn);
        knobs[(size_t) k] = std::move (kn);
    }
    for (int k : { FA, FD, FS, FR }) knobs[(size_t) k]->setAccent (cold);
    for (int k : { LfoRate, LfoCut, LfoPitch, LfoAmp }) knobs[(size_t) k]->setAccent (cold);
    for (int k : { Drive, EkoMix, EkoFb, EkoTone, RumMix, RumSize }) knobs[(size_t) k]->setAccent (concrete);

    auto box = [this] (juce::ComboBox& b, int k)
    {
        auto* param = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (ValvProcessor::idOf (k)));
        if (param != nullptr) b.addItemList (param->choices, 1);
        boxAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, ValvProcessor::idOf (k), b));
        addAndMakeVisible (b);
    };
    box (fmodeBox, FMode); box (lfoWaveBox, LfoWave); box (lfoDivBox, LfoDiv); box (modeBox, Mode); box (ekoDivBox, EkoDiv);
    modeBox.setTooltip (juce::String::fromUTF8 ("Poly: ackord. Mono: en ton i taget. Bunden: överlappande toner glider utan ny attack, som en 303."));

    syncBtn.setButtonText ("TAKT");
    syncBtn.setClickingTogglesState (true);
    syncBtn.setTooltip (juce::String::fromUTF8 ("LFO:n följer DAW:ens tempo"));
    syncAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, ValvProcessor::idOf (LfoSync), syncBtn);
    addAndMakeVisible (syncBtn);

    auto diceTo = [this] (DiceButton& d, int what, juce::Colour c) { d.setColour (c); d.onClick = [this, what] { proc.dice (what); }; addAndMakeVisible (d); };
    diceTo (diceOsc, ValvProcessor::DiceOsc, sodium);
    diceTo (diceFilter, ValvProcessor::DiceFilter, sodium);
    diceTo (diceEnv, ValvProcessor::DiceEnv, cold);
    diceTo (diceLfo, ValvProcessor::DiceLfo, cold);
    diceTo (diceFx, ValvProcessor::DiceFx, concrete);

    // tangentbord
    keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xffd9d6cf));
    keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, ground);
    keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, line2);
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, sodium);
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, sodium.withAlpha (0.3f));
    keyboard.setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colours::transparentBlack);
    keyboard.setColour (juce::MidiKeyboardComponent::upDownButtonBackgroundColourId, raised);
    keyboard.setColour (juce::MidiKeyboardComponent::upDownButtonArrowColourId, sodium);
    keyboard.setAvailableRange (24, 96);
    keyboard.setLowestVisibleKey (36);
    keyboard.setOctaveForMiddleC (3);   // C3 = 60, som i Bitwig
    keyboard.setWantsKeyboardFocus (false);
    addAndMakeVisible (keyboard);

    addChildComponent (about);

    showGroup (proc.currentGroup());
    setSize (kW, kH);
    timerCallback();   // visa rätt ljud direkt, inte först efter första uppdateringen
    startTimerHz (30);
}

ValvEditor::~ValvEditor()
{
    setLookAndFeel (nullptr);
    list.setModel (nullptr);
}

//==============================================================================
void ValvEditor::refreshPresetBox()
{
    presetBox.clear (juce::dontSendNotification);
    const auto& l = factoryPresets();
    juce::String group;
    for (int i = 0; i < (int) l.size(); ++i)
    {
        if (l[(size_t) i].group != group)
        {
            group = l[(size_t) i].group;
            presetBox.addSectionHeading (group + juce::String::fromUTF8 ("  ·  ") + groupInfo (group));
        }
        presetBox.addItem (l[(size_t) i].name, i + 1);
    }
}

void ValvEditor::step (int delta)
{
    const int count = (int) factoryPresets().size();
    int i = proc.currentPreset.load();
    if (i < 0)
    {
        // efter tärning: börja från gruppens första ljud
        i = 0;
        for (int k = 0; k < count; ++k) if (factoryPresets()[(size_t) k].group == proc.currentGroup()) { i = k; break; }
        proc.loadPreset (i);
        return;
    }
    proc.loadPreset ((i + delta + count) % count);
}

void ValvEditor::showGroup (const juce::String& g)
{
    shownGroup = g;
    rows.clear();
    const auto& l = factoryPresets();
    for (int i = 0; i < (int) l.size(); ++i) if (l[(size_t) i].group == g) rows.add (i);
    for (auto* b : groupBtns) b->setToggleState (b->getButtonText() == g, juce::dontSendNotification);
    list.updateContent();
    list.repaint();
    repaint (vaultR);
}

int ValvEditor::getNumRows() { return rows.size(); }

void ValvEditor::paintListBoxItem (int row, juce::Graphics& g, int width, int height, bool)
{
    using namespace ValvColours;
    if (! juce::isPositiveAndBelow (row, rows.size())) return;
    const int index = rows[row];
    const bool current = index == proc.currentPreset.load();
    auto r = juce::Rectangle<int> (0, 0, width, height).reduced (2, 1);
    if (current)
    {
        g.setColour (sodium.withAlpha (0.9f));
        g.fillRoundedRectangle (r.toFloat(), 3.0f);
    }
    else if (row % 2 == 0)
    {
        g.setColour (raised.withAlpha (0.5f));
        g.fillRoundedRectangle (r.toFloat(), 3.0f);
    }
    g.setColour (current ? ground : muted);
    g.setFont (juce::FontOptions (10.0f));
    g.drawText (juce::String (row + 1).paddedLeft ('0', 2), r.removeFromLeft (30), juce::Justification::centred);
    g.setColour (current ? ground : text);
    g.setFont (juce::FontOptions (13.0f, current ? juce::Font::bold : juce::Font::plain));
    g.drawText (factoryPresets()[(size_t) index].name, r, juce::Justification::centredLeft, true);
}

void ValvEditor::listBoxItemClicked (int row, const juce::MouseEvent&)
{
    if (juce::isPositiveAndBelow (row, rows.size())) proc.loadPreset (rows[row]);
}

//==============================================================================
void ValvEditor::paint (juce::Graphics& g)
{
    using namespace ValvColours;
    g.fillAll (ground);

    // logga
    g.setColour (sodium);
    g.setFont (juce::FontOptions (44.0f, juce::Font::bold).withHorizontalScale (0.85f));
    g.drawText ("VALV", logoArea.withTrimmedBottom (14), juce::Justification::centredLeft);
    g.setColour (muted);
    g.setFont (juce::FontOptions (9.0f));
    g.drawText (juce::String::fromUTF8 ("MASKINHALLEN · PHUNKSHUNZ AUDIO"), logoArea.withTrimmedTop (logoArea.getHeight() - 14), juce::Justification::centredLeft);

    // status till höger
    {
        auto r = topR.withTrimmedLeft (topR.getWidth() - 200);
        g.setColour (muted);
        g.setFont (juce::FontOptions (10.5f));
        const int cur = proc.currentPreset.load();
        const auto& l = factoryPresets();
        const auto line1 = cur >= 0 ? l[(size_t) cur].group + juce::String::fromUTF8 (" · ") + juce::String (cur + 1) + " / " + juce::String ((int) l.size())
                                    : juce::String::fromUTF8 ("Slumpat ljud · ") + proc.currentGroup();
        g.drawText (line1, r.removeFromTop (r.getHeight() / 2), juce::Justification::bottomRight);
        g.drawText (juce::String::fromUTF8 ("Spela med MIDI eller tangenterna nedan"), r, juce::Justification::topRight);
    }

    drawPanel (g, vaultR, "VALVET", juce::String ((int) factoryPresets().size()) + " ljud");
    drawPanel (g, oscR, "OSC", juce::String::fromUTF8 ("två oscillatorer, sub och brus"));
    drawPanel (g, filtR, "FILTER");
    drawPanel (g, spelR, "SPEL");
    drawPanel (g, envR, "KUVERT", juce::String::fromUTF8 ("cyan = filter, orange = volym"));
    drawPanel (g, lfoR, "LFO");
    drawPanel (g, fxR, "EFFEKT");

    // gruppens beskrivning
    g.setColour (muted);
    g.setFont (juce::FontOptions (11.0f));
    g.drawText (groupInfo (shownGroup), vaultR.getX() + 12, vaultR.getY() + 98, vaultR.getWidth() - 24, 16, juce::Justification::centredLeft);

    // nivå och SÄKERHETSVENTIL
    {
        auto r = meterR;
        auto bar = [&] (juce::Rectangle<int> row, const juce::String& name, float v, juce::Colour c)
        {
            g.setColour (muted);
            g.setFont (juce::FontOptions (9.5f));
            g.drawText (name, row.removeFromTop (12), juce::Justification::centredLeft);
            auto b = row.removeFromTop (8).toFloat();
            g.setColour (line);
            g.fillRoundedRectangle (b, 3.0f);
            g.setColour (c);
            g.fillRoundedRectangle (b.withWidth (b.getWidth() * juce::jlimit (0.0f, 1.0f, v)), 3.0f);
        };
        const float levelDb = juce::Decibels::gainToDecibels (shownLevel, -60.0f);
        bar (r.removeFromTop (24), juce::String::fromUTF8 ("NIVÅ"), (levelDb + 60.0f) / 60.0f, cold);
        r.removeFromTop (4);
        bar (r.removeFromTop (24), juce::String::fromUTF8 ("SÄKERHETSVENTIL"), shownValve * 2.0f, sodium);
    }
}

void ValvEditor::layoutKnobs (juce::Rectangle<int> area, std::initializer_list<int> params, int cols, int cellH)
{
    const int cellW = area.getWidth() / cols;
    int i = 0;
    for (int k : params)
    {
        const int c = i % cols, r = i / cols;
        if (k >= 0 && knobs[(size_t) k] != nullptr)
            knobs[(size_t) k]->setBounds (area.getX() + c * cellW, area.getY() + r * cellH, cellW, cellH);
        ++i;
    }
}

void ValvEditor::resized()
{
    about.setBounds (getLocalBounds());

    topR = { 16, 8, kW - 32, 56 };
    logoArea = { 16, 10, 260, 52 };
    prevBtn.setBounds (300, 20, 32, 32);
    presetBox.setBounds (338, 20, 330, 32);
    nextBtn.setBounds (674, 20, 32, 32);
    bigDice.setBounds (718, 14, 44, 44);
    undoBtn.setBounds (774, 20, 80, 32);

    vaultR = { 16, 72, 260, 506 };
    {
        auto g = vaultR.reduced (12).withTrimmedTop (24);
        for (int i = 0; i < groupBtns.size(); ++i)
            groupBtns[i]->setBounds (g.getX() + (i % 3) * (g.getWidth() / 3) + 2, g.getY() + (i / 3) * 30, g.getWidth() / 3 - 4, 26);
        list.setBounds (vaultR.getX() + 8, vaultR.getY() + 120, vaultR.getWidth() - 16, vaultR.getHeight() - 128);
    }

    const int x0 = 288;
    oscR  = { x0, 72, 344, 252 };
    filtR = { oscR.getRight() + 12, 72, 220, 252 };
    spelR = { filtR.getRight() + 12, 72, kW - 16 - (filtR.getRight() + 12), 252 };
    envR  = { x0, 336, 320, 242 };
    lfoR  = { envR.getRight() + 12, 336, 200, 242 };
    fxR   = { lfoR.getRight() + 12, 336, kW - 16 - (lfoR.getRight() + 12), 242 };

    auto diceAt = [] (DiceButton& d, juce::Rectangle<int> panel) { d.setBounds (panel.getX() + 64, panel.getY() + 7, 20, 20); };
    diceAt (diceOsc, oscR); diceAt (diceFilter, filtR); diceAt (diceEnv, envR); diceAt (diceLfo, lfoR); diceAt (diceFx, fxR);
    diceEnv.setBounds (envR.getX() + 80, envR.getY() + 7, 20, 20);
    diceFx.setBounds (fxR.getX() + 76, fxR.getY() + 7, 20, 20);

    layoutKnobs (oscR.reduced (12, 0).withTrimmedTop (34), { WaveA, SkewA, OctA, Sub, Noise, Fold, LevelB, WaveB, SemiB, FineB, Fm, Spread }, 6, 104);

    fmodeBox.setBounds (filtR.getX() + 12, filtR.getY() + 34, filtR.getWidth() - 24, 26);
    layoutKnobs (filtR.reduced (12, 0).withTrimmedTop (66), { Cutoff, Reso, FEnv, FKey, FDrive, Accent }, 3, 92);

    modeBox.setBounds (spelR.getX() + 12, spelR.getY() + 34, spelR.getWidth() - 24, 26);
    layoutKnobs (spelR.reduced (12, 0).withTrimmedTop (66), { Glide, Vol }, 2, 100);
    meterR = { spelR.getX() + 14, spelR.getY() + 176, spelR.getWidth() - 28, 60 };

    layoutKnobs (envR.reduced (12, 0).withTrimmedTop (32), { FA, FD, FS, FR, AA, AD, AS, AR }, 4, 102);

    lfoWaveBox.setBounds (lfoR.getX() + 12, lfoR.getY() + 34, 104, 26);
    syncBtn.setBounds (lfoR.getRight() - 12 - 64, lfoR.getY() + 34, 64, 26);
    layoutKnobs (lfoR.reduced (12, 0).withTrimmedTop (66), { LfoRate, LfoCut, LfoPitch, LfoAmp }, 2, 86);
    {
        auto cell = knobs[(size_t) LfoRate]->getBounds();
        lfoDivBox.setBounds (cell.withSizeKeepingCentre (cell.getWidth() - 8, 26).withY (cell.getY() + 20));
    }

    ekoDivBox.setBounds (fxR.getX() + 12, fxR.getY() + 34, fxR.getWidth() - 24, 26);
    layoutKnobs (fxR.reduced (12, 0).withTrimmedTop (66), { Drive, EkoMix, EkoFb, EkoTone, RumMix, RumSize }, 3, 86);

    keyboard.setBounds (16, 590, kW - 32, kH - 600);
    keyboard.setKeyWidth ((float) (kW - 32 - 30) / 29.0f);  // fyra oktaver syns
    keyboard.setLowestVisibleKey (36);
}

void ValvEditor::mouseDown (const juce::MouseEvent& e)
{
    if (logoArea.contains (e.getPosition()))
    {
        about.setVisible (true);
        about.toFront (false);
    }
}

void ValvEditor::timerCallback()
{
    const int cur = proc.currentPreset.load();
    const int dc = proc.diceCount.load();
    if (cur != lastPreset || dc != lastDice)
    {
        lastPreset = cur; lastDice = dc;
        if (cur >= 0) presetBox.setSelectedId (cur + 1, juce::dontSendNotification);
        else presetBox.setText (juce::String::fromUTF8 ("Slumpat ljud · ") + proc.currentGroup(), juce::dontSendNotification);
        if (proc.currentGroup() != shownGroup) showGroup (proc.currentGroup());
        const int row = rows.indexOf (cur);
        if (row >= 0) list.scrollToEnsureRowIsOnscreen (row);
        list.repaint();
        repaint (topR);
    }

    const bool sync = proc.apvts.getRawParameterValue (ValvProcessor::idOf (LfoSync))->load() > 0.5f;
    knobs[(size_t) LfoRate]->setVisible (! sync);
    lfoDivBox.setVisible (sync);
    undoBtn.setEnabled (proc.canUndo());

    const float lv = proc.level.load(), vr = proc.valveReduction.load();
    shownLevel = lv > shownLevel ? lv : shownLevel * 0.85f;
    shownValve = vr > shownValve ? vr : shownValve * 0.85f;
    repaint (meterR);
}
