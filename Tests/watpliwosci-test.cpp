/*
    watpliwosci-test.cpp — Source/DSP/Doubts.h: przester, dlugie przerwy,
    cisza na koncach (przyciecie przed miksem), laczenie miejsc, czasy po
    cieciu i zapis zmian lampki (.lampka.txt).
*/

#include "../Source/DSP/Doubts.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

using namespace zs::doubt;
static int fails = 0;

static void check (bool ok, const char* what, const std::string& got = {})
{
    std::printf ("  %-5s %-58s %s\n", ok ? "OK" : "ZLE", what, got.c_str());
    if (! ok) ++fails;
}
static std::string n2 (double v) { char b[32]; std::snprintf (b, sizeof (b), "%.2f", v); return b; }

/** "Mowa": szum modulowany sylabami od a do b sekund. */
static void speech (std::vector<float>& x, double sr, double a, double b, float amp = 0.2f)
{
    uint32_t seed = 12345u;
    for (size_t i = (size_t) (a * sr); i < (size_t) (b * sr) && i < x.size(); ++i)
    {
        seed = seed * 1664525u + 1013904223u;
        const float r = (float) ((int) (seed >> 9) - (1 << 22)) / (float) (1 << 22);
        const float syl = 0.6f + 0.4f * (float) std::sin (2.0 * 3.14159265358979 * 4.0 * (double) i / sr);
        x[i] += amp * syl * r;
    }
}

