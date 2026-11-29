/*
    cisza-test.cpp — "Sprawdz cisze (3 s)" z karty "Przed nagraniem" (QuietCheck.h).

    Miernik w Recorder.h trzyma szczyt bloku z karty z wygladzaniem
    (narasta od razu, opada 0,82/0,18). Tu ten sam miernik dostaje szum
    o znanym RMS i sprawdzamy, co powie QuietCheck.

        g++ -O2 -std=c++17 -I../Source cisza-test.cpp -o cisza-test && ./cisza-test
*/

#include "../Source/QuietCheck.h"

#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

static int bad = 0;
static void ok (bool c, const char* what) { std::printf ("  %s  %s\n", c ? "OK  " : "ZLE ", what); if (! c) ++bad; }

/** Odczyty miernika co 1/30 s dla szumu o danym RMS (dBFS); click: jedno
    glosne stukniecie w srodku. */
static std::vector<float> meter (double rmsDb, int block, double seconds, bool click = false, unsigned seed = 7)
{
    std::mt19937 r (seed);
    std::normal_distribution<float> n (0.0f, 1.0f);
    const double sigma = std::pow (10.0, rmsDb / 20.0);
    const int perTick = 1600;          // 48000 / 30
    float level = 0.0f; int count = 0;
    std::vector<float> out;
    const int blocks = (int) (48000.0 * seconds / block);
    for (int b = 0; b < blocks; ++b)
    {
        float peak = 0.0f;
        for (int i = 0; i < block; ++i) peak = std::max (peak, std::fabs ((float) (n (r) * sigma)));
        if (click && b == blocks / 2) peak = 0.5f;
        level = peak > level ? peak : level * 0.82f + peak * 0.18f;
        count += block;
        if (count >= perTick) { count -= perTick; out.push_back (level); }
    }
    return out;
}

static zs::QuietCheck::Result check (const std::vector<float>& m)
{
    zs::QuietCheck q; q.start();
    for (float v : m) q.add (v, 1.0 / 30.0);
    return q.state();
}

int main()
{
    using R = zs::QuietCheck::Result;
    std::printf ("cisza-test: prog %.0f dBFS RMS = %.0f dBFS na mierniku\n",
                 zs::QuietCheck::limitRmsDb, zs::QuietCheck::limitMeterDb());

    // pomiar, z ktorego wzial sie meterCrestDb = 11 dB
    for (int block : { 256, 480, 512, 1024 })
    {
        const double med = zs::QuietCheck::medianDb (meter (-50.0, block, 3.0));
        std::printf ("    szum -50 dBFS RMS, blok %4d: mediana miernika %.1f dBFS (+%.1f dB)\n", block, med, med + 50.0);
        ok (std::abs (med + 50.0 - zs::QuietCheck::meterCrestDb) < 1.5, "szczyt miernika ok. 11 dB nad RMS szumu");
    }

    ok (check (meter (-70.0, 512, 3.2)) == R::Quiet, "cichy pokoj (-70 dBFS) — cicho");
    ok (check (meter (-58.0, 512, 3.2)) == R::Quiet, "dobry pokoj z kreatora (-58 dBFS) — cicho");
    ok (check (meter (-44.0, 512, 3.2)) == R::Noisy, "tlo -44 dBFS (telewizor za sciana) — slysze tlo");
    ok (check (meter (-35.0, 1024, 3.2)) == R::Noisy, "glosne tlo -35 dBFS — slysze tlo");
    ok (check (meter (-65.0, 512, 3.2, true)) == R::Quiet, "jedno stukniecie w ciszy nie psuje wyniku");

    {   // przed uplywem 3 s nie ma wyniku
        zs::QuietCheck q; q.start();
        const auto m = meter (-40.0, 512, 2.0);
        for (float v : m) q.add (v, 1.0 / 30.0);
        ok (q.listening(), "po 2 s jeszcze slucha");
        ok (std::abs (q.backgroundRmsDb() + 40.0) < 2.0, "tlo przeliczone na RMS (ok. -40 dBFS)");
    }
    {   // ciagly pomiar przed startem (karta ukryta)
        zs::BackgroundWatch w;
        for (float v : meter (-70.0, 512, 4.0)) w.add (v, 1.0 / 30.0);
        ok (! w.noisy(), "ciagly pomiar: cicho");
        for (float v : meter (-40.0, 512, 4.0, false, 9)) w.add (v, 1.0 / 30.0);
        ok (w.noisy(), "ciagly pomiar: po wlaczeniu telewizora — podpowiedz");
        w.reset();
        ok (! w.noisy(), "po wyzerowaniu: nic, dopoki nie minie 3 s");
    }

    std::printf (bad == 0 ? "cisza-test: wszystko OK\n" : "cisza-test: %d ZLE\n", bad);
    return bad == 0 ? 0 : 1;
}
