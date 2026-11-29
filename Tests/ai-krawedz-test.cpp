/*
    ai-krawedz-test.cpp — usuwanie tla (AI, RNNoise) na krawedzi i jego
    skutki uboczne (raport audio 29.11: B1, W1, W2, drobne: true peak).

    Material: kazdy glos (argv[2..]) z wydluzonymi pauzami (jak ai-tlo-test),
    "telewizor" (argv[1]) 25 i 30 dB pod mowa, szum pokoju 50 dB pod mowa.
    Poziomy wzgledem RMS aktywnej mowy (ramki 10 ms ponad 5 % szczytu),
    jak w pomiarach inzyniera (/tmp/audio-audyt/gen.py).

    Sprawdza:
      1. automat wlacza AI przy telewizorze -25 i -30 dB (Studyjny, Mocny),
         a nie przy cichym pokoju (50 dB) i w Delikatnym,
      2. koncowki slow po calym torze z AI (telewizor -25, Studyjny):
         ostatnie 80 ms segmentu mowy wzgledem jego srodka, wyjscie wobec
         wejscia — ciszej o ponad 6 dB najwyzej 1 slowo na 40 (razem),
      3. pauzy po AI to nie cisza cyfrowa: mediana ramek pauz -75..-60 dBFS,
         i tlo w pauzach nadal nizej niz w torze bez AI,
      4. true peak po miksie najwyzej -1,05 dBTP (sufit -1, zapas 0,1).

    Kompilacja: g++ ... ai-krawedz-test.cpp $(bash rnnoise-lib.sh /tmp/zs-rnnoise)
    Wywolanie: ai-krawedz-test telewizor-48k.wav glos1-48k.wav [glos2 ...]
    (CI: espeak pl+klatt; pomiar na prawdziwych glosach w opisie commita.)
*/

#include "../Source/DSP/TakeReview.h"
#include "../Source/Wav.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <random>
#include <string>
#include <vector>

static int fails = 0;
static void check (bool ok, const std::string& what, const std::string& got = {})
{
    std::printf ("  %-5s %-66s %s\n", ok ? "OK" : "ZLE", what.c_str(), got.c_str());
    if (! ok) ++fails;
}
static std::string f1 (double v) { char b[32]; std::snprintf (b, sizeof b, "%.1f", v); return b; }
static std::string f2 (double v) { char b[32]; std::snprintf (b, sizeof b, "%.2f", v); return b; }

static std::vector<double> blocksDb (const std::vector<float>& x, size_t n)
{
    std::vector<double> e;
    for (size_t i = 0; i + n <= x.size(); i += n)
    {
        double s = 0; for (size_t k = 0; k < n; ++k) s += (double) x[i + k] * x[i + k];
        e.push_back (10.0 * std::log10 (s / (double) n + 1e-20));
    }
    return e;
}

static double activeRms (const std::vector<float>& x)
{
    std::vector<double> r;
    for (size_t i = 0; i + 480 <= x.size(); i += 480)
    {
        double s = 0; for (size_t k = 0; k < 480; ++k) s += (double) x[i + k] * x[i + k];
        r.push_back (std::sqrt (s / 480.0));
    }
    double mx = 0; for (double v : r) mx = std::max (mx, v);
    double s = 0; size_t n = 0;
    for (double v : r) if (v > 0.05 * mx) { s += v * v; ++n; }
    return std::sqrt (s / (double) std::max<size_t> (1, n));
}

/** Glos z wydluzonymi pauzami (1,2 s po kazdych 150 ms ciszy), jak ai-tlo-test. */
static std::vector<float> withPauses (const std::vector<float>& v0, double sr)
{
    const size_t blk = (size_t) (0.05 * sr);
    const auto e = blocksDb (v0, blk);
    double mx = -200; for (double x : e) mx = std::max (mx, x);
    std::vector<float> voice ((size_t) (0.5 * sr), 0.0f);
    size_t quietRun = 0;
    for (size_t b = 0; b < e.size(); ++b)
    {
        voice.insert (voice.end(), v0.begin() + (long) (b * blk), v0.begin() + (long) ((b + 1) * blk));
        if (e[b] < mx - 35.0) ++quietRun; else quietRun = 0;
        if (quietRun == 3) voice.insert (voice.end(), (size_t) (1.2 * sr), 0.0f);
    }
    voice.insert (voice.end(), (size_t) (1.0 * sr), 0.0f);
    return voice;
}

