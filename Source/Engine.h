#pragma once
// Spektri: additiivinen syntikka (ei JUCEa).
//
// Jokainen ääni on enintään 64 siniosasäveltä (kompleksiset kiertäjät: kevyt ja puhdas).
// Osasävelten taajuudet:  f_k = f0 * k^(1 + 0.5 * Venytys) + Siirto (Hz)
// Osasävelten voimakkuudet (ohjausnopeudella, liukuen näytteittäin):
//   Kirkkaus (kaltevuus) · Parilliset/parittomat · Vokaali-formantit (A E I O U)
//   · Kampa: logaritmisella taajuusakselilla liikkuva kampa (phaser-mainen pyyhkäisy spektrissä)
//   · Kimallus: osasävelten satunnainen välkehdintä · Häivytys: ylemmät sammuvat nopeammin
//   · Spektriverho: ääni tummuu verhon laskiessa
//   · Seula: osasävelnumeroiden yli kulkeva ikkuna (harmoninen arpeggio), perusosasävel säilyy
//   · Suodin: spektrinen alipäästö resonanssilla, oma hitaasti avautuva verho
//   · Pomppu (bouncer): nuotin alussa kiihtyvä, hiipuva pomppusarja, joka nykäisee suodinta,
//     kampaa, seulaa ja kirkkautta (kuin pomppiva pallo)
// Jälkisuodin (stereo, kaikkien äänten summalle): kirjaston klassikot (Moog, SEM, MS-20, IR3109,
//   Polivoks, Wasp, Steiner-Parker, VCS3, Serge) tai Z-plane-kuutiot. Liike: LFO ja verho (laukeaa
//   jokaisesta nuotista) ohjaavat Z-planen ja SEM:n morphia, muilla cutoffia. Seuranta = cutoff
//   seuraa viimeksi soitettua nuottia. Vasen ja oikea ovat eri yksilöitä (analoginen hajonta).
// Taso normitetaan osasävelten energiasta, joten spektrin muokkaus ei muuta voimakkuutta rajusti.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include "Fx.h"
#include "Classics.h"    // jälkisuodin: kirjaston klassikot ja Z-plane
#include "Modulators.h"  // pomppu: kfx::Kaikuverho (Oneshot-henkinen ping + kaiut)


