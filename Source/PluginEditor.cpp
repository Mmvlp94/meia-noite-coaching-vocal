#include "PluginEditor.h"
#include "Tips.h"

using namespace mn;
using vocal::u8;

namespace
{
    const juce::Colour kGreen (0xff8fc98a);   // afinado
    const juce::Colour kRed   (0xffd9644f);   // longe

    juce::Colour tuneColour (float absCents, float tol)
    {
        if (absCents <= tol) return kGreen;
        if (absCents <= tol * 2.0f) return colours::gold;
        return kRed;
    }
}

//==============================================================================
void PitchGraph::paint (juce::Graphics& g)
{
    using namespace colours;
    auto r = getLocalBounds().toFloat();
    const float labelW = 52.0f;
    auto plot = r.withTrimmedLeft (labelW);
    const float tol = proc.getTolerance();

    // acompanha a voz suavemente
    const float cur = proc.currentMidi.load();
    if (cur > 0) centre += (cur - centre) * 0.12f;
    const float span = 14.0f;
    const float lo = centre - span * 0.5f;
    auto yFor = [&] (float midi) { return plot.getBottom() - (midi - lo) / span * plot.getHeight(); };

    // faixas de nota
    for (int n = (int) std::floor (lo) - 1; n <= (int) std::ceil (lo + span) + 1; ++n)
    {
        const float yTop = yFor ((float) n + 0.5f), yBot = yFor ((float) n - 0.5f);
        auto band = juce::Rectangle<float> (plot.getX(), yTop, plot.getWidth(), yBot - yTop).getIntersection (plot);
        if (band.isEmpty()) continue;
        const bool ok = vocal::inScale (n, key);
        g.setColour (ok ? cream.withAlpha (0.035f) : dark.darker (0.35f).withAlpha (0.8f));
        g.fillRect (band);
        g.setColour (cream.withAlpha (0.06f));
        g.drawHorizontalLine ((int) yTop, plot.getX(), plot.getRight());

        const float yc = yFor ((float) n);
        if (yc > r.getY() + 6 && yc < r.getBottom() - 6)
        {
            g.setColour (ok ? cream.withAlpha (n % 12 == 0 ? 0.75f : 0.5f) : cream.withAlpha (0.18f));
            g.setFont (ok ? bodySemi (11.0f) : body (11.0f));
            g.drawText (vocal::noteName (n), juce::Rectangle<float> (r.getX(), yc - 8, labelW - 8, 16), juce::Justification::centredRight);
        }
    }

    // linha de pitch (ultimos ~6 s)
    const int N = 560;
    const int head = proc.historyPos.load();
    const float dx = plot.getWidth() / (float) (N - 1);
    float px = 0, py = 0, pm = -1;
    for (int i = 0; i < N; ++i)
    {
        const int idx = (head - N + i + CoachingProcessor::historySize * 4) % CoachingProcessor::historySize;
        const float m = proc.history[(size_t) idx].load();
        const float x = plot.getX() + i * dx;
        if (m > 0)
        {
            const float y = yFor (m);
            if (pm > 0 && std::abs (m - pm) < 1.5f && y > plot.getY() - 20 && y < plot.getBottom() + 20)
            {
                const float c = std::abs (m - std::round (m)) * 100.0f;
                g.setColour (tuneColour (c, tol));
                g.drawLine (px, py, x, y, 2.6f);
            }
            px = x; py = y;
        }
        pm = m;
    }

    // "agora"
    g.setColour (gold.withAlpha (0.35f));
    g.fillRect (juce::Rectangle<float> (plot.getRight() - 1.5f, plot.getY(), 1.5f, plot.getHeight()));
    if (cur > 0)
    {
        const float y = yFor (cur);
        const float c = std::abs (cur - std::round (cur)) * 100.0f;
        g.setColour (tuneColour (c, tol));
        g.fillEllipse (plot.getRight() - 6.0f, y - 5.0f, 10.0f, 10.0f);
    }
}

