#include "PluginEditor.h"

using namespace juce;

namespace
{
// grafiittipaneeli, valkoiset painatukset, sininen LCD
const Colour panelTop (0xff2a2c2f), panelLow (0xff35383c), silk (0xffe9ecef), silkDim (0xff9aa0a7),
             lcdBg (0xff2457b8), lcdBg2 (0xff163c8a), lcdInk (0xffe6f1ff), ledRed (0xffff3b2f), accent (0xffd8322b);
}

// ---------------------------------------------------------------------------
SpektriLook::SpektriLook()
{
    setColour (Slider::textBoxTextColourId, silk);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (Label::textColourId, silk);
    setColour (ComboBox::textColourId, lcdInk);
    setColour (PopupMenu::backgroundColourId, panelLow);
    setColour (PopupMenu::textColourId, silk);
    setColour (PopupMenu::highlightedBackgroundColourId, lcdBg);
    setColour (PopupMenu::highlightedTextColourId, lcdInk);
    setColour (TooltipWindow::backgroundColourId, Colour (0xf0202224));
    setColour (TooltipWindow::textColourId, silk);
    setColour (TooltipWindow::outlineColourId, silkDim);
}

Label* SpektriLook::createSliderTextBox (Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (FontOptions (12.0f));
    l->setColour (Label::backgroundColourId, Colours::transparentBlack);
    l->setColour (Label::outlineColourId, Colours::transparentBlack);
    l->setColour (Label::textColourId, silkDim);
    return l;
}

// musta uritettu nuppi, hopeinen reunus, valkoinen osoitin; asteikko pisteinä paneelissa
void SpektriLook::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider&)
{
    const auto b = Rectangle<int> (x, y, w, h).toFloat();
    const float r = jmin (b.getWidth(), b.getHeight()) * 0.5f - 3.0f;
    const auto c = b.getCentre();
    g.setColour (silkDim);
    for (int i = 0; i <= 10; ++i)
    {
        const float a = start + (end - start) * (float) i / 10.0f;
        const auto p = c.getPointOnCircumference (r, a);
        const float d = i % 5 == 0 ? 2.6f : 1.6f;
        g.fillEllipse (p.x - d * 0.5f, p.y - d * 0.5f, d, d);
    }
    const float kr = r - 6.0f;
    g.setColour (Colours::black.withAlpha (0.45f));
    g.fillEllipse (c.x - kr + 1.0f, c.y - kr + 2.5f, kr * 2, kr * 2);
    // uritettu helma
    g.setColour (Colour (0xff121314));
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
    g.setColour (Colour (0xff2b2d30));
    for (int i = 0; i < 36; ++i)
    {
        const float a = (float) i / 36.0f * MathConstants<float>::twoPi;
        g.drawLine ({ c.getPointOnCircumference (kr * 0.82f, a), c.getPointOnCircumference (kr - 0.5f, a) }, 1.0f);
    }
    // kansi
    const float cr = kr * 0.74f;
    g.setGradientFill (ColourGradient (Colour (0xff3a3d41), c.x - cr, c.y - cr, Colour (0xff141516), c.x + cr, c.y + cr, false));
    g.fillEllipse (c.x - cr, c.y - cr, cr * 2, cr * 2);
    g.setColour (Colour (0xff5a5e64));
    g.drawEllipse (c.x - cr, c.y - cr, cr * 2, cr * 2, 0.8f);
    const float ang = start + pos * (end - start);
    g.setColour (Colours::white);
    g.drawLine ({ c.getPointOnCircumference (cr * 0.25f, ang), c.getPointOnCircumference (kr - 1.0f, ang) }, 2.2f);
}