struct Masks { std::vector<char> speech, pause; };
/** Ramki 20 ms czystego glosu: mowa = ponad 95. percentyl - 35 dB, pauza = 300 ms od mowy. */
static Masks masks (const std::vector<float>& voice, size_t f20)
{
    const auto r = blocksDb (voice, f20);
    auto s = r; std::nth_element (s.begin(), s.begin() + (long) (s.size() * 95 / 100), s.end());
    const double pk = s[s.size() * 95 / 100];
    Masks m; m.speech.resize (r.size()); m.pause.resize (r.size());
    for (size_t i = 0; i < r.size(); ++i) m.speech[i] = r[i] > pk - 35.0;
    for (size_t i = 0; i < r.size(); ++i)
    {
        bool near = false;
        for (long k = (long) i - 15; k <= (long) i + 15; ++k)
            if (k >= 0 && k < (long) r.size() && m.speech[(size_t) k]) near = true;
        m.pause[i] = ! near;
    }
    return m;
}

static double rmsDb (const std::vector<float>& x, size_t a, size_t b)
{
    double s = 0; b = std::min (b, x.size());
    for (size_t i = a; i < b; ++i) s += (double) x[i] * x[i];
    return 10.0 * std::log10 (s / (double) std::max<size_t> (1, b - a) + 1e-20);
}

/** Koncowki: segment mowy >= 160 ms, po nim >= 100 ms ciszy; (wyjscie: koniec - srodek) - (wejscie: to samo). */
static std::vector<double> tails (const std::vector<float>& in, const std::vector<float>& out, const Masks& m, size_t f20)
{
    std::vector<double> d;
    const auto& sp = m.speech; const size_t n = 4;
    for (size_t i = 0; i < sp.size();)
    {
        if (! sp[i]) { ++i; continue; }
        size_t j = i; while (j < sp.size() && sp[j]) ++j;
        bool quietAfter = j + 5 < sp.size();
        for (size_t k = j; quietAfter && k < j + 5; ++k) if (sp[k]) quietAfter = false;
        if (j - i >= 8 && quietAfter)
        {
            const auto rel = [&] (const std::vector<float>& x)
            { return rmsDb (x, (j - n) * f20, j * f20) - rmsDb (x, i * f20, (j - n) * f20); };
            d.push_back (rel (out) - rel (in));
        }
        i = j;
    }
    return d;
}

static double meanDb (const std::vector<float>& y, const std::vector<char>& m, size_t f20)
{
    const auto e = blocksDb (y, f20);
    double s = 0; size_t n = 0;
    for (size_t b = 0; b < m.size() && b < e.size(); ++b) if (m[b]) { s += std::pow (10.0, e[b] / 10.0); ++n; }
    return 10.0 * std::log10 (s / (double) std::max<size_t> (1, n) + 1e-30);
}
static double medianDb (const std::vector<float>& y, const std::vector<char>& m, size_t f20)
{
    const auto e = blocksDb (y, f20);
    std::vector<double> v;
    for (size_t b = 0; b < m.size() && b < e.size(); ++b) if (m[b]) v.push_back (e[b]);
    if (v.empty()) return -200.0;
    std::nth_element (v.begin(), v.begin() + (long) (v.size() / 2), v.end());
    return v[v.size() / 2];
}