//==============================================================================
CoachingEditor::CoachingEditor (CoachingProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);

    tabReport.setButtonText (u8 ("RELAT\xc3\x93RIO"));
    tipStudio.setButtonText (u8 ("EST\xc3\x9a" "DIO"));
    copyButton.setButtonText (u8 ("COPIAR RELAT\xc3\x93RIO"));

    for (auto* b : { &tabLive, &tabReport, &tabTips }) addAndMakeVisible (b);
    tabLive.onClick   = [this] { setTab (0); };
    tabReport.onClick = [this] { setTab (1); };
    tabTips.onClick   = [this] { setTab (2); };

    // ao vivo
    addChildComponent (graph);
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (proc.params.getParameter ("key")))
        keyBox.addItemList (choice->choices, 1);
    addChildComponent (keyBox);
    keyAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.params, "key", keyBox);
    setupKnob (tolerance);
    addChildComponent (tolerance);
    tolAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.params, "tolerance", tolerance);
    tolerance.setDoubleClickReturnValue (true, 20.0);

    // relatorio
    resetButton.onClick = [this]
    {
        proc.resetStats();
        stats = proc.copyStats();
        toast = u8 ("Relat\xc3\xb3rio zerado. Pronto para o pr\xc3\xb3ximo take.");
        toastTime = juce::Time::getMillisecondCounter();
        repaint();
    };
    copyButton.onClick = [this]
    {
        juce::SystemClipboard::copyTextToClipboard (vocal::reportText (proc.copyStats(), proc.getActiveKey(), proc.getTolerance()));
        toast = u8 ("Relat\xc3\xb3rio copiado. \xc3\x89 s\xc3\xb3 colar no WhatsApp do cantor.");
        toastTime = juce::Time::getMillisecondCounter();
        repaint();
    };
    addChildComponent (resetButton);
    addChildComponent (copyButton);

    // dicas
    for (auto* b : { &tipWarm, &tipGeneral, &tipStudio }) addChildComponent (b);
    tipWarm.onClick    = [this] { setTipsPage (0); };
    tipGeneral.onClick = [this] { setTipsPage (1); };
    tipStudio.onClick  = [this] { setTipsPage (2); };
    tipsText.setMultiLine (true, true);
    tipsText.setReadOnly (true);
    tipsText.setCaretVisible (false);
    tipsText.setScrollbarsShown (true);
    tipsText.setFont (body (15.0f));
    tipsText.setIndents (22, 18);
    tipsText.setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    tipsText.setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
    addChildComponent (tipsText);
    setTipsPage (0);

    setSize (940, 640);
    setTab (0);
    startTimerHz (30);
}

CoachingEditor::~CoachingEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void CoachingEditor::setTab (int t)
{
    tab = t;
    tabLive.setToggleState (t == 0, juce::dontSendNotification);
    tabReport.setToggleState (t == 1, juce::dontSendNotification);
    tabTips.setToggleState (t == 2, juce::dontSendNotification);

    for (juce::Component* c : { (juce::Component*) &graph, (juce::Component*) &keyBox, (juce::Component*) &tolerance })
        c->setVisible (t == 0);
    for (auto* c : { &resetButton, &copyButton }) c->setVisible (t == 1);
    for (juce::Component* c : { (juce::Component*) &tipWarm, (juce::Component*) &tipGeneral, (juce::Component*) &tipStudio, (juce::Component*) &tipsText })
        c->setVisible (t == 2);

    if (t == 1) { stats = proc.copyStats(); activeKey = proc.getActiveKey(); }
    repaint();
}

