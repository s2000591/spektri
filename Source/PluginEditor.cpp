#include "PluginEditor.h"

using namespace juce;

namespace
{
// Buchla-paneelin henkeen: tumma pohja, kerman värinen teksti, osioilla omat värit
const Colour bg (0xff17181b), panel (0xff222428), edge (0xff383b42), ink (0xffece6d6), dim (0xff8c877c);
const Colour cBlue (0xff4fa3d9), cRed (0xffe0533d), cYel (0xfff0c23b), cGreen (0xff6dbf67), cOrange (0xffe8893a), cViolet (0xffb07fd9);
}

// ---------------------------------------------------------------------------
SpektriLook::SpektriLook()
{
    setColour (Slider::textBoxTextColourId, ink);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (Label::textColourId, ink);
    setColour (ComboBox::backgroundColourId, panel);
    setColour (ComboBox::outlineColourId, edge);
    setColour (ComboBox::textColourId, ink);
    setColour (ComboBox::arrowColourId, cOrange);
    setColour (PopupMenu::backgroundColourId, panel);
    setColour (PopupMenu::textColourId, ink);
    setColour (PopupMenu::highlightedBackgroundColourId, cOrange.withAlpha (0.25f));
    setColour (PopupMenu::highlightedTextColourId, ink);
    setColour (TooltipWindow::backgroundColourId, panel.brighter (0.1f));
    setColour (TooltipWindow::textColourId, ink);
}

void SpektriLook::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider& s)
{
    const auto b = Rectangle<int> (x, y, w, h).toFloat().reduced (4.0f);
    const float r = jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float ang = start + pos * (end - start);
    const Colour acc = s.findColour (Slider::rotarySliderFillColourId);

    Path track;
    track.addCentredArc (c.x, c.y, r - 2, r - 2, 0.0f, start, end, true);
    g.setColour (edge);
    g.strokePath (track, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));

    Path val;
    const bool bipolar = s.getMinimum() < 0 && s.getMaximum() > 0;
    const float from = bipolar ? (float) (start + (end - start) * s.valueToProportionOfLength (0.0)) : start;
    val.addCentredArc (c.x, c.y, r - 2, r - 2, 0.0f, jmin (from, ang), jmax (from, ang), true);
    g.setColour (acc);
    g.strokePath (val, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));

    const float kr = r - 7.0f;
    g.setColour (Colour (0xff2e3036));
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
    g.setColour (ink);
    const Point<float> tip (c.x + (kr - 3) * std::sin (ang), c.y - (kr - 3) * std::cos (ang));
    g.drawLine ({ c.getPointOnCircumference (kr * 0.25f, ang), tip }, 2.0f);
}

void SpektriLook::drawGroupComponentOutline (Graphics& g, int w, int h, const String& text, const Justification&, GroupComponent& gc)
{
    const Colour acc = gc.findColour (GroupComponent::textColourId);
    auto b = Rectangle<int> (0, 0, w, h).toFloat().reduced (1.0f).withTrimmedTop (8);
    g.setColour (panel);
    g.fillRoundedRectangle (b, 6.0f);
    g.setColour (acc.withAlpha (0.55f));
    g.fillRect (b.getX() + 6, b.getY(), b.getWidth() - 12, 2.0f); // värijuova kuin Buchlan paneelissa
    g.setColour (edge);
    g.drawRoundedRectangle (b, 6.0f, 1.0f);
    g.setFont (FontOptions (12.0f, Font::bold));
    const int tw = GlyphArrangement::getStringWidthInt (g.getCurrentFont(), text) + 12;
    g.setColour (bg);
    g.fillRect (10, 0, tw, 16);
    g.setColour (acc);
    g.drawText (text, 16, 0, tw, 16, Justification::centredLeft);
}

