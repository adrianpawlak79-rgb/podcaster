/*
    ciecie-miksu-test.cpp — czy ciecie GOTOWEGO miksu (zs::cutRange, przenikanie
    10 ms) daje praktycznie to samo, co miks pocietego SUROWEGO nagrania.

    Od tego zalezy ekran "Posluchaj calosci" (Docs/zespol/decyzje/montaz.md):
    jesli tak — "Wytnij" tnie naraz surowe i gotowy miks, bez liczenia toru
    od nowa; jesli nie — kazde ciecie liczy miks calosci w tle.

    Warunki (zadanie): glosnosc calosci +-0,3 LU, szczyt <= sufit (+0,1 dB
    tolerancji pomiaru jak TakeReview::mixValid), brak stuku na szwie
    (najwiekszy skok probki przy szwie nie wiekszy niz najwiekszy skok
    w calym miksie odniesienia).

    Uzycie: ciecie-miksu-test [nagranie.wav]   (domyslnie /tmp/mowa/mowa-czysta.wav)
*/

#include "../Source/DSP/TakeReview.h"
#include "../Source/DSP/CutEdit.h"
#include "../Source/DSP/Mix/Reference.h"
#include "../Source/Wav.h"

#include <cstdio>
#include <string>
#include <utility>
#include <vector>

static int fails = 0;

static void check (bool ok, const char* what, const std::string& got = {})
{
    std::printf ("  %-5s %-58s %s\n", ok ? "OK" : "ZLE", what, got.c_str());
    if (! ok) ++fails;
}

static std::string num (double v, const char* unit)
{
    char b[64]; std::snprintf (b, sizeof (b), "%.2f%s", v, unit); return b;
}

/** Ciecia od konca, zeby czasy zostaly w osi pierwotnego nagrania. */
static std::vector<float> cutAll (std::vector<float> x, double sr, std::vector<std::pair<double, double>> cuts)
{
    std::sort (cuts.begin(), cuts.end(), [] (auto& a, auto& b) { return a.first > b.first; });
    for (const auto& c : cuts)
    {
        std::vector<float> out;
        if (zs::cutRange (x, sr, c.first, c.second, out)) x = std::move (out);
    }
    return x;
}

static double lufs (const std::vector<float>& x, double sr)
{
    mix::LoudnessMeter m; m.prepare (sr, 1);
    const float* p[1] = { x.data() }; m.process (p, 1, (int) x.size());
    return m.integrated();
}

static double peak (const std::vector<float>& x, double sr)
{
    mix::TruePeak t; t.prepare (sr, 1);
    const float* p[1] = { x.data() }; t.process (p, 1, (int) x.size()); t.finish();
    return t.dbTP();
}

static float maxStep (const std::vector<float>& x, size_t from, size_t to)
{
    float m = 0.0f;
    for (size_t i = std::max<size_t> (1, from); i < std::min (to, x.size()); ++i)
        m = std::max (m, std::abs (x[i] - x[i - 1]));
    return m;
}

int main (int argc, char** argv)
{
    std::printf ("\nCiecie gotowego miksu a miks pocietego nagrania\n"
                 "===============================================\n\n");
    const std::string path = argc > 1 ? argv[1] : "/tmp/mowa/mowa-czysta.wav";
    wavio::Audio in;
    if (! wavio::read (path, in).empty()) { std::printf ("  BLAD  nie moge odczytac %s\n", path.c_str()); return 1; }
    const double sr = in.sampleRate;
    auto src = in.toMono();
    // co najmniej 60 s mowy (powielona), zeby probka 15 s nie byla calym nagraniem
    std::vector<float> raw;
    while ((double) raw.size() / sr < 60.0) raw.insert (raw.end(), src.begin(), src.end());
    const double total = (double) raw.size() / sr;

    zs::TakeReview full;
    full.setTake (raw, sr, {});
    full.run();
    const float ceiling = full.whatIDecided().params.ceilingDbTp;
    const auto& mixedFull = full.mixedAudio();

    // Trzy zestawy ciec: kilka krotkich (przejezyczenia), jedno dlugie
    // (dygresja), poczatek i koniec (cisza i szuranie).
    const std::vector<std::vector<std::pair<double, double>>> sets = {
        { { total * 0.21, total * 0.21 + 1.3 }, { total * 0.47, total * 0.47 + 0.6 }, { total * 0.73, total * 0.73 + 2.1 } },
        { { total * 0.30, total * 0.62 } },
        { { 0.5, 3.0 }, { total - 4.0, total - 0.5 } },
    };
    const char* names[] = { "trzy krotkie ciecia", "jedno dlugie (32% nagrania)", "poczatek i koniec" };

    double worstLu = 0.0;
    for (size_t s = 0; s < sets.size(); ++s)
    {
        std::printf ("%zu. %s\n", s + 1, names[s]);
        const auto cutMix = cutAll (mixedFull, sr, sets[s]);

        zs::TakeReview again;
        again.setTake (cutAll (raw, sr, sets[s]), sr, {});
        again.run();
        const auto& ref = again.mixedAudio();

        const double luA = lufs (cutMix, sr), luB = lufs (ref, sr);
        const double pk = peak (cutMix, sr);
        worstLu = std::max (worstLu, std::abs (luA - luB));
        check (cutMix.size() == ref.size(), "ta sama dlugosc", std::to_string ((long) cutMix.size() - (long) ref.size()));
        check (std::abs (luA - luB) <= 0.3, "glosnosc calosci +-0,3 LU",
               num (luA, " LUFS") + " vs " + num (luB, " LUFS"));
        check (pk <= ceiling + 0.1, "szczyt <= sufit", num (pk, " dBTP") + " / " + num (ceiling, ""));

        // szwy w osi pocietego pliku
        std::vector<double> seams; double removed = 0.0;
        auto sorted = sets[s]; std::sort (sorted.begin(), sorted.end());
        for (const auto& c : sorted) { seams.push_back (c.first - removed); removed += c.second - c.first; }
        const float refStep = maxStep (ref, 0, ref.size());
        float seamStep = 0.0f;
        for (double t : seams)
        {
            const size_t at = (size_t) (t * sr), w = (size_t) (0.02 * sr);
            seamStep = std::max (seamStep, maxStep (cutMix, at > w ? at - w : 0, at + w));
        }
        check (seamStep <= refStep, "brak stuku (skok na szwie <= najwiekszy skok w miksie)",
               num (seamStep, "") + " / " + num (refStep, ""));
    }

    std::printf ("\nNajwieksza roznica glosnosci: %.2f LU\n", worstLu);
    std::printf (fails == 0 ? "\nWszystko OK — ciecie gotowego miksu wystarcza.\n\n"
                            : "\n%d sprawdzen ZLE — ciecie wymaga przeliczenia miksu.\n\n", fails);
    return fails == 0 ? 0 : 1;
}