void CoachingEditor::setTipsPage (int p)
{
    tipWarm.setToggleState (p == 0, juce::dontSendNotification);
    tipGeneral.setToggleState (p == 1, juce::dontSendNotification);
    tipStudio.setToggleState (p == 2, juce::dontSendNotification);
    // titulos em dourado/negrito, texto em creme
    const auto text = p == 0 ? tips::warmup() : p == 1 ? tips::general() : tips::studio();
    tipsText.clear();
    juce::StringArray lines;
    lines.addLines (text);
    for (int i = 0; i < lines.size(); ++i)
    {
        const auto& line = lines[i];
        const bool isTitle = (i == 0);
        const bool isStep = line.isNotEmpty() && juce::CharacterFunctions::isDigit (line[0]) && line.indexOf (". ") > 0 && line.indexOf (". ") < 3;
        if (isTitle)      { tipsText.setFont (title (24.0f)); tipsText.setColour (juce::TextEditor::textColourId, colours::gold); }
        else if (isStep)  { tipsText.setFont (bodySemi (15.5f)); tipsText.setColour (juce::TextEditor::textColourId, colours::gold); }
        else              { tipsText.setFont (body (15.0f)); tipsText.setColour (juce::TextEditor::textColourId, colours::cream.withAlpha (0.9f)); }
        tipsText.insertTextAtCaret (line + (i < lines.size() - 1 ? "\n" : ""));
    }
    tipsText.moveCaretToTop (false);
}

void CoachingEditor::timerCallback()
{
    static int tick = 0;
    ++tick;

    if (tick % 15 == 0)
    {
        const int det = proc.getDetectedKey();
        if (det != detectedKey)
        {
            detectedKey = det;
            keyBox.changeItemText (1, det >= 0 ? "Auto (" + vocal::keyName (det) + ")" : u8 ("Auto (cante para detectar)"));
            if (keyBox.getSelectedId() == 1) keyBox.setSelectedId (1, juce::dontSendNotification), keyBox.repaint();
        }
        activeKey = proc.getActiveKey();
        graph.setKey (activeKey);
    }

    if (tab == 0)
    {
        graph.repaint();
        repaint (notePanel);
        repaint (statusArea);
    }
    else if (tab == 1 && tick % 6 == 0)
    {
        stats = proc.copyStats();
        activeKey = proc.getActiveKey();
        repaint (reportArea);
    }

    if (toast.isNotEmpty() && juce::Time::getMillisecondCounter() - toastTime > 4000)
    {
        toast.clear();
        repaint();
    }
}

void CoachingEditor::card (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& caption)
{
    drawPanel (g, r.toFloat());
    drawCaption (g, r.reduced (18, 12).removeFromTop (16), caption, juce::Justification::centredLeft);
}