void SpektriLook::drawToggleButton (Graphics& g, ToggleButton& b, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (2.0f);
    const bool on = b.getToggleState();
    const Colour acc = b.findColour (ToggleButton::tickColourId);
    g.setColour (on ? acc.withAlpha (0.85f) : panel.brighter (over ? 0.15f : 0.05f));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (on ? acc : edge);
    g.drawRoundedRectangle (r, 5.0f, 1.0f);
    g.setColour (on ? Colours::black : ink);
    g.setFont (FontOptions (13.0f, Font::bold));
    g.drawText (b.getButtonText(), r, Justification::centred);
}

// ---------------------------------------------------------------------------
SpektriEditor::Knob& SpektriEditor::knob (const char* pid, const String& name, const String& tip)
{
    auto k = std::make_unique<Knob>();
    k->slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    k->slider.setTextBoxStyle (Slider::TextBoxBelow, false, 80, 18);
    k->slider.setTooltip (tip);
    k->label.setText (name, dontSendNotification);
    k->label.setJustificationType (Justification::centred);
    k->label.setFont (FontOptions (13.0f));
    k->att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, pid, k->slider);
    addAndMakeVisible (k->slider);
    addAndMakeVisible (k->label);
    byId[pid] = &k->slider;
    knobs.push_back (std::move (k));
    return *knobs.back();
}

SpektriEditor::Toggle& SpektriEditor::toggle (const char* pid, const String& name, const String& tip)
{
    auto t = std::make_unique<Toggle>();
    t->button.setButtonText (name);
    t->button.setTooltip (tip);
    t->att = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, pid, t->button);
    addAndMakeVisible (t->button);
    byId[pid] = &t->button;
    toggles.push_back (std::move (t));
    return *toggles.back();
}