// harmaa kumipainike, LED yläpuolella
void SpektriLook::drawToggleButton (Graphics& g, ToggleButton& b, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat();
    const bool on = b.getToggleState();
    auto led = r.removeFromTop (12.0f).withSizeKeepingCentre (8.0f, 8.0f);
    if (on) { g.setColour (ledRed.withAlpha (0.35f)); g.fillEllipse (led.expanded (3.0f)); }
    g.setColour (on ? ledRed : Colour (0xff4a1e1b));
    g.fillEllipse (led);
    auto btn = r.reduced (4.0f, 3.0f);
    g.setColour (Colours::black.withAlpha (0.4f));
    g.fillRoundedRectangle (btn.translated (0, 2.0f), 4.0f);
    g.setGradientFill (ColourGradient (Colour (0xff8c9096).brighter (over ? 0.1f : 0.0f), btn.getX(), btn.getY(),
                                       Colour (0xff5f6369), btn.getX(), btn.getBottom(), false));
    g.fillRoundedRectangle (btn, 4.0f);
    g.setColour (Colour (0xff1d1e20));
    g.setFont (FontOptions (12.0f, Font::bold));
    g.drawText (b.getButtonText().toUpperCase(), btn, Justification::centred);
}

// esiasetusvalitsin pienenä LCD-ikkunana
void SpektriLook::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox&)
{
    auto r = Rectangle<int> (w, h).toFloat();
    g.setColour (Colour (0xff101112));
    g.fillRoundedRectangle (r, 3.0f);
    auto in = r.reduced (3.0f);
    g.setGradientFill (ColourGradient (lcdBg, in.getX(), in.getY(), lcdBg2, in.getX(), in.getBottom(), false));
    g.fillRect (in);
    Path p;
    const float ax = (float) w - 14.0f, ay = (float) h * 0.5f;
    p.addTriangle (ax - 4.0f, ay - 2.5f, ax + 4.0f, ay - 2.5f, ax, ay + 3.0f);
    g.setColour (lcdInk);
    g.fillPath (p);
}

Font SpektriLook::getComboBoxFont (ComboBox&) { return Font (FontOptions (Font::getDefaultMonospacedFontName(), 15.0f, Font::bold)); }

void SpektriLook::positionComboBoxText (ComboBox& box, Label& label)
{
    label.setBounds (8, 3, box.getWidth() - 30, box.getHeight() - 6);
    label.setFont (getComboBoxFont (box));
    label.setJustificationType (Justification::centredLeft);
}