void CoachingEditor::paintLive (juce::Graphics& g)
{
    using namespace colours;
    drawPanel (g, notePanel.toFloat());
    drawPanel (g, graphPanel.toFloat());

    const float midi = proc.currentMidi.load();
    const float tol = proc.getTolerance();
    auto r = notePanel.reduced (22, 18);
    drawCaption (g, r.removeFromTop (16), "NOTA", juce::Justification::centredLeft);

    if (midi > 0)
    {
        const int n = (int) std::lround (midi);
        const float cents = (midi - (float) n) * 100.0f;
        const auto col = tuneColour (std::abs (cents), tol);

        auto big = r.removeFromTop (150);
        const auto name = vocal::pcName (n).toUpperCase();
        const auto octave = juce::String (n / 12 - 1);
        const auto bigFont = title (128.0f), octFont = title (34.0f);
        const float nameW = juce::GlyphArrangement::getStringWidth (bigFont, name);
        const float octW = juce::GlyphArrangement::getStringWidth (octFont, octave);
        const float x0 = (float) big.getCentreX() - (nameW + 6.0f + octW) * 0.5f;
        g.setColour (col);
        g.setFont (bigFont);
        g.drawText (name, juce::Rectangle<float> (x0, (float) big.getY(), nameW + 4.0f, (float) big.getHeight()), juce::Justification::centredLeft);
        g.setColour (cream.withAlpha (0.6f));
        g.setFont (octFont);
        g.drawText (octave, juce::Rectangle<float> (x0 + nameW + 6.0f, (float) big.getY() + 28.0f, octW + 4.0f, 40.0f), juce::Justification::centredLeft);

        g.setColour (cream);
        g.setFont (bodySemi (20.0f));
        g.drawText ((cents >= 0 ? "+" : "") + juce::String (juce::roundToInt (cents)) + " cents", r.removeFromTop (28), juce::Justification::centred);

        const juce::String state = std::abs (cents) <= tol ? "AFINADO" : (cents < 0 ? "SUBA UM POUCO" : u8 ("DES\xc3\x87" "A UM POUCO"));
        g.setColour (col);
        g.setFont (bodySemi (13.0f).withExtraKerningFactor (0.15f));
        g.drawText (state, r.removeFromTop (22), juce::Justification::centred);

        if (! vocal::inScale (n, activeKey))
        {
            g.setColour (kRed.withAlpha (0.9f));
            g.setFont (bodySemi (11.0f).withExtraKerningFactor (0.15f));
            g.drawText ("FORA DO TOM", r.removeFromTop (18), juce::Justification::centred);
        }
        else r.removeFromTop (18);

        // medidor de cents (-50 a +50)
        r.removeFromTop (10);
        auto meter = r.removeFromTop (34).toFloat();
        auto bar = meter.withSizeKeepingCentre (meter.getWidth(), 8.0f);
        g.setColour (track);
        g.fillRoundedRectangle (bar, 4.0f);
        const float zoneW = bar.getWidth() * (tol / 100.0f);
        g.setColour (kGreen.withAlpha (0.35f));
        g.fillRoundedRectangle (bar.withSizeKeepingCentre (zoneW * 2.0f, 8.0f), 4.0f);
        g.setColour (cream.withAlpha (0.5f));
        g.fillRect (bar.getCentreX() - 0.5f, meter.getY() + 4, 1.0f, meter.getHeight() - 8);
        const float x = bar.getCentreX() + juce::jlimit (-50.0f, 50.0f, cents) / 50.0f * bar.getWidth() * 0.5f;
        g.setColour (col.withAlpha (0.25f));
        g.fillEllipse (x - 11, bar.getCentreY() - 11, 22, 22);
        g.setColour (col);
        g.fillEllipse (x - 7, bar.getCentreY() - 7, 14, 14);
        g.setColour (cream.withAlpha (0.4f));
        g.setFont (body (10.0f));
        auto lab = r.removeFromTop (14);
        g.drawText ("-50", lab, juce::Justification::centredLeft);
        g.drawText ("+50", lab, juce::Justification::centredRight);
    }
    else
    {
        g.setColour (cream.withAlpha (0.25f));
        g.setFont (title (110.0f));
        g.drawText ("--", r.removeFromTop (150), juce::Justification::centred);
        g.setColour (cream.withAlpha (0.45f));
        g.setFont (body (14.0f));
        g.drawFittedText ("Cante para ver a nota", r.removeFromTop (60), juce::Justification::centred, 2);
    }

    // estado do relatorio
    const bool rec = proc.recording.load();
    g.setColour (rec ? kRed : cream.withAlpha (0.3f));
    g.fillEllipse ((float) statusArea.getX(), (float) statusArea.getCentreY() - 4.0f, 8.0f, 8.0f);
    drawCaption (g, statusArea.withTrimmedLeft (16),
                 rec ? u8 ("CONTANDO NO RELAT\xc3\x93RIO") : u8 ("RELAT\xc3\x93RIO PAUSADO (D\xc3\x8a PLAY NA DAW)"),
                 juce::Justification::centredLeft);

    drawCaption (g, keyCap, "TOM DA ESCALA", juce::Justification::centredLeft);
    drawCaption (g, tolCap, u8 ("TOLER\xc3\x82NCIA"));
}