namespace sp
{
constexpr double kPi = 3.14159265358979323846;
constexpr int kPartials = 64;

struct Params
{
    int partials = 48;        // 8..64
    float stretch = 0.0f;     // Venytys -1..1
    float shift = 0.0f;       // Siirto Hz -400..400
    float bright = 0.0f;      // Kirkkaus -1..1
    float evenOdd = 0.0f;     // -1 = vain parittomat, +1 = vain parilliset (perusosasävel säilyy)
    float vowel = 0.0f;       // 0..4: A E I O U
    float formant = 0.0f;     // vokaalin määrä 0..1
    float combDensity = 2.0f; // kampapiikkejä oktaavilla 0.5..8
    float combDepth = 0.0f;   // 0..1
    float combRate = 0.2f;    // liike Hz (-4..4), negatiivinen = alas
    float shimmer = 0.0f;     // 0..1
    float spread = 0.0f;      // Hajonta: osasävelten epävire 0..1
    float fade = 0.0f;        // Häivytys 0..1
    float specEnv = 0.3f;     // Spektriverho 0..1
    float attack = 0.01f, decay = 0.5f, sustain = 0.7f, release = 0.4f;
    float tune = 0.0f;
    float width = 0.5f;
    float spring = 0.15f;
    bool mono = false;
    float glide = 0.0f;
    float volumeDb = 0.0f;
    // v0.2 (oletuksilla ääni täsmälleen sama kuin ennen)
    float sieveDepth = 0.0f;  // Seula 0..1
    float sieveStep = 4.0f;   // osasäveliä kierrosta kohti 2..12
    float sieveRate = 1.0f;   // Hz (-8..8)
    float cutoff = 20000.0f;  // Hz
    float reso = 0.0f;        // 0..1
    float filtEnv = 0.0f;     // verhon määrä oktaaveina / 8 (-1..1)
    float filtAttack = 1.0f;  // suodinverhon avautumisaika (s)
    float bounce = 0.0f;      // Pomppu 0..1
    float bounceTime = 0.4f;  // ensimmäinen väli (s)
    float bounceElastic = 0.7f; // kimmoisuus 0.3..0.95: seuraava väli ja korkeus kerrotaan tällä
    // v0.4: pomppu kfx::Kaikuverholla (oletuksilla sama pomppiva pallo kuin ennen)
    int bounceShape = 2;        // kfx::Kaikuverho::Shape (2 = isku)
    float bounceRepeats = 36;   // kaikujen enimmäismäärä 1..36
    float bounceAccel = 0.0f;   // -1..1: lisää kimmoisuuden kiihdytykseen (− = tasaiset tai hidastuvat kaiut)
    float bouncePing = 1.8f;    // pingin pituus väleinä 0.1..3
    float bounceJitter = 0.0f;  // ajoituksen hajonta 0..1
    // jälkisuodin (v0.3, oletus pois = ääni ennallaan)
    int postType = 0;         // 0 pois, 1..9 klassikot, 10.. Z-plane-kuutiot
    float postCutoff = 2000.0f, postReso = 0.3f, postDrive = 0.0f, postMorph = 0.0f;
    float postLfoRate = 0.3f, postLfoDepth = 0.0f;
    float postEnv = 0.0f;     // -1..1: verhon määrä (morph tai cutoff ±6 okt)
    float postEnvTime = 0.8f; // verhon lasku (s)
    float postKey = 0.0f;     // 0..1 cutoffin näppäinseuranta (1 = täysi, C4 = cutoff sellaisenaan)
};

// jälkisuotimen tyypit: 0 = pois, 1..9 = klassikot, 10..20 = Z-plane-kuutiot
constexpr int kPostClassics = 9;
inline int postClassicType (int t)
{
    static const int map[kPostClassics] = { kh::cMoog, kh::cSem, kh::cMs20, kh::cIr3109, kh::cPolivoks, kh::cWasp, kh::cSteiner, kh::cVcs3, kh::cSerge };
    return map[std::clamp (t - 1, 0, kPostClassics - 1)];
}
inline int postCount() { return 1 + kPostClassics + kh::ZPlane::numCubes(); }
inline bool postIsZ (int t) { return t > kPostClassics; }

struct Rng
{
    uint32_t s = 0x9E3779B9u;
    double uni() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (double) (s >> 8) * (1.0 / 16777216.0); }
    double bi() { return uni() * 2.0 - 1.0; }
};

// vokaalien formantit (Hz) ja voimakkuudet, A E I O U
inline void vowelFormants (double v, double f[3], double g[3])
{
    static const double F[5][3] = { { 800, 1150, 2900 }, { 450, 2100, 2850 }, { 300, 2400, 3200 }, { 430, 820, 2600 }, { 330, 700, 2550 } };
    static const double G[5][3] = { { 1.0, 0.6, 0.25 }, { 1.0, 0.5, 0.35 }, { 1.0, 0.35, 0.3 }, { 1.0, 0.55, 0.15 }, { 1.0, 0.4, 0.1 } };
    v = std::clamp (v, 0.0, 4.0);
    const int a = std::min (3, (int) v);
    const double t = v - a;
    for (int i = 0; i < 3; ++i)
    {
        f[i] = std::exp (std::log (F[a][i]) * (1 - t) + std::log (F[a + 1][i]) * t);
        g[i] = G[a][i] * (1 - t) + G[a + 1][i] * t;
    }
}