SpektriEditor::SpektriEditor (SpektriProcessor& p) : AudioProcessorEditor (p), proc (p), modeView (p)
{
    setLookAndFeel (&look);
    using namespace sp;
    struct G { GroupComponent* g; const char* text; Colour c; };
    for (auto [gr, text, col] : { G { &gHit, "OSASÄVELET", cBlue }, G { &gRes, "MUOTO", cViolet },
                                  G { &gDecay, "AIKA", cGreen }, G { &gOut, "ULOS", cOrange } })
    {
        gr->setText (u8 (text));
        gr->setColour (GroupComponent::textColourId, col);
        addAndMakeVisible (*gr);
    }

    title.setText ("SPEKTRI", dontSendNotification);
    title.setFont (FontOptions (26.0f, Font::bold));
    title.setColour (Label::textColourId, cViolet);
    addAndMakeVisible (title);
    hint.setText (u8 ("Additiivinen syntikka: 64 osasäveltä, vokaalit, liikkuva kampa · v" SP_VERSION), dontSendNotification);
    hint.setFont (FontOptions (12.0f));
    hint.setColour (Label::textColourId, dim);
    addAndMakeVisible (hint);

    for (int i = 0; i < proc.getNumPrograms(); ++i) presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setTextWhenNothingSelected ("Presetit");
    presetBox.onChange = [this] { if (const int i = presetBox.getSelectedId(); i > 0) proc.setCurrentProgram (i - 1); };
    addAndMakeVisible (presetBox);
    addAndMakeVisible (modeView);

    knob (id::partials, u8 ("Osasäveliä"), u8 ("Osasävelten määrä. Vähemmän = pehmeämpi ja kevyempi suorittimelle."));
    knob (id::stretch, "Venytys", u8 ("Venyttää (+) tai puristaa (−) osasävelten välejä: kellomainen, metallinen."));
    knob (id::shift, "Siirto", u8 ("Siirtää kaikkia osasäveliä yhtä monta hertsiä: harmoninen ääni muuttuu epäharmoniseksi (taajuussiirtimen tapaan)."));
    knob (id::bright, "Kirkkaus", u8 ("Osasävelten kaltevuus: − tumma (sini), 0 saha, + kirkas."));
    knob (id::evenOdd, "Parilliset", u8 ("− = vain parittomat (kantti, klarinetti, urut), + = vain parilliset (ontto, oktaavimainen). Perusosasävel säilyy aina."));
    knob (id::spread, "Hajonta", u8 ("Osasävelet hieman epävireessä toisiinsa nähden: elävä, kuoromainen."));
    knob (id::vowel, "Vokaali", u8 ("Formanttien vokaali A → E → I → O → U (liukuu)."));
    knob (id::formant, "Formantti", u8 ("Kuinka paljon vokaalin formantit muotoilevat spektriä."));
    knob (id::combDensity, "Tiheys", u8 ("Kammanpiikkejä oktaavia kohden."));
    knob (id::combDepth, "Kampa", u8 ("Kampa kuoppaa spektriä logaritmisella taajuusakselilla, phaserin tapaan mutta osasävel kerrallaan."));
    knob (id::combRate, "Liike", u8 ("Kampa liikkuu ylös (+) tai alas (−) spektrissä. 0 = paikallaan."));
    knob (id::shimmer, "Kimallus", u8 ("Jokainen osasävel välkehtii omaan tahtiinsa."));
    knob (id::attack, "Attack", "");
    knob (id::decay, "Decay", "");
    knob (id::sustain, "Sustain", "");
    knob (id::release, "Release", "");
    knob (id::fade, u8 ("Häivytys"), u8 ("Ylemmät osasävelet sammuvat nopeammin kuin alemmat, kuin kielessä tai kellossa."));
    knob (id::specEnv, "Spektriverho", u8 ("Ääni tummuu verhon laskiessa: kirkas isku, pehmeä häntä."));
    knob (id::tune, "Viritys", u8 ("Puolisävelinä."));
    knob (id::width, "Leveys", u8 ("Parittomat ja parilliset osasävelet eri puolille stereokuvaa."));
    knob (id::spring, "Jousi", u8 ("Jousikaiku (kirjaston kfx::Spring)."));
    toggle (id::mono, "Mono", u8 ("Yksi ääni, liuku ja legato."));
    knob (id::glide, "Liuku", u8 ("Portamento (mono-tilassa)."));
    knob (id::volume, "Voimakkuus", "");

    auto colourOf = [] (Component& c, Colour col) { c.setColour (Slider::rotarySliderFillColourId, col); c.setColour (ToggleButton::tickColourId, col); };
    for (const char* pid : { id::partials, id::stretch, id::shift, id::bright, id::evenOdd, id::spread }) colourOf (*byId[pid], cBlue);
    for (const char* pid : { id::vowel, id::formant, id::combDensity, id::combDepth, id::combRate, id::shimmer }) colourOf (*byId[pid], cViolet);
    for (const char* pid : { id::attack, id::decay, id::sustain, id::release, id::fade, id::specEnv }) colourOf (*byId[pid], cGreen);
    for (const char* pid : { id::tune, id::width, id::spring, id::mono, id::glide, id::volume }) colourOf (*byId[pid], cOrange);

    setSize (1120, 560);
}

SpektriEditor::~SpektriEditor() { setLookAndFeel (nullptr); }

void SpektriEditor::paint (Graphics& g) { g.fillAll (bg); }

void SpektriEditor::placeRow (Rectangle<int> area, std::initializer_list<Component*> items)
{
    const int n = (int) items.size();
    const int w = area.getWidth() / jmax (1, n);
    int i = 0;
    for (auto* c : items)
    {
        auto cell = Rectangle<int> (area.getX() + i * w, area.getY(), w, area.getHeight());
        if (auto* s = dynamic_cast<Slider*> (c))
        {
            for (auto& k : knobs)
                if (&k->slider == s)
                    k->label.setBounds (cell.removeFromTop (18));
            s->setBounds (cell.reduced (4, 0));
        }
        else
            c->setBounds (cell.withSizeKeepingCentre (jmin (cell.getWidth() - 8, 90), 30));
        ++i;
    }
}