int main()
{
    std::printf ("watpliwosci-test\n");
    const double sr = 48000.0;

    std::printf ("1. Cisza na koncach\n");
    {
        std::vector<float> x ((size_t) (20.0 * sr), 0.0003f);
        speech (x, sr, 3.2, 17.0);
        double lead = 0, trail = 0; edgeSilence (x, sr, lead, trail);
        check (std::abs (lead - 3.2) < 0.05, "cisza na poczatku 3,2 s", n2 (lead));
        check (std::abs (trail - 3.0) < 0.05, "cisza na koncu 3,0 s", n2 (trail));
        const auto t = edgeTrim (x, sr);
        check (std::abs (t.head - 2.7) < 0.05 && std::abs (t.tail - 2.5) < 0.05, "przyciecie zostawia 0,5 s", n2 (t.head) + " / " + n2 (t.tail));
        std::vector<float> y ((size_t) (10.0 * sr), 0.0003f);
        speech (y, sr, 1.2, 9.0);
        check (! edgeTrim (y, sr).any(), "1,2 s i 1,0 s ciszy: bez przyciecia");
        std::vector<float> z ((size_t) (5.0 * sr), 0.0f);
        check (! edgeTrim (z, sr).any(), "same cisza: nic nie ruszamy");
        x[(size_t) (1.0 * sr)] = 0.9f;   // pojedynczy stuk w ciszy nie jest poczatkiem mowy
        edgeSilence (x, sr, lead, trail);
        check (std::abs (lead - 3.2) < 0.05, "stuk w ciszy nie przesuwa poczatku", n2 (lead));
    }

    std::printf ("1b. Cisza na koncach z telewizorem w tle (raport audio 29.11, W3)\n");
    {
        // "telewizor": inna mowa przez cale nagranie, ok. 20 dB pod glosem
        // (szczyty ramek -35 dBFS, mowa -17 dBFS), 4 s przed i 6 s po mowie
        const double len = 30.0;
        std::vector<float> x ((size_t) (len * sr), 0.0f);
        uint32_t seed = 777u;
        for (size_t i = 0; i < x.size(); ++i)
        {
            seed = seed * 1664525u + 1013904223u;
            const float r = (float) ((int) (seed >> 9) - (1 << 22)) / (float) (1 << 22);
            const double t = (double) i / sr;
            const double syl = std::max (0.0, std::sin (2.0 * 3.14159265358979 * 3.1 * t)) * (0.5 + 0.5 * std::sin (2.0 * 3.14159265358979 * 0.37 * t));
            x[i] = 0.035f * (float) syl * r;
        }
        speech (x, sr, 4.0, 24.0);
        double lead = 0, trail = 0; edgeSilence (x, sr, lead, trail);
        const auto t = edgeTrim (x, sr);
        check (t.head > 3.0 && t.head < 3.6, "4 s telewizora przed mowa: przyciete do ok. 0,5 s", n2 (t.head) + " (cisza " + n2 (lead) + ")");
        check (t.tail > 5.0 && t.tail < 5.6, "6 s telewizora po mowie: przyciete do ok. 0,5 s", n2 (t.tail) + " (cisza " + n2 (trail) + ")");
        // cichszy ciag tuz przy mowie (oddech, wybrzmienie) zostaje
        std::vector<float> y ((size_t) (12.0 * sr), 0.0003f);
        speech (y, sr, 3.0, 9.0);
        speech (y, sr, 2.6, 2.85, 0.04f);   // oddech 0,15 s przed slowem, 14 dB ciszej
        edgeSilence (y, sr, lead, trail);
        check (std::abs (lead - 2.6) < 0.05, "oddech tuz przed pierwszym slowem nalezy do mowy", n2 (lead));
    }

    std::printf ("2. Przester i dlugie przerwy\n");
    {
        std::vector<float> x ((size_t) (30.0 * sr), 0.0003f);
        speech (x, sr, 1.0, 10.0); speech (x, sr, 15.0, 29.0);
        for (int k : { 0, 1, 2, 3 }) x[(size_t) (5.0 * sr) + k] = 0.99f;
        for (int k : { 0, 1, 2, 3 }) x[(size_t) (5.2 * sr) + k] = -0.99f;
        for (int k : { 0, 1, 2 })    x[(size_t) (20.0 * sr) + k] = 1.0f;
        x[(size_t) (25.0 * sr)] = 1.0f; x[(size_t) (25.0 * sr) + 1] = 1.0f;   // 2 probki: nie przester
        const auto c = clipSpots (x, sr);
        check (c.size() == 2, "dwa miejsca przesteru (5,0-5,2 sklejone)", std::to_string (c.size()));
        check (c.size() == 2 && std::abs (c[0].first - 5.0) < 0.01 && std::abs (c[1].first - 20.0) < 0.01, "w 5 s i 20 s");
        const auto p = longPauses (x, sr);
        check (p.size() == 1 && std::abs (p[0].first - 10.0) < 0.05 && std::abs (p[0].second - 15.0) < 0.05,
               "przerwa 10-15 s", p.empty() ? "brak" : n2 (p[0].first) + "-" + n2 (p[0].second));
        check (longPauses (x, sr, 6.0).empty(), "krotsza niz prog: nie liczy sie");
    }

    std::printf ("3. Laczenie, okno odsluchu, czasy po cieciu\n");
    {
        std::vector<Spot> s = { { 10.0, 10.5, false, "Za cicho." }, { 11.0, 11.2, true, "Przester." },
                                { 30.0, 31.0, false, "Szew poprawki." } };
        const auto m = merge (s);
        check (m.size() == 2 && m[0].red && m[0].to == 11.2, "blisko siebie: jedno miejsce, czerwone wygrywa");
        const auto w = listenWindow (m[1], 32.0);
        check (w.first == 28.0 && w.second == 32.0, "2 s przed i po, w granicach nagrania", n2 (w.first) + "-" + n2 (w.second));
        check (afterCut (20.0, 5.0, 8.0) == 17.0 && afterCut (6.0, 5.0, 8.0) == 5.0 && afterCut (4.0, 5.0, 8.0) == 4.0,
               "po wycieciu 5-8 s: 20->17, 6->5 (szew), 4->4");
    }

    std::printf ("4. Zapis lampki\n");
    {
        std::vector<LampMark> m = { { 12.5, 1, "Za cicho — podejdź bliżej." }, { 40.0, 3, "Przester\tstop" } };
        const auto back = lampFromText (lampToText (m) + "zly wiersz\n-1\t2\tx\n");
        check (back.size() == 2 && back[0].state == 1 && std::abs (back[0].sec - 12.5) < 1e-6
               && back[0].msg == m[0].msg && back[1].msg == "Przester stop", "w obie strony, zle wiersze pominiete");
    }

    std::printf (fails == 0 ? "\nWSZYSTKO OK\n" : "\nBLEDY: %d\n", fails);
    return fails == 0 ? 0 : 1;
}