// ---------------------------------------------------------------------------
SpektriEditor::Knob& SpektriEditor::knob (const char* pid, const String& name, const String& tip)
{
    auto k = std::make_unique<Knob>();
    k->slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    k->slider.setTextBoxStyle (Slider::TextBoxBelow, false, 80, 16);
    k->slider.setTooltip (tip);
    k->label.setText (name.toUpperCase().replace (sp::u8 ("ä"), sp::u8 ("Ä")).replace (sp::u8 ("ö"), sp::u8 ("Ö")), dontSendNotification);
    k->label.setJustificationType (Justification::centred);
    k->label.setFont (FontOptions (11.5f, Font::bold));
    k->label.setMinimumHorizontalScale (0.6f);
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

SpektriEditor::SpektriEditor (SpektriProcessor& p) : AudioProcessorEditor (p), proc (p), lcd (p)
{
    setLookAndFeel (&look);
    using namespace sp;

    for (int i = 0; i < proc.getNumPrograms(); ++i) presetBox.addItem (String (i + 1).paddedLeft ('0', 2) + "  " + proc.getProgramName (i), i + 1);
    presetBox.setTextWhenNothingSelected ("-- PRESETIT --");
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, dontSendNotification);
    presetBox.onChange = [this] { if (const int i = presetBox.getSelectedId(); i > 0) proc.setCurrentProgram (i - 1); };
    addAndMakeVisible (presetBox);
    addAndMakeVisible (lcd);

    knob (id::partials, u8 ("Osasäveliä"), u8 ("Osasävelten määrä. Vähemmän = pehmeämpi ja kevyempi suorittimelle."));
    knob (id::stretch, "Venytys", u8 ("Venyttää (+) tai puristaa (−) osasävelten välejä: kellomainen, metallinen."));
    knob (id::shift, "Siirto", u8 ("Siirtää kaikkia osasäveliä yhtä monta hertsiä: harmoninen ääni muuttuu epäharmoniseksi (taajuussiirtimen tapaan)."));
    knob (id::bright, "Kirkkaus", u8 ("Osasävelten kaltevuus: − tumma (sini), 0 saha, + kirkas."));
    knob (id::evenOdd, "Parilliset", u8 ("− = vain parittomat (kantti, klarinetti, urut), + = vain parilliset (ontto, oktaavimainen). Perusosasävel säilyy aina."));
    knob (id::spread, "Hajonta", u8 ("Osasävelet hieman epävireessä toisiinsa nähden: elävä, kuoromainen."));
    knob (id::vowel, "Vokaali", u8 ("Formanttien vokaali A → E → I → O → U (liukuu)."));
    knob (id::formant, "Formantti", u8 ("Kuinka paljon vokaalin formantit muotoilevat spektriä."));
    knob (id::shimmer, "Kimallus", u8 ("Jokainen osasävel välkehtii omaan tahtiinsa."));
    knob (id::combDepth, "Kampa", u8 ("Kampa kuoppaa spektriä logaritmisella taajuusakselilla, phaserin tapaan mutta osasävel kerrallaan."));
    knob (id::combDensity, "Tiheys", u8 ("Kammanpiikkejä oktaavia kohden."));
    knob (id::combRate, "Liike", u8 ("Kampa liikkuu ylös (+) tai alas (−) spektrissä. 0 = paikallaan."));
    knob (id::sieveDepth, "Seula", u8 ("Kamman sukulainen: ikkuna kulkee osasävelnumeroiden yli, jolloin osasävelet soivat vuorotellen (harmoninen arpeggio). Perusosasävel säilyy aina."));
    knob (id::sieveStep, "Askel", u8 ("Kuinka monen osasävelen välein seula toistuu. Pieni = tiheä välke, iso = pitkä nouseva arpeggio."));
    knob (id::sieveRate, "Liike", u8 ("Seulan liike: + = ylöspäin, − = alaspäin."));
    knob (id::cutoff, "Cutoff", u8 ("Spektrinen alipäästö (24 dB/okt). Suodinverho + avaa tänne asti, − sulkee täältä alas."));
    knob (id::reso, "Reso", u8 ("Resonanssipiikki cutoffin kohdalla."));
    knob (id::filtEnv, "Verho", u8 ("Suodinverhon määrä oktaaveina. + = suodin alkaa kiinni ja avautuu Avautuminen-ajassa cutoffiin asti."));
    knob (id::filtAttack, "Avautuminen", u8 ("Kuinka kauan suotimen avautuminen kestää: pitkä = hitaasti aukeava formanttipadi."));
    knob (id::bounce, "Pomppu", u8 ("Nuotin alussa ping ja sen kaiut (Mehr Music Machines Oneshot -henkinen), jotka nykäisevät suodinta, kampaa, seulaa ja kirkkautta. Oletuksilla kiihtyvä ja hiipuva pomppusarja kuin pallo."));
    knob (id::bounceTime, u8 ("Väli"), u8 ("Ensimmäinen kaikuväli."));
    knob (id::bounceElastic, "Kimmoisuus", u8 ("Kaiun korkeus edelliseen nähden, ja (Kiihdytys 0:lla) kuinka paljon väli lyhenee: iso = pitkä sarja."));
    knob (id::bounceRepeats, "Kaiut", u8 ("Kaikujen enimmäismäärä (1–36). Pallo pysähtyy myös itsestään, kun välit lyhenevät tarpeeksi."));
    knob (id::bounceAccel, "Kiihdytys", u8 ("Lisää tai vähentää välien lyhenemistä. 0 = pomppiva pallo kimmoisuuden mukaan; negatiivinen = tasaiset tai hidastuvat kaiut (kaikuvat iskut)."));
    knob (id::bouncePing, "Ping", u8 ("Yhden pingin pituus suhteessa väliin. Lyhyt = erilliset nykäisyt, pitkä = kaiut sulautuvat."));
    knob (id::bounceShape, "Muoto", u8 ("Pingin muoto: Sini, Kolmio, Isku, Nousu, Kantti, Laskeva, Aalto (kaksinapainen) tai Porras (satunnaiset askeleet)."));
    knob (id::bounceJitter, "Hajonta", u8 ("Kaikujen ajoituksen satunnainen hajonta."));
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

    // jälkisuodin
    postBox.addItemList (postTypeNames(), 1);
    postAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, id::postType, postBox);
    postBox.setTooltip (u8 ("Jälkisuodin kaikkien äänten summalle (stereo, vasen ja oikea ovat eri yksilöitä). "
                            "Klassikot: Moog, SEM, MS-20, IR3109, Polivoks, Wasp, Steiner-Parker, VCS3, Serge. "
                            "Z: = Z-plane-kuutiot, joiden muotoa Morph liu'uttaa; LFO ja verho liikuttavat morphia (klassikoilla cutoffia)."));
    addAndMakeVisible (postBox);
    knob (id::postCutoff, "Cutoff", u8 ("Jälkisuotimen cutoff. Z-planella koko muodon taajuus (1 kHz = muodon omat taajuudet)."));
    knob (id::postReso, "Reso", u8 ("Resonanssi. Z-planella Transform: piikkien ja lovien koko."));
    knob (id::postDrive, "Drive", u8 ("Suotimen drive. Z-planella osien välinen saturaatio (E-mun karheus)."));
    knob (id::postMorph, "Morph", u8 ("Z-planen morph muodosta A muotoon B. SEM:llä LP → lovi → HP."));
    knob (id::postLfoRate, "LFO", u8 ("Liikkeen nopeus."));
    knob (id::postLfoDepth, u8 ("LFO-määrä"), u8 ("Kuinka paljon LFO liikuttaa morphia (Z-plane, SEM) tai cutoffia (±2 okt)."));
    knob (id::postEnv, "Verho", u8 ("Jokaisesta nuotista laukeava verho: + avaa / liu'uttaa morphia, − sulkee. Klassikoilla ±6 okt cutoffia."));
    knob (id::postEnvTime, "Verhoaika", u8 ("Verhon laskuaika."));
    knob (id::postKey, "Seuranta", u8 ("Cutoff seuraa viimeksi soitettua nuottia (C4 = cutoff sellaisenaan). Z: Harmoninen kampa + Seuranta 100 % + cutoff 262 Hz = kampa osuu soitetun nuotin yläsäveliin."));

    sendLookAndFeelChange();
    setSize (1240, 696);
}

