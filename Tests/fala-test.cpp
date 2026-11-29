// fala-test — pasek fali na zywo (EditedView) po "Nagraj od linii" i R.
//
// Zawieszenie (listopad 2026): po pauzie -> "Nagraj od linii" -> R okno
// przestawalo reagowac. Pasek na zywo prosi wtedy o okno 2 x 20 s (1,92 mln
// probek przy 48 kHz), a stary EditedView::render sprawdzal kazda probke
// wobec kazdego wycinka w pamieci: 12 ms przy 5 wycinkach, 88 ms przy 50 —
// przy repaint 30 razy na sekunde watek interfejsu nie mial czasu na wejscie.
//
// Sprawdza: (1) nowy render daje bit w bit to samo co stary, (2) columnPeaks
// daje te same szczyty kolumn co petla w PrompterComponent::drawStrip na
// wyniku render, (3) klatka (60 min nagrania, 50 wycinkow, okno 2 x 20 s)
// miesci sie w budzecie.
//
//   g++ -O2 -std=c++17 -I../Source fala-test.cpp -o /tmp/fala-test && /tmp/fala-test

#include "../Source/DSP/EditedView.h"

#include <chrono>
#include <cstdio>
#include <random>

static int failures = 0;
static void check (bool ok, const char* what) { std::printf ("  %s  %s\n", ok ? "OK  " : "BLAD", what); if (! ok) ++failures; }

// stara wersja (do 11.2026), wzorzec zachowania
static std::vector<float> oldRender (const std::vector<float>& hist, double histStart, double rate,
                                     double now, const tw::EditedView::Spans& spans, double viewSec)
{
    const size_t want = (size_t) std::lround (viewSec * rate);
    std::vector<float> out;
    out.reserve (want);
    tw::EditedView::Spans near;
    for (const auto& sp : spans)
        if (sp.second > histStart && sp.first < now) near.push_back (sp);
    for (size_t k = hist.size(); k-- > 0 && out.size() < want;)
    {
        const double t = histStart + (double) k / rate;
        if (t > now || tw::EditedView::hidden (t, near)) continue;
        out.push_back (hist[k]);
    }
    out.resize (want, 0.0f);
    std::reverse (out.begin(), out.end());
    return out;
}

// petla szczytow z PrompterComponent::drawStrip
static std::vector<float> stripPeaks (const std::vector<float>& view, double histStart, double rate,
                                      double t0, double t1, float width)
{
    const double sr = std::max (1.0, rate);
    std::vector<float> out;
    for (int px = 0; px < (int) width; ++px)
    {
        const double a = t0 + (t1 - t0) * px / width, b = t0 + (t1 - t0) * (px + 1) / width;
        const auto i0 = (long) ((a - histStart) * sr), i1 = (long) ((b - histStart) * sr);
        float pk = 0.0f;
        for (long i = std::max (0L, i0); i < i1 && i < (long) view.size(); ++i)
            pk = std::max (pk, std::abs (view[(size_t) i]));
        out.push_back (pk);
    }
    return out;
}

template <typename F> static double msPer (int reps, F f)
{
    const auto a = std::chrono::steady_clock::now();
    for (int i = 0; i < reps; ++i) f();
    return std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - a).count() / reps;
}

int main()
{
    std::printf ("fala-test\n\n  1. zgodnosc ze stara wersja\n");
    std::mt19937 rng (7);
    std::uniform_real_distribution<float> amp (-1.0f, 1.0f);
    bool same = true, samePeaks = true;
    for (int trial = 0; trial < 300 && same && samePeaks; ++trial)
    {
        const double rate = trial % 3 == 0 ? 48000.0 : trial % 3 == 1 ? 44100.0 : 997.0;
        const double view = 0.5 + (trial % 7);
        const size_t n = (size_t) (rate * (view * (0.3 + (trial % 5) * 0.4)));
        std::vector<float> h (n);
        for (auto& x : h) x = amp (rng);
        const double hs = 100.0 + trial * 0.37;
        const double now = hs + (double) n / rate - (trial % 4 == 0 ? 0.2 : 0.0);
        tw::EditedView::Spans sp;
        std::uniform_real_distribution<double> at (hs - 2.0, now + 1.0), len (0.0, 1.5);
        const int ns = trial % 9;
        for (int i = 0; i < ns; ++i) { const double a = at (rng); sp.push_back ({ a, a + len (rng) }); }
        if (trial % 11 == 0) sp.push_back ({ hs + 0.25, hs + 0.25 });                    // pusty
        if (trial % 13 == 0) sp.push_back ({ hs + 1.0 / rate * 3, hs + 1.0 / rate * 9 }); // na granicy probek
        const auto o = oldRender (h, hs, rate, now, sp, view);
        const auto v = tw::EditedView::render (h, hs, rate, now, sp, view);
        same = same && o == v;
        const double t0 = now - view * (trial % 2 ? 0.5 : 0.9), t1 = t0 + view * 0.5;
        const float width = 300.0f + (float) (trial % 5) * 77.5f;
        samePeaks = samePeaks && stripPeaks (o, now - view, rate, t0, t1, width)
                                  == tw::EditedView::columnPeaks (h, hs, rate, now, sp, view, t0, t1, width);
    }
    check (same, "render: wynik identyczny ze stara wersja (300 losowych przypadkow)");
    check (samePeaks, "columnPeaks: te same szczyty kolumn co drawStrip na render()");

    std::printf ("\n  2. czas klatki (okno 2 x 20 s przy 48 kHz, jak po \"Nagraj od linii\")\n");
    const double rate = 48000.0, span = 20.0;
    for (const double minutes : { 10.0, 60.0 })
        for (const int ns : { 0, 5, 50 })
        {
            const double now = minutes * 60.0, hs = now - 2.0 * span;
            std::vector<float> h ((size_t) (2.0 * span * rate));
            for (auto& x : h) x = amp (rng);
            tw::EditedView::Spans sp;
            for (int i = 0; i < ns; ++i) sp.push_back ({ i * now / ns, i * now / ns + 4.0 });          // przez cale nagranie
            for (int i = 0; i < ns / 5; ++i) sp.push_back ({ hs + i * 3.0, hs + i * 3.0 + 1.5 });      // w oknie
            const double t0 = now + 2.5 - span, t1 = t0 + span;
            const double oldMs = msPer (3, [&] { auto v = oldRender (h, hs, rate, now, sp, 2.0 * span); stripPeaks (v, now - 2 * span, rate, t0, t1, 1200.0f); });
            const double newMs = msPer (20, [&] { tw::EditedView::columnPeaks (h, hs, rate, now, sp, 2.0 * span, t0, t1, 1200.0f); });
            std::printf ("     %2.0f min, %2d wycinkow (+%d w oknie): stara %.2f ms, nowa %.2f ms\n", minutes, ns, ns / 5, oldMs, newMs);
            if (minutes == 60.0 && ns == 50)
                check (newMs < 4.0, "60 min, 50 wycinkow: klatka paska < 4 ms");
        }

    std::printf ("\n%s\n", failures == 0 ? "fala-test: OK" : "fala-test: BLEDY");
    return failures == 0 ? 0 : 1;
}