void CoachingEditor::paintReport (juce::Graphics& g)
{
    using namespace colours;
    auto area = reportArea;
    const float tol = proc.getTolerance();
    const bool enough = stats.getVoicedSeconds() >= 3.0;

    auto top = area.removeFromTop (130);
    const int cw = (top.getWidth() - 32) / 3;
    auto c1 = top.removeFromLeft (cw); top.removeFromLeft (16);
    auto c2 = top.removeFromLeft (cw); top.removeFromLeft (16);
    auto c3 = top;

    card (g, c1, u8 ("AFINA\xc3\x87\xc3\x83O"));
    {
        auto r = c1.reduced (18, 12).withTrimmedTop (18);
        const float pct = stats.inTunePercent();
        g.setColour (enough ? tuneColour (pct >= 80 ? 0.0f : pct >= 60 ? tol * 1.5f : tol * 3.0f, tol) : cream.withAlpha (0.3f));
        g.setFont (title (58.0f));
        g.drawText (enough ? juce::String (juce::roundToInt (pct)) + "%" : "--", r.removeFromTop (62), juce::Justification::centredLeft);
        g.setColour (cream.withAlpha (0.55f));
        g.setFont (body (12.0f));
        g.drawText (u8 ("do tempo dentro de \xc2\xb1") + juce::String (juce::roundToInt (tol)) + " cents", r, juce::Justification::topLeft);
    }

    card (g, c2, "TOM");
    {
        auto r = c2.reduced (18, 12).withTrimmedTop (22);
        const bool manual = (int) proc.params.getRawParameterValue ("key")->load() > 0;
        g.setColour (gold);
        g.setFont (title (36.0f));
        g.drawText (activeKey >= 0 ? vocal::keyName (activeKey).toUpperCase() : "--", r.removeFromTop (48), juce::Justification::centredLeft);
        g.setColour (cream.withAlpha (0.55f));
        g.setFont (body (12.0f));
        g.drawText (manual ? "escolhido manualmente" : u8 ("detectado pelas notas cantadas"), r, juce::Justification::topLeft);
    }

    card (g, c3, u8 ("EXTENS\xc3\x83O"));
    {
        auto r = c3.reduced (18, 12).withTrimmedTop (22);
        const int lo = stats.lowestNote(), hi = stats.highestNote();
        g.setColour (cream);
        g.setFont (title (36.0f));
        g.drawText (lo >= 0 ? vocal::noteName (lo) + u8 (" \xe2\x80\x93 ") + vocal::noteName (hi) : "--", r.removeFromTop (48), juce::Justification::centredLeft);
        g.setColour (cream.withAlpha (0.55f));
        g.setFont (body (12.0f));
        if (lo >= 0)
            g.drawText ("conforto: " + vocal::noteName (stats.percentileNote (0.1f)) + u8 (" \xe2\x80\x93 ") + vocal::noteName (stats.percentileNote (0.9f)), r, juce::Justification::topLeft);
    }

    area.removeFromTop (16);
    auto tend = area.removeFromTop (70);
    card (g, tend, u8 ("TEND\xc3\x8aNCIA"));
    g.setColour (cream);
    g.setFont (body (15.0f));
    g.drawFittedText (vocal::tendencyText (stats), tend.reduced (18, 12).withTrimmedTop (20), juce::Justification::centredLeft, 2);

    area.removeFromTop (16);
    auto bottom = area;
    auto listCard = bottom.removeFromLeft ((int) (bottom.getWidth() * 0.55f));
    bottom.removeFromLeft (16);
    auto sugCard = bottom;

    card (g, listCard, "NOTAS PARA TREINAR");
    {
        auto r = listCard.reduced (18, 12).withTrimmedTop (24);
        auto w = stats.getWorst();
        std::sort (w.begin(), w.end(), [] (const vocal::Moment& a, const vocal::Moment& b) { return std::abs (a.cents) > std::abs (b.cents); });
        int rows = 0;
        for (auto& m : w)
        {
            if (m.note < 0 || std::abs (m.cents) <= tol) continue;
            auto row = r.removeFromTop (30);
            auto chip = row.removeFromLeft (64).toFloat().withSizeKeepingCentre (58, 22);
            g.setColour (gold.withAlpha (0.16f));
            g.fillRoundedRectangle (chip, 11.0f);
            g.setColour (gold);
            g.setFont (bodySemi (12.0f));
            g.drawText (vocal::formatTime (m.time), chip, juce::Justification::centred);
            row.removeFromLeft (10);
            g.setColour (cream);
            g.setFont (bodySemi (15.0f));
            g.drawText (vocal::noteName (m.note), row.removeFromLeft (80), juce::Justification::centredLeft);
            g.setColour (tuneColour (std::abs (m.cents), tol));
            g.drawText ((m.cents > 0 ? "+" : "") + juce::String (juce::roundToInt (m.cents)) + " cents  " + (m.cents < 0 ? "(baixo)" : "(alto)"),
                        row, juce::Justification::centredLeft);
            ++rows;
        }
        if (rows == 0)
        {
            g.setColour (cream.withAlpha (0.5f));
            g.setFont (body (14.0f));
            g.drawFittedText (enough ? u8 ("Nenhuma nota muito desafinada neste take. Mandou bem!")
                                     : u8 ("D\xc3\xaa play na DAW e cante: as notas aparecem aqui com o tempo da m\xc3\xbasica."),
                              r.withHeight (60), juce::Justification::centredLeft, 3);
        }
    }

    card (g, sugCard, u8 ("SUGEST\xc3\x83O"));
    {
        auto r = sugCard.reduced (18, 12).withTrimmedTop (24);
        r.removeFromBottom (52);
        g.setColour (cream);
        g.setFont (body (14.5f));
        g.drawFittedText (vocal::suggestionText (stats), r, juce::Justification::topLeft, 6);
    }

    if (toast.isNotEmpty())
    {
        g.setColour (gold);
        g.setFont (body (13.0f));
        g.drawText (toast, getLocalBounds().removeFromBottom (24).reduced (28, 0), juce::Justification::centredLeft);
    }
}

