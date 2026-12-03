// Spektrin demot ilman JUCEa:  g++ -O2 -std=c++17 -Ilib/kirjasto/include tools/render.cpp -o render && ./render kansio
#include "../Source/Engine.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>
using namespace sp;

static void wav (const std::string& path, const std::vector<float>& L, const std::vector<float>& R, int sr)
{
    FILE* f = std::fopen (path.c_str(), "wb"); if (! f) return;
    auto u32 = [f] (uint32_t v) { std::fwrite (&v, 4, 1, f); }; auto u16 = [f] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
    const uint32_t n = (uint32_t) L.size();
    std::fwrite ("RIFF", 1, 4, f); u32 (36 + n * 4); std::fwrite ("WAVEfmt ", 1, 8, f);
    u32 (16); u16 (1); u16 (2); u32 (sr); u32 (sr * 4); u16 (4); u16 (16); std::fwrite ("data", 1, 4, f); u32 (n * 4);
    for (uint32_t i = 0; i < n; ++i)
        for (float v : { L[i], R[i] }) { int16_t s = (int16_t) std::lround (std::clamp (v, -1.f, 1.f) * 32767); std::fwrite (&s, 2, 1, f); }
    std::fclose (f);
}

struct Ev { double t; int note; float vel; bool on; };

static int fails = 0;
static void scene (const std::string& dir, const char* name, const Params& p, const std::vector<Ev>& ev, double secs, float maxPk = 1.0f)
{
    const int sr = 48000; Engine e; e.setParams (p); e.prepare (sr);
    const int N = (int) (secs * sr); std::vector<float> L (N), R (N);
    size_t k = 0; int pos = 0;
    auto t0 = std::chrono::steady_clock::now();
    while (pos < N)
    {
        int next = N;
        if (k < ev.size()) next = std::min (N, (int) (ev[k].t * sr));
        while (pos < next) { int n = std::min (64, next - pos); e.render (&L[pos], &R[pos], n); pos += n; }
        while (k < ev.size() && (int) (ev[k].t * sr) <= pos) { if (ev[k].on) e.noteOn (ev[k].note, ev[k].vel); else e.noteOff (ev[k].note); ++k; }
    }
    const double cpu = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / secs * 100;
    double rms = 0; float pk = 0; bool fin = true;
    for (int i = 0; i < N; ++i) { rms += L[i] * L[i]; pk = std::max (pk, std::abs (L[i])); fin &= std::isfinite (L[i]); }
    rms = std::sqrt (rms / N);
    const bool ok = fin && rms > 0.02 && pk < maxPk;
    if (! ok) ++fails;
    std::printf ("%s %-22s rms %.3f  huippu %.2f  cpu %.1f %%\n", ok ? "  ok  " : "  FAIL", name, rms, pk, cpu);
    if (! dir.empty()) wav (dir + "/" + name + ".wav", L, R, sr);
}

static std::vector<Ev> seq (const std::vector<int>& notes, double step, double gate, int reps = 1, float vel = 0.9f)
{
    std::vector<Ev> ev; double t = 0.05;
    for (int r = 0; r < reps; ++r)
        for (size_t i = 0; i < notes.size(); ++i)
        {
            if (notes[i] >= 0) { ev.push_back ({ t, notes[i], vel * (i % 4 == 0 ? 1.0f : 0.7f), true }); ev.push_back ({ t + step * gate, notes[i], 0, false }); }
            t += step;
        }
    return ev;
}