SpektriEditor::~SpektriEditor() { setLookAndFeel (nullptr); }

Rectangle<int> SpektriEditor::section (Rectangle<int> r, const char* title)
{
    sections.push_back ({ sp::u8 (title), r });
    return r.reduced (8, 0).withTrimmedTop (22).withTrimmedBottom (6);
}

void SpektriEditor::paint (Graphics& g)
{
    // yläosa tummempi, säädinalue vaaleampi kuin kaksisävyisessä paneelissa
    auto all = getLocalBounds();
    g.setColour (panelTop);
    g.fillRect (all);
    g.setColour (panelLow);
    g.fillRect (all.withTrimmedTop (262));
    g.setColour (Colours::black.withAlpha (0.5f));
    g.drawHorizontalLine (262, 0.0f, (float) getWidth());
    g.setColour (Colours::white.withAlpha (0.08f));
    g.drawHorizontalLine (263, 0.0f, (float) getWidth());

    // logo
    g.setColour (silk);
    g.setFont (FontOptions (38.0f, Font::bold | Font::italic));
    g.drawText ("SPEKTRI", 22, 14, 260, 44, Justification::centredLeft);
    g.setColour (accent);
    g.fillRect (24, 60, 196, 3);
    g.setColour (silkDim);
    g.setFont (FontOptions (11.0f, Font::bold));
    g.drawText ("A D V A N C E D   A D D I T I V E   S Y N T H E S I Z E R", 24, 68, 420, 14, Justification::centredLeft);
    g.drawText (sp::u8 ("64 OSASÄVELTÄ  ·  KAMPA  ·  SEULA  ·  SUODIN  ·  POMPPU  ·  v" SP_VERSION), 24, 86, 420, 14, Justification::centredLeft);

    // osiokehykset: valkoinen ohut viiva ja otsikko kehyksen yläreunassa
    for (const auto& s : sections)
    {
        const auto r = s.r.toFloat();
        g.setFont (FontOptions (11.5f, Font::bold));
        const float tw = (float) GlyphArrangement::getStringWidthInt (g.getCurrentFont(), s.title) + 14.0f;
        g.setColour (silkDim.withAlpha (0.8f));
        Path p;
        p.startNewSubPath (r.getX() + 10.0f, r.getY() + 7.0f);
        p.lineTo (r.getX(), r.getY() + 7.0f);
        p.lineTo (r.getX(), r.getBottom());
        p.lineTo (r.getRight(), r.getBottom());
        p.lineTo (r.getRight(), r.getY() + 7.0f);
        p.lineTo (r.getX() + 10.0f + tw, r.getY() + 7.0f);
        g.strokePath (p, PathStrokeType (1.0f));
        g.setColour (silk);
        g.drawText (s.title, Rectangle<float> (r.getX() + 16.0f, r.getY(), tw, 14.0f), Justification::centredLeft);
    }
}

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
                    k->label.setBounds (cell.removeFromTop (16));
            s->setBounds (cell.reduced (2, 0));
        }
        else
            c->setBounds (cell.withSizeKeepingCentre (jmin (cell.getWidth() - 8, 76), 40));
        ++i;
    }
}