class Engine
{
public:
    static constexpr int kVoices = 8;
    static constexpr int kCtl = 32;

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        spring.prepare (fs);
        for (auto& v : voices) v = Voice {};
        for (int i = 0; i < kVoices; ++i) voices[(size_t) i].rng.s = 0xABCDu + 7907u * (uint32_t) i;
        for (auto& v : voices) v.bouncer.prepare (fs / kCtl);
        held.clear(); held.reserve (128);
        combPhase = 0; sievePhase = 0;
        postL.prepare (fs, 1); postR.prepare (fs, 2); zL.prepare (fs); zR.prepare (fs);
        postEnvV = 0; postEnvUp = false; postLfoPh = 0; postCtl = 0; lastPostType = -1; postAika = -1;
    }
    void setParams (const Params& np) { p = np; }

    void noteOn (int note, float vel)
    {
        ++age;
        lastNote = note; postEnvUp = true;   // jälkisuotimen verho laukeaa jokaisesta nuotista
        if (p.mono)
        {
            held.erase (std::remove (held.begin(), held.end(), note), held.end());
            held.push_back (note);
            Voice& v = voices[0];
            const bool legato = v.active && v.gate;
            start (v, note, vel, legato);
            return;
        }
        Voice* best = nullptr;
        for (auto& v : voices) if (! v.active) { best = &v; break; }
        if (! best) { best = &voices[0]; for (auto& v : voices) if (v.age < best->age) best = &v; }
        start (*best, note, vel, false);
    }

    void noteOff (int note)
    {
        if (p.mono)
        {
            held.erase (std::remove (held.begin(), held.end(), note), held.end());
            Voice& v = voices[0];
            if (v.note == note)
            {
                if (! held.empty()) start (v, held.back(), v.vel, true);
                else v.gate = false;
            }
            return;
        }
        for (auto& v : voices) if (v.active && v.gate && v.note == note) v.gate = false;
    }

    void allNotesOff (bool hard)
    {
        held.clear();
        for (auto& v : voices) { v.gate = false; if (hard) v.active = false; }
    }

    void render (float* L, float* R, int n)
    {
        const double g = std::pow (10.0, p.volumeDb / 20.0) * 0.32;
        kA = 1.0 - std::exp (-1.0 / (std::max (0.001, (double) p.attack) * fs * 0.25));
        kD = 1.0 - std::exp (-1.0 / (std::max (0.005, (double) p.decay) * fs * 0.25));
        kR = 1.0 - std::exp (-1.0 / (std::max (0.005, (double) p.release) * fs * 0.25));
        for (int i = 0; i < n; ++i)
        {
            if (--ctl <= 0)
            {
                ctl = kCtl;
                combPhase += p.combRate * kCtl / fs;
                combPhase -= std::floor (combPhase);
                sievePhase += p.sieveRate * kCtl / fs;
                sievePhase -= std::floor (sievePhase);
                for (auto& v : voices) if (v.active) control (v);
            }
            double l = 0, r = 0;
            for (auto& v : voices)
            {
                if (! v.active) continue;
                tick (v, l, r);
            }
            float fl = (float) (l * g), fr = (float) (r * g);
            if (p.postType > 0) postFilter (fl, fr);
            spring.process (fl, fr, p.spring * 0.9f);
            L[i] = fl; R[i] = fr;
        }
    }

    int activeVoices() const { int c = 0; for (auto& v : voices) c += v.active; return c; }

    // käyttöliittymän spektrinäyttöä varten: osasävelten (suhde, voimakkuus) ilman verhoa
    static int previewSpectrum (const Params& p, double* ratio, double* amp, double combPh, double sievePh = 0)
    {
        Voice v;
        static thread_local Engine e; // vain käyttöliittymän säikeessä
        e.p = p; e.fs = 48000; e.combPhase = combPh; e.sievePhase = sievePh;
        v.note = 48; v.pitch = 48; v.env = 1; v.fEnv = 1; v.active = true;
        return e.partialShape (v, ratio, amp, true);
    }