void SpektriEditor::resized()
{
    using namespace sp;
    auto b = getLocalBounds().reduced (12);
    auto top = b.removeFromTop (40);
    title.setBounds (top.removeFromLeft (170));
    presetBox.setBounds (top.removeFromRight (240).reduced (0, 5));
    hint.setBounds (top);
    b.removeFromTop (6);

    auto inner = [] (GroupComponent& g, Rectangle<int> r) { g.setBounds (r); return r.reduced (10, 0).withTrimmedTop (22).withTrimmedBottom (8); };
    auto K = [this] (const char* pid) { return byId[pid]; };
    const int rowH = 156, kh = 108;

    auto row1 = b.removeFromTop (rowH);
    {
        auto r = inner (gHit, row1.removeFromLeft (600));
        placeRow (r.withHeight (kh), { K (id::partials), K (id::stretch), K (id::shift), K (id::bright), K (id::evenOdd), K (id::spread) });
        row1.removeFromLeft (10);
        modeView.setBounds (row1.withTrimmedTop (8));
    }
    b.removeFromTop (10);
    auto row2 = b.removeFromTop (rowH);
    {
        auto r = inner (gRes, row2);
        placeRow (r.withHeight (kh), { K (id::vowel), K (id::formant), K (id::combDepth), K (id::combDensity), K (id::combRate), K (id::shimmer) });
    }
    b.removeFromTop (10);
    auto row3 = b;
    {
        auto r = inner (gDecay, row3.removeFromLeft (600));
        placeRow (r.withHeight (kh), { K (id::attack), K (id::decay), K (id::sustain), K (id::release), K (id::fade), K (id::specEnv) });
        row3.removeFromLeft (10);
        r = inner (gOut, row3);
        placeRow (r.withHeight (kh), { K (id::tune), K (id::width), K (id::spring), K (id::mono), K (id::glide), K (id::volume) });
    }
}

// ---------------------------------------------------------------------------
// Spektrinäyttö: osasävelet logaritmisella taajuusakselilla, kampa liikkuu reaaliajassa
ModeView::ModeView (SpektriProcessor& p) : proc (p) { startTimerHz (30); }

void ModeView::timerCallback()
{
    last = proc.engineParams();
    phase += last.combRate / 30.0;
    phase -= std::floor (phase);
    repaint();
}

void ModeView::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (panel);
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (edge);
    g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);
    g.setColour (dim);
    g.setFont (FontOptions (11.0f));
    g.drawText (sp::u8 ("SPEKTRI  ·  C3"), r.reduced (10, 6).removeFromTop (14), Justification::left);
    auto plot = r.reduced (14, 10).withTrimmedTop (16);
    const double maxOct = 6.5;
    for (int o = 0; o <= 6; ++o)
    {
        const float x = plot.getX() + plot.getWidth() * (float) (o / maxOct);
        g.setColour (edge.withAlpha (0.6f));
        g.drawVerticalLine ((int) x, plot.getY(), plot.getBottom());
        g.setColour (dim.withAlpha (0.7f));
        g.drawText (String (1 << o) + sp::u8 ("×"), Rectangle<float> (x + 2, plot.getBottom() - 12, 30, 12), Justification::left);
    }
    double ratio[sp::kPartials], amp[sp::kPartials];
    const int n = sp::Engine::previewSpectrum (last, ratio, amp, phase);
    double maxA = 1e-9;
    for (int k = 0; k < n; ++k) maxA = std::max (maxA, amp[k]);
    for (int k = 0; k < n; ++k)
    {
        if (ratio[k] <= 0) continue;
        const double oct = std::log2 (ratio[k]);
        if (oct < 0.0 || oct > maxOct) continue;
        const float x = plot.getX() + plot.getWidth() * (float) (oct / maxOct);
        // voimakkuus desibeleinä (60 dB näkyvissä)
        const double db = 20.0 * std::log10 (std::max (1e-6, amp[k] / maxA));
        const float h = (float) std::max (0.0, (db + 60.0) / 60.0) * (plot.getHeight() - 14);
        g.setColour (cViolet.withAlpha (0.85f));
        g.fillRect (x - 1.0f, plot.getBottom() - 14 - h, 2.0f, h);
    }
}