void SpektriEditor::resized()
{
    using namespace sp;
    sections.clear();
    auto K = [this] (const char* pid) { return byId[pid]; };
    const int kh = 100;

    presetBox.setBounds (24, 112, 300, 30);
    lcd.setBounds (Rectangle<int> (360, 14, getWidth() - 374, 236));
    // osasävelet yläosaan logon alle
    {
        auto r = section ({ 14, 152, 336, 100 }, u8 ("OSASÄVELET").toRawUTF8());
        placeRow (r.withHeight (72), { K (id::partials), K (id::stretch), K (id::shift), K (id::spread) });
    }
    auto b = getLocalBounds().withTrimmedTop (272).reduced (14, 4);
    const int gap = 10, rowH = 128;
    auto row = b.removeFromTop (rowH);
    {
        auto r = section (row.removeFromLeft (330), u8 ("SÄVY").toRawUTF8());
        placeRow (r.withHeight (kh), { K (id::bright), K (id::evenOdd), K (id::vowel), K (id::formant), K (id::shimmer) });
        row.removeFromLeft (gap);
        r = section (row.removeFromLeft (195), "KAMPA");
        placeRow (r.withHeight (kh), { K (id::combDepth), K (id::combDensity), K (id::combRate) });
        row.removeFromLeft (gap);
        r = section (row.removeFromLeft (195), "SEULA");
        placeRow (r.withHeight (kh), { K (id::sieveDepth), K (id::sieveStep), K (id::sieveRate) });
        row.removeFromLeft (gap);
        r = section (row, "POMPPU");
        placeRow (r.withHeight (kh), { K (id::bounce), K (id::bounceTime), K (id::bounceElastic), K (id::bounceRepeats),
                                       K (id::bounceAccel), K (id::bouncePing), K (id::bounceShape), K (id::bounceJitter) });
    }
    b.removeFromTop (gap);
    row = b.removeFromTop (rowH);
    {
        auto r = section (row.removeFromLeft (310), "SUODIN");
        placeRow (r.withHeight (kh), { K (id::cutoff), K (id::reso), K (id::filtEnv), K (id::filtAttack) });
        row.removeFromLeft (gap);
        r = section (row.removeFromLeft (440), "AIKA");
        placeRow (r.withHeight (kh), { K (id::attack), K (id::decay), K (id::sustain), K (id::release), K (id::fade), K (id::specEnv) });
        row.removeFromLeft (gap);
        r = section (row, "ULOS");
        placeRow (r.withHeight (kh), { K (id::tune), K (id::width), K (id::spring), K (id::glide), K (id::mono), K (id::volume) });
    }
    b.removeFromTop (gap);
    row = b.removeFromTop (rowH);
    {
        auto r = section (row, u8 ("JÄLKISUODIN").toRawUTF8());
        auto sel = r.removeFromLeft (210);
        postBox.setBounds (sel.withSizeKeepingCentre (196, 30).translated (0, 4));
        placeRow (r.withHeight (kh), { K (id::postCutoff), K (id::postReso), K (id::postDrive), K (id::postMorph), K (id::postLfoRate),
                                       K (id::postLfoDepth), K (id::postEnv), K (id::postEnvTime), K (id::postKey) });
    }
}