void CoachingEditor::paint (juce::Graphics& g)
{
    drawBackground (g, getLocalBounds());
    drawHeader (g, getLocalBounds().removeFromTop (78), "COACHING VOCAL", "");

    if (tab == 0) paintLive (g);
    else if (tab == 1) paintReport (g);
    else
    {
        auto r = tipsText.getBounds().expanded (2);
        drawPanel (g, r.toFloat());
    }
}

void CoachingEditor::resized()
{
    // abas no cabecalho, a direita
    auto tabs = juce::Rectangle<int> (getWidth() - 28 - 420, 32, 420, 34);
    for (auto* b : { &tabLive, &tabReport, &tabTips })
    {
        b->setBounds (tabs.removeFromLeft (132));
        tabs.removeFromLeft (12);
    }

    auto area = getLocalBounds().withTrimmedTop (104).withTrimmedBottom (28).reduced (28, 0);

    // ao vivo
    {
        auto a = area;
        notePanel = a.removeFromLeft (300);
        a.removeFromLeft (16);
        graphPanel = a;
        auto np = notePanel.reduced (22, 18);
        auto ctrl = np.removeFromBottom (120);
        statusArea = np.removeFromBottom (20);
        auto keyCol = ctrl.removeFromLeft (150);
        keyCap = keyCol.removeFromTop (18).withTrimmedTop (2);
        keyBox.setBounds (keyCol.removeFromTop (32));
        ctrl.removeFromLeft (8);
        tolCap = ctrl.removeFromBottom (16);
        tolerance.setBounds (ctrl.withSizeKeepingCentre (90, 90));
        graph.setBounds (graphPanel.reduced (14, 14));
    }

    // relatorio
    {
        reportArea = area;
        auto btns = area.removeFromBottom (40).withTrimmedRight (18).translated (0, -14);
        copyButton.setBounds (btns.removeFromRight (190));
        btns.removeFromRight (10);
        resetButton.setBounds (btns.removeFromRight (130));
    }

    // dicas
    {
        auto a = area;
        auto sub = a.removeFromTop (34);
        for (auto* b : { &tipWarm, &tipGeneral, &tipStudio })
        {
            b->setBounds (sub.removeFromLeft (150));
            sub.removeFromLeft (10);
        }
        a.removeFromTop (14);
        tipsText.setBounds (a);
    }
}