int main (int argc, char** argv)
{
    if (argc < 3) { std::printf ("uzycie: ai-krawedz-test telewizor.wav glos.wav [glos2.wav ...]\n"); return 1; }
    if (! mix::ai::available()) { std::printf ("  BLAD  test zbudowany bez RNNoise (-DZS_RNNOISE=1 librnnoise.a)\n"); return 1; }
    wavio::Audio ta;
    if (! wavio::read (argv[1], ta).empty() || (int) ta.sampleRate != 48000) { std::printf ("  BLAD  telewizor: brak pliku albo nie 48 kHz\n"); return 1; }
    const double sr = 48000.0;
    const auto tv0 = ta.toMono();
    const double tvRms = activeRms (tv0);
    const size_t f20 = (size_t) (0.02 * sr);
    using St = mix::Decide::Style;

    size_t tailsBad = 0, tailsAll = 0;
    for (int g = 2; g < argc; ++g)
    {
        wavio::Audio va;
        if (! wavio::read (argv[g], va).empty() || (int) va.sampleRate != 48000) { std::printf ("  BLAD  %s: brak pliku albo nie 48 kHz\n", argv[g]); ++fails; continue; }
        const auto voice = withPauses (va.toMono(), sr);
        const double S = activeRms (voice);
        std::mt19937 rng (7); std::normal_distribution<float> nd (0.0f, 1.0f);
        std::vector<float> room (voice.size());
        for (auto& r : room) r = (float) (S * std::pow (10.0, -50.0 / 20.0)) * nd (rng);
        const auto mixTv = [&] (double belowDb)
        {
            std::vector<float> y (voice.size());
            const float k = (float) (S * std::pow (10.0, -belowDb / 20.0) / tvRms);
            for (size_t i = 0; i < y.size(); ++i) y[i] = voice[i] + k * tv0[i % tv0.size()] + room[i];
            return y;
        };
        const auto tv25 = mixTv (25.0), tv30 = mixTv (30.0);
        std::vector<float> quiet (voice.size());
        for (size_t i = 0; i < quiet.size(); ++i) quiet[i] = voice[i] + room[i];

        const char* name = std::strrchr (argv[g], '/') ? std::strrchr (argv[g], '/') + 1 : argv[g];
        std::printf ("%s (%.1f s)\n", name, voice.size() / sr);

        // ---- 1. kiedy wlaczone ----------------------------------------------
        for (auto st : { St::Delikatny, St::Studyjny, St::Mocny })
        {
            auto w = zs::TakeReview::podcastWish(); w.style = st;
            const bool want = st != St::Delikatny;
            const std::string sn = mix::Decide::styleName (st);
            for (auto* c : { &tv25, &tv30 })
            {
                const auto d = mix::Decide::listen (*c, sr, w);
                check (d.params.useAiDenoise == want,
                       std::string ("telewizor ") + (c == &tv25 ? "-25" : "-30") + " dB: AI " + (want ? "wlaczone, " : "wylaczone, ") + sn,
                       "pauzy " + f1 (d.speechDb - std::max (d.noiseFloorDb, d.pauseDb)) + " dB pod mowa");
            }
            const auto dq = mix::Decide::listen (quiet, sr, w);
            check (! dq.params.useAiDenoise, "cichy pokoj (50 dB): AI wylaczone, " + sn,
                   "pauzy " + f1 (dq.speechDb - std::max (dq.noiseFloorDb, dq.pauseDb)) + " dB pod mowa");
        }

        // ---- 2-4. caly tor z AI i bez -----------------------------------------
        const auto m = masks (voice, f20);
        auto w = zs::TakeReview::podcastWish(); w.style = St::Studyjny;
        mix::Tweaks noAi; noAi.off[(size_t) mix::Stage::TloAI] = true;
        zs::TakeReview a, b;
        a.setTake (tv25, sr, {}); b.setTake (tv25, sr, {});
        a.run (w, {}, 0.0); b.run (w, noAi, 0.0);
        const auto& ya = a.mixedAudio(); const auto& yb = b.mixedAudio();
        check (a.whatIDid().aiDenoised, "AI zadzialalo (telewizor -25, Studyjny)");

        const auto d = tails (tv25, ya, m, f20);
        size_t bad = 0; double worst = 0;
        for (double v : d) { if (v < -6.0) ++bad; worst = std::min (worst, v); }
        tailsBad += bad; tailsAll += d.size();
        std::printf ("  ..    koncowki > 6 dB ciszej niz na wejsciu: %zu/%zu, najgorsza %.1f dB\n", bad, d.size(), worst);

        const double pa = medianDb (ya, m.pause, f20);
        check (pa > -75.0 && pa < -60.0, "pauzy po AI: mediana -75..-60 dBFS (powietrze, nie cisza cyfrowa)", f1 (pa) + " dBFS");
        const double ra = meanDb (ya, m.pause, f20) - meanDb (ya, m.speech, f20);
        const double rb = meanDb (yb, m.pause, f20) - meanDb (yb, m.speech, f20);
        check (rb - ra > 2.0, "tlo w pauzach nizej niz bez AI (srednia)", f1 (rb - ra) + " dB");
        for (auto* r : { &a, &b })
            check (r->whatIDid().peakAfter <= -1.05, std::string ("true peak <= -1,05 dBTP (") + (r == &a ? "z AI" : "bez AI") + ")",
                   f2 (r->whatIDid().peakAfter) + " dBTP");
    }

    check (tailsBad * 40 <= std::max<size_t> (tailsAll, 40),
           "koncowki: najwyzej 1 na 40 slow ciszej o ponad 6 dB",
           std::to_string (tailsBad) + "/" + std::to_string (tailsAll));

    std::printf (fails ? "\nBLEDY: %d\n" : "\nWszystko OK\n", fails);
    return fails ? 1 : 0;
}