// ---------------------------------------------------------------------------
LcdView::LcdView (SpektriProcessor& p) : proc (p) { startTimerHz (30); }

void LcdView::timerCallback()
{
    last = proc.engineParams();
    combPh += last.combRate / 30.0;  combPh -= std::floor (combPh);
    sievePh += last.sieveRate / 30.0; sievePh -= std::floor (sievePh);
    repaint();
}

void LcdView::paint (Graphics& g)
{
    auto outer = getLocalBounds().toFloat();
    // musta kehys ja upotettu lasi
    g.setColour (Colour (0xff0d0e0f));
    g.fillRoundedRectangle (outer, 6.0f);
    auto r = outer.reduced (10.0f);
    g.setGradientFill (ColourGradient (lcdBg.brighter (0.15f), r.getX(), r.getY(), lcdBg2, r.getX(), r.getBottom(), false));
    g.fillRect (r);

    const auto mono = Font::getDefaultMonospacedFontName();
    g.setColour (lcdInk);
    g.setFont (FontOptions (mono, 14.0f, Font::bold));
    const int prog = proc.getCurrentProgram();
    g.drawText (String (prog + 1).paddedLeft ('0', 2) + " " + proc.getProgramName (prog).toUpperCase(),
                r.reduced (10.0f, 6.0f).removeFromTop (18.0f).toNearestInt(), Justification::centredLeft);
    g.setFont (FontOptions (mono, 12.0f, Font::plain));
    String info = "HARM 1-" + String (last.partials);
    if (last.cutoff < 19999.0f || last.filtEnv != 0.0f) info << "  CUT " << (last.cutoff >= 1000 ? String (last.cutoff / 1000.0f, 1) + "k" : String (roundToInt (last.cutoff)));
    g.drawText (info, r.reduced (10.0f, 6.0f).removeFromTop (18.0f).toNearestInt(), Justification::centredRight);

    // osasävelet pylväinä osasävelnumeron mukaan (lineaarinen akseli)
    auto plot = r.reduced (12.0f, 8.0f).withTrimmedTop (22.0f).withTrimmedBottom (14.0f);
    double ratio[sp::kPartials], amp[sp::kPartials];
    const int n = sp::Engine::previewSpectrum (last, ratio, amp, combPh, sievePh);
    double maxA = 1e-9;
    for (int k = 0; k < n; ++k) maxA = std::max (maxA, amp[k]);
    const float bw = plot.getWidth() / (float) sp::kPartials;
    // pikseliruudukko taustalla
    g.setColour (lcdInk.withAlpha (0.07f));
    for (float y = plot.getBottom(); y > plot.getY(); y -= 4.0f) g.drawHorizontalLine ((int) y, plot.getX(), plot.getRight());
    for (int k = 0; k < n; ++k)
    {
        const double db = 20.0 * std::log10 (std::max (1e-6, amp[k] / maxA));
        const float h = (float) std::max (0.0, (db + 54.0) / 54.0) * plot.getHeight();
        const float x = plot.getX() + bw * (float) k;
        // pylväs "pikseleinä": 3 px korkeita lohkoja
        g.setColour (lcdInk);
        for (float y = plot.getBottom() - 3.0f; y > plot.getBottom() - h; y -= 4.0f)
            g.fillRect (x + 1.0f, y, jmax (1.0f, bw - 2.0f), 3.0f);
    }
    g.setColour (lcdInk.withAlpha (0.6f));
    g.setFont (FontOptions (mono, 10.0f, Font::plain));
    for (int k : { 1, 8, 16, 32, 48, 64 })
        g.drawText (String (k), Rectangle<float> (plot.getX() + bw * (float) (k - 1) - 4.0f, plot.getBottom() + 2.0f, 24.0f, 11.0f), Justification::left);
    // lasin heijastus
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.10f), r.getX(), r.getY(), Colours::transparentWhite, r.getX(), r.getY() + r.getHeight() * 0.45f, false));
    g.fillRect (r.withHeight (r.getHeight() * 0.45f));
}