private:
    struct Voice
    {
        bool active = false, gate = false;
        int note = 60;
        float vel = 1;
        uint64_t age = 0;
        double pitch = 60, target = 60;
        double env = 0;
        int stage = 0;                                   // 1 nousu, 2 lasku/pito, 3 vapautus
        double tNote = 0;
        std::array<double, kPartials> zr {}, zi {};      // osasävelten oskillaattorit (kompleksiset)
        std::array<double, kPartials> rc {}, rs {};      // kierto
        std::array<double, kPartials> aL {}, aR {};      // nykyinen voimakkuus
        std::array<double, kPartials> dL {}, dR {};      // muutos per näyte
        std::array<double, kPartials> det {}, panR {};   // nuottikohtainen epävire ja paikka
        std::array<double, kPartials> shim {}, shimT {}; // kimallus (liukuva satunnainen)
        int nP = 0;
        Rng rng;
        double fEnv = 0;                                 // suodinverho 0..1
        double bVal = 0;                                 // pomppu -1..1
        kfx::Kaikuverho bouncer;
    };

    Params p;
    double fs = 48000;
    std::array<Voice, kVoices> voices {};
    std::vector<int> held;
    uint64_t age = 0;
    int ctl = 0;
    double combPhase = 0, kA = 0.01, kD = 0.001, kR = 0.001;
    double sievePhase = 0;
    kfx::Spring spring;
    // jälkisuodin
    kh::ClassicFilter postL, postR;
    kh::ZPlane zL, zR;
    double postEnvV = 0, postLfoPh = 0;
    double postNousu = 0, postLasku = 0;
    float postAika = -1;
    bool postEnvUp = false;
    int postCtl = 0, lastPostType = -1, lastNote = 60;

    void postFilter (float& l, float& r)
    {
        const int t = std::clamp (p.postType, 0, postCount() - 1);
        const bool z = postIsZ (t);
        if (t != lastPostType)
        {
            lastPostType = t;
            if (z) { zL.reset(); zR.reset(); zL.setMode (t - 1 - kPostClassics); zR.setMode (t - 1 - kPostClassics); }
            else { postL.setType (postClassicType (t)); postR.setType (postClassicType (t)); postL.reset(); postR.reset(); }
            postCtl = 0;
        }
        // verho (nousu ~5 ms, lasku postEnvTime) ja LFO. Kertoimet lasketaan vain, kun säätö muuttuu.
        if (p.postEnvTime != postAika) { postAika = p.postEnvTime; postNousu = 1.0 - std::exp (-1.0 / (0.005 * fs)); postLasku = std::exp (-6.9 / (std::max (0.01, (double) postAika) * fs)); }
        if (postEnvUp) { postEnvV += (1.0 - postEnvV) * postNousu; if (postEnvV > 0.99) postEnvUp = false; }
        else postEnvV *= postLasku;
        postLfoPh += p.postLfoRate / fs; postLfoPh -= std::floor (postLfoPh);
        if (--postCtl <= 0)
        {
            postCtl = 16;
            const double lfo = std::sin (2.0 * kPi * postLfoPh);
            const double keyOct = p.postKey * (lastNote - 60) / 12.0;
            const bool morphs = z || postClassicType (t) == kh::cSem;
            double cut = p.postCutoff * std::pow (2.0, keyOct);
            double morph = p.postMorph;
            if (morphs) morph = std::clamp (morph + 0.5 * p.postLfoDepth * lfo + p.postEnv * postEnvV, 0.0, 1.0);
            else cut *= std::pow (2.0, 2.0 * p.postLfoDepth * lfo + 6.0 * p.postEnv * postEnvV);
            cut = std::clamp (cut, 20.0, 20000.0);
            if (z)
                for (auto* f : { &zL, &zR }) { f->setCutoff (cut); f->setResonance (p.postReso); f->setDrive (p.postDrive); f->setMorph (morph); }
            else
            {
                postL.set (cut, p.postReso, p.postDrive, 0, morph, 0.6);
                postR.set (cut, p.postReso, p.postDrive, 0, morph, 0.6);
            }
        }
        const double mk = postMakeup (t);
        if (z) { l = (float) (zL.process (l) * mk); r = (float) (zR.process (r) * mk); }
        else { kh::ClassicFilter::processPair (postL, postR, l, r, l, r); l = (float) (l * mk); r = (float) (r * mk); }
    }
    // tasojen sovitus (mitattu padilla, cutoff 1 kHz, reso 0.5)
    static double postMakeup (int t)
    {
        static const double g[kPostClassics + 1] = { 1.0, 1.75, 1.0, 1.0, 1.65, 1.0, 1.0, 1.0, 3.2, 2.8 };
        return t <= kPostClassics ? g[t] : 1.0;
    }

    void start (Voice& v, int note, float vel, bool legato)
    {
        v.note = note; v.vel = vel; v.age = age; v.gate = true; v.target = note;
        if (! v.active || ! p.mono || p.glide < 0.0005f) v.pitch = note;
        if (! v.active)
        {
            for (int k = 0; k < kPartials; ++k)
            {
                // satunnainen alkuvaihe: ei yhteistä piikkiä nuotin alussa
                const double ph = 2.0 * kPi * v.rng.uni();
                v.zr[(size_t) k] = std::cos (ph); v.zi[(size_t) k] = std::sin (ph);
                v.aL[(size_t) k] = v.aR[(size_t) k] = 0;
                v.shim[(size_t) k] = v.shimT[(size_t) k] = v.rng.uni();
            }
            v.env = 0;
        }
        for (int k = 0; k < kPartials; ++k)
        {
            v.det[(size_t) k] = v.rng.bi();
            v.panR[(size_t) k] = v.rng.bi();
        }
        if (! legato)
        {
            v.stage = 1; v.tNote = 0;
            v.fEnv = 0;
            v.bVal = 0; setBouncer (v); v.bouncer.trigger (1.0);          // ensimmäinen pomppu heti
        }
        v.active = true;
    }

    // osasävelten suhteet ja muodot (ilman voimakkuusverhoa paitsi spektriverho/häivytys)
    int partialShape (Voice& v, double* ratioOut, double* ampOut, bool preview, double* filtOut = nullptr)
    {
        const double f0 = 440.0 * std::pow (2.0, (v.pitch + p.tune - 69.0) / 12.0);
        const int N = std::clamp (p.partials, 1, kPartials);
        const double expo = 1.0 + 0.5 * p.stretch;
        const double bz = p.bounce * v.bVal;                       // pomppu 0..1
        const double tilt = -1.0 + p.bright - p.specEnv * 1.5 * (1.0 - v.env) + 0.8 * bz;
        // suodin: ohitetaan kokonaan oletusasetuksilla
        const bool filt = p.cutoff < 19999.0f || p.reso > 0.0f || p.filtEnv != 0.0f || bz > 0.0;
        double fc = 0;
        if (filt)
            fc = std::clamp ((double) p.cutoff * std::pow (2.0, 8.0 * p.filtEnv * (v.fEnv - (p.filtEnv > 0 ? 1.0 : 0.0)) + 4.0 * bz),
                             20.0, 40000.0);
        const double sPh = sievePhase + 0.5 * bz;
        double vf[3], vg[3];
        vowelFormants (p.vowel, vf, vg);
        int n = 0;
        for (int k = 1; k <= N; ++k)
        {
            double f = f0 * std::pow ((double) k, expo) * (1.0 + 0.012 * p.spread * v.det[(size_t) k - 1] * (k > 1 ? 1.0 : 0.0)) + p.shift;
            if (f <= 10.0 || f > 0.48 * fs) { if (! preview) { ratioOut[n] = 0; ampOut[n] = 0; if (filtOut) filtOut[n] = 1.0; ++n; } continue; }
            double a = std::pow ((double) k, tilt);
            if (k > 1)
            {
                if (k % 2 == 0) a *= 1.0 + std::min (0.0, (double) p.evenOdd);
                else a *= 1.0 - std::max (0.0, (double) p.evenOdd);
            }
            if (p.formant > 0)
            {
                double e = 0.02;
                for (int i = 0; i < 3; ++i)
                {
                    const double d = std::log2 (f / vf[i]) / 0.18; // kaistanleveys ~ 0.18 oktaavia
                    e += vg[i] * std::exp (-0.5 * d * d);
                }
                a *= (1.0 - p.formant) + p.formant * 2.2 * e;
            }
            if (p.combDepth > 0)
            {
                const double c = 0.5 + 0.5 * std::cos (2.0 * kPi * (std::log2 (f) * p.combDensity - (combPhase + 0.35 * bz) * p.combDensity));
                a *= 1.0 - p.combDepth * c;
            }
            if (p.sieveDepth > 0 && k > 1)
            {
                // ikkuna kulkee osasävelnumeroiden yli: korkea potenssi = kapea, arpeggiomainen
                const double c = 0.5 + 0.5 * std::cos (2.0 * kPi * ((k - 1) / std::max (2.0, (double) p.sieveStep) - sPh));
                const double w = c * c * c * c;
                a *= 1.0 - p.sieveDepth * (1.0 - w);
            }
            if (filt)
            {
                const double x = f / fc;
                double h = 1.0 / std::sqrt (1.0 + x * x * x * x * x * x * x * x);      // 24 dB/okt
                if (p.reso > 0)
                {
                    const double d = std::log2 (x) / 0.22;
                    h *= 1.0 + 7.0 * p.reso * p.reso * std::exp (-0.5 * d * d);       // resonanssipiikki
                }
                // suodin vaikuttaa vasta energian normituksen jälkeen (muuten normitus kumoaisi sen)
                if (filtOut != nullptr) filtOut[n] = h; else a *= h;
            }
            else if (filtOut != nullptr) filtOut[n] = 1.0;
            if (p.fade > 0 && ! preview)
                a *= std::exp (-v.tNote * p.fade * 6.0 * std::pow ((double) (k - 1), 0.7) / 8.0);
            if (f > 0.4 * fs) a *= (0.48 * fs - f) / (0.08 * fs);  // pehmeä katto Nyquistin alla
            ratioOut[n] = f / f0;
            ampOut[n] = a;
            ++n;
        }
        return n;
    }

    void setBouncer (Voice& v)
    {
        const double e = std::clamp ((double) p.bounceElastic, 0.3, 0.95);
        const double acc = std::clamp (-std::log2 (e) + p.bounceAccel, -1.0, 1.0);
        v.bouncer.set (std::clamp (p.bouncePing * p.bounceTime, 0.01f, 2.6f), p.bounceShape, p.bounceTime,
                       (int) std::lround (p.bounceRepeats), e, acc, 0.0, p.bounceJitter, 0.5, 1.0);
    }

    void control (Voice& v)
    {
        // liuku
        if (p.mono && p.glide > 0.0005f) v.pitch += (v.target - v.pitch) * (1.0 - std::exp (-kCtl / (p.glide * fs)));
        else v.pitch = v.target;
        v.tNote += kCtl / fs;
        const double dt = kCtl / fs;
        // suodinverho: avautuu filtAttack-ajassa (exp-käyrä) ja palaa vapautuksessa verhon mukana
        if (v.gate) v.fEnv += (1.0 - v.fEnv) * (1.0 - std::exp (-dt * 3.0 / std::max (0.005, (double) p.filtAttack)));
        else v.fEnv *= std::max (0.0, v.env > 1e-9 ? 1.0 - (1.0 - std::exp (-dt * 3.0 / std::max (0.005, (double) p.release))) : 0.0);
        // pomppu: Kaikuverho (ping + kaiut). Kimmoisuus = kaiun korkeus ja välin lyhenemä kuten ennen,
        // Kiihdytys lisää tai vähentää välien muutosta, ping lyhenee välien mukana
        if (p.bounce > 0) { setBouncer (v); v.bVal = v.bouncer.tick().main; }
        else v.bVal = 0;
        const double f0 = 440.0 * std::pow (2.0, (v.pitch + p.tune - 69.0) / 12.0);
        double ratio[kPartials], amp[kPartials], fg[kPartials];
        const int n = partialShape (v, ratio, amp, false, fg);
        double norm = 0;
        for (int k = 0; k < n; ++k)
        {
            // kimallus: jokainen osasävel liukuu omaan satunnaiseen tavoitteeseensa
            auto& s = v.shim[(size_t) k];
            auto& st = v.shimT[(size_t) k];
            if (v.rng.uni() < 0.06) st = v.rng.uni();
            s += (st - s) * 0.08;
            amp[k] *= 1.0 - p.shimmer * 0.95 * s;
            norm += amp[k] * amp[k];
        }
        const double nrm = 1.0 / std::sqrt (std::max (1e-6, norm));
        const double velG = 0.35 + 0.65 * v.vel;
        const double w = std::clamp ((double) p.width, 0.0, 1.0);
        for (int k = 0; k < kPartials; ++k)
        {
            double a = 0, w0 = 0;
            if (k < n && ratio[k] > 0)
            {
                a = amp[k] * nrm * v.env * velG * fg[k];
                w0 = 2.0 * kPi * ratio[k] * f0 / fs;
            }
            v.rc[(size_t) k] = std::cos (w0);
            v.rs[(size_t) k] = std::sin (w0);
            // paikka: parittomat ja parilliset vastakkain, perusosasävel keskellä
            const double pan = k == 0 ? 0.0 : std::clamp (w * (0.6 * ((k % 2) ? 1.0 : -1.0) + 0.4 * v.panR[(size_t) k]), -1.0, 1.0);
            const double tl = a * std::sqrt (0.5 * (1.0 - pan)), tr = a * std::sqrt (0.5 * (1.0 + pan));
            v.dL[(size_t) k] = (tl - v.aL[(size_t) k]) / kCtl;
            v.dR[(size_t) k] = (tr - v.aR[(size_t) k]) / kCtl;
            // amplitudin pitäminen ykkösenä (kiertäjän pyöristysvirhe)
            const double m = v.zr[(size_t) k] * v.zr[(size_t) k] + v.zi[(size_t) k] * v.zi[(size_t) k];
            const double fix = 1.5 - 0.5 * m;
            v.zr[(size_t) k] *= fix; v.zi[(size_t) k] *= fix;
        }
        v.nP = kPartials;
    }

    void tick (Voice& v, double& l, double& r)
    {
        // verho
        switch (v.stage)
        {
            case 1: v.env += (1.25 - v.env) * kA; if (v.env >= 1.0) { v.env = 1.0; v.stage = 2; } break;
            case 2: v.env += (p.sustain - v.env) * kD; if (! v.gate) v.stage = 3; break;
            case 3: v.env -= v.env * kR; if (v.env < 1e-5) { v.env = 0; v.active = false; v.stage = 0; } break;
            default: break;
        }
        if (v.stage == 1 && ! v.gate) v.stage = 3;
        double sl = 0, sr = 0;
        for (int k = 0; k < v.nP; ++k)
        {
            const double zr = v.zr[(size_t) k], zi = v.zi[(size_t) k];
            const double c = v.rc[(size_t) k], s = v.rs[(size_t) k];
            v.zr[(size_t) k] = zr * c - zi * s;
            v.zi[(size_t) k] = zr * s + zi * c;
            v.aL[(size_t) k] += v.dL[(size_t) k];
            v.aR[(size_t) k] += v.dR[(size_t) k];
            sl += v.zi[(size_t) k] * v.aL[(size_t) k];
            sr += v.zi[(size_t) k] * v.aR[(size_t) k];
        }
        l += sl; r += sr;
    }
};
} // namespace sp