int main (int argc, char** argv)
{
    const std::string dir = argc > 1 ? argv[1] : "";
    auto chord = [] (std::vector<int> notes, double on, double off, float vel = 0.8f)
    { std::vector<Ev> ev; for (int n : notes) { ev.push_back ({ on, n, vel, true }); ev.push_back ({ off, n, 0, false }); } return ev; };
    auto cat = [] (std::vector<Ev> a, const std::vector<Ev>& b) { a.insert (a.end(), b.begin(), b.end()); std::sort (a.begin(), a.end(), [] (auto& x, auto& y) { return x.t < y.t; }); return a; };
    { // pehmeä matto
        Params p; p.attack = 0.6f; p.release = 1.5f; p.bright = -0.3f; p.spread = 0.4f; p.width = 0.8f; p.spring = 0.3f;
        scene (dir, "01_matto", p, cat (chord ({ 48, 55, 60, 64 }, 0.05, 3.0), chord ({ 45, 52, 57, 64 }, 3.0, 6.0)), 8.0);
    }
    { // vokaalilaulu
        Params p; p.formant = 0.9f; p.vowel = 0; p.attack = 0.08f; p.mono = true; p.glide = 0.06f; p.spread = 0.2f; p.spring = 0.25f;
        scene (dir, "02_vokaali", p, seq ({ 57, 60, 62, 64, 62, 60, 57, 55 }, 0.4, 0.95), 4.0);
    }
    { // kampapyyhkäisy
        Params p; p.combDepth = 0.9f; p.combDensity = 1.5f; p.combRate = 0.15f; p.attack = 0.3f; p.release = 1.0f; p.bright = 0.3f; p.width = 0.7f;
        scene (dir, "03_kampa", p, chord ({ 40, 47, 52 }, 0.05, 6.0), 7.0);
    }
    { // venytetty kello
        Params p; p.stretch = 0.45f; p.attack = 0.002f; p.decay = 1.5f; p.sustain = 0.0f; p.release = 1.5f; p.fade = 0.6f; p.specEnv = 0.6f;
        p.partials = 32; p.spring = 0.3f;
        scene (dir, "04_venytetty_kello", p, seq ({ 72, -1, 79, -1, 76, -1, 84, -1 }, 0.25, 0.4, 2), 5.0);
    }
    { // urut: vain parittomat
        Params p; p.evenOdd = -1.0f; p.bright = 0.2f; p.attack = 0.005f; p.release = 0.08f; p.specEnv = 0; p.sustain = 1.0f;
        scene (dir, "05_urut", p, cat (chord ({ 48, 55, 60 }, 0.05, 1.5), chord ({ 50, 57, 62 }, 1.6, 3.0)), 3.5);
    }
    { // kimaltava kuoro
        Params p; p.shimmer = 0.8f; p.formant = 0.6f; p.vowel = 3.0f; p.attack = 0.8f; p.release = 2.0f; p.spread = 0.6f; p.width = 1.0f; p.spring = 0.4f;
        scene (dir, "06_kimallus", p, chord ({ 53, 60, 65, 69 }, 0.05, 5.0), 8.0);
    }
    { // siirretty (epäharmoninen) basso
        Params p; p.mono = true; p.shift = 37.0f; p.bright = 0.4f; p.attack = 0.003f; p.decay = 0.25f; p.sustain = 0.4f; p.release = 0.1f; p.specEnv = 0.8f; p.spring = 0;
        scene (dir, "07_siirtobasso", p, seq ({ 33, 33, 45, 33, 36, 33, 43, 33 }, 60.0 / 140 / 4, 0.6, 4), 4.0);
    }
    // --- v0.2: suodin, seula, pomppu
    { // suodin: tarkistus, että alipäästö oikeasti leikkaa (kirkkaus suljettuna vs auki)
        auto hiEnergy = [&] (float cutoff) {
            Params p; p.bright = 0.5f; p.cutoff = cutoff; p.attack = 0.001f; p.sustain = 1.0f; p.specEnv = 0;
            Engine e; e.setParams (p); e.prepare (48000); e.noteOn (48, 1.0f);
            std::vector<float> L (24000), R (24000);
            for (int i = 0; i < 24000; i += 64) e.render (&L[(size_t) i], &R[(size_t) i], 64);
            // 20. osasävelen (2,6 kHz) voimakkuus DFT:llä
            const double f20 = 20.0 * 440.0 * std::pow (2.0, (48 - 69) / 12.0);
            double re = 0, im = 0;
            for (int i = 6000; i < 24000; ++i) { re += L[(size_t) i] * std::cos (2 * kPi * f20 * i / 48000.0); im += L[(size_t) i] * std::sin (2 * kPi * f20 * i / 48000.0); }
            return 20 * std::log10 (std::sqrt (re * re + im * im) / 9000.0 + 1e-12); };
        const double open = hiEnergy (20000), closed = hiEnergy (500);
        const bool ok = closed < open - 20; if (! ok) ++fails;
        std::printf ("%s suodin 500 Hz leikkaa 2,6 kHz:n osasäveltä (%.1f -> %.1f dB)\n", ok ? "  ok  " : "  FAIL", open, closed);
    }
    { // formanttipadi: suodin avautuu hitaasti 6 sekunnissa
        Params p; p.formant = 0.8f; p.vowel = 1.0f; p.cutoff = 6000; p.reso = 0.5f; p.filtEnv = 0.7f; p.filtAttack = 6.0f;
        p.attack = 1.0f; p.release = 2.0f; p.spread = 0.5f; p.shimmer = 0.3f; p.width = 0.9f; p.spring = 0.35f; p.bright = 0.3f;
        scene (dir, "08_formanttipadi", p, chord ({ 45, 52, 57, 60 }, 0.05, 8.0), 10.0);
    }
    { // seula: harmoninen arpeggio
        Params p; p.sieveDepth = 1.0f; p.sieveStep = 6.0f; p.sieveRate = 2.0f; p.bright = 0.6f; p.attack = 0.05f; p.release = 1.0f;
        p.width = 0.8f; p.spring = 0.3f;
        scene (dir, "09_seula", p, cat (chord ({ 45, 57 }, 0.05, 3.0), chord ({ 43, 55 }, 3.0, 6.0)), 7.0);
    }
    { // pomppu: pomppiva pallo nykäisee kampaa ja suodinta
        Params p; p.bounce = 1.0f; p.bounceTime = 0.35f; p.bounceElastic = 0.72f; p.cutoff = 900; p.reso = 0.6f; p.combDepth = 0.6f;
        p.combDensity = 2.0f; p.combRate = 0; p.attack = 0.002f; p.decay = 1.5f; p.sustain = 0.5f; p.release = 0.8f; p.bright = 0.4f;
        p.spring = 0.3f;
        scene (dir, "10_pomppu", p, seq ({ 48, -1, -1, -1, 55, -1, -1, -1, 51, -1, -1, -1, 46, -1, -1, -1 }, 0.25, 0.9), 4.5);
    }
    { // kaikuvat iskut: tasaiset kahdeksasosakaiut (Kiihdytys kumoaa kimmoisuuden kiihdytyksen)
        Params p; p.bounce = 1.0f; p.bounceTime = 0.217f; p.bounceElastic = 0.75f; p.bounceAccel = -0.415f; p.bounceRepeats = 7;
        p.bouncePing = 0.6f; p.cutoff = 700; p.reso = 0.65f; p.combDepth = 0.4f; p.combDensity = 2.0f; p.combRate = 0;
        p.attack = 0.003f; p.decay = 0.8f; p.sustain = 0.4f; p.release = 0.5f; p.bright = 0.5f; p.spring = 0.25f;
        scene (dir, "11_kaiut", p, seq ({ 45, -1, -1, -1, -1, -1, -1, -1, 48, -1, -1, -1, -1, -1, -1, -1 }, 0.217, 1.6), 4.5);
        p.bounceShape = kfx::Kaikuverho::porras; p.bounceJitter = 0.4f; p.bouncePing = 1.0f; p.bounceRepeats = 16;
        scene (dir, "12_porras", p, seq ({ 45, -1, -1, -1, -1, -1, -1, -1, 48, -1, -1, -1, -1, -1, -1, -1 }, 0.217, 1.6), 4.5);
        for (int sh = 0; sh < kfx::Kaikuverho::kShapes; ++sh)
        {
            p.bounceShape = sh; p.bounceJitter = 1; p.bounceRepeats = 36; p.bounceAccel = -1; p.bouncePing = 3;
            scene (dir, ("13_muoto" + std::to_string (sh)).c_str(), p, seq ({ 45, 52, 57, 60 }, 0.3, 0.3), 3.0);
        }
    }
    { // stressi: 8 ääntä, kaikki täysillä
        Params p; p.partials = 64; p.shimmer = 1; p.combDepth = 1; p.formant = 1; p.spread = 1; p.bright = 1; p.shift = 400; p.stretch = 1; p.spring = 1;
        std::vector<Ev> ev; for (int i = 0; i < 10; ++i) ev.push_back ({ 0.05 + i * 0.05, 24 + i * 9, 1.0f, true });
        scene (dir, "99_stressi", p, ev, 3.0, 4.0f);
    }
    { // vapautus
        Params p; p.release = 0.3f; p.spring = 0;
        Engine e; e.setParams (p); e.prepare (48000); e.noteOn (60, 1.0f);
        std::vector<float> L (48000), R (48000);
        for (int b = 0; b < 3; ++b) { e.render (L.data(), R.data(), 48000); if (b == 0) e.noteOff (60); }
        const bool ok = e.activeVoices() == 0; if (! ok) ++fails;
        std::printf ("%s vapautus: aktiivisia ääniä %d\n", ok ? "  ok  " : "  FAIL", e.activeVoices());
    }
    std::printf (fails ? "%d VIRHETTÄ\n" : "KAIKKI OK\n", fails);
    return fails ? 1 : 0;
}
