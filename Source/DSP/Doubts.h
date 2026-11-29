/*
    Doubts.h — ekran "Posluchaj calosci": gdzie program ma watpliwosci,
    przyciecie ciszy na koncach i przeliczanie czasow po cieciach.
    Bez JUCE (test: Tests/watpliwosci-test.cpp). Nie zmienia dzwieku toru —
    tylko patrzy na probki i liczy czasy.

    ---------------------------------------------------------------------------
    ZNACZNIKI NA FALI (zyczenie Adriana, 29.11)

    Kolory jak lampka nagrania: pomaranczowy = watpliwosc (cicho, glosno,
    szum, dluga cisza, szew poprawki, lampka zmienila kolor), czerwony =
    prawie pewny problem (przester: probki sciete, miks ich nie odtworzy).
    Przester liczymy ta sama regula co Decide::clipNote (#145): co najmniej
    3 probki z rzedu >= 0,985, miejsca dalej niz 0,5 s to osobne miejsca.
*/

#pragma once

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

namespace zs::doubt
{

struct Spot
{
    double from = 0.0, to = 0.0;
    bool   red  = false;      ///< prawie pewny problem (przester)
    std::string why;          ///< jedno zdanie, UTF-8
};

/** Miejsca przesteru: [od, do] w sekundach. */
inline std::vector<std::pair<double, double>> clipSpots (const std::vector<float>& x, double sr)
{
    std::vector<std::pair<double, double>> out;
    if (sr <= 0.0) return out;
    const size_t gap = (size_t) (0.5 * sr);
    int run = 0;
    for (size_t i = 0; i < x.size(); ++i)
    {
        if (std::fabs (x[i]) >= 0.985f) ++run; else run = 0;
        if (run < 3) continue;
        const double t = (double) i / sr;
        if (! out.empty() && i <= (size_t) (out.back().second * sr) + gap) out.back().second = t;
        else out.push_back ({ (double) (i - 2) / sr, t });
    }
    return out;
}

/** Glosnosc ramek po 20 ms w dB (RMS). */
inline std::vector<float> frameDb (const std::vector<float>& x, double sr, double frameSec = 0.02)
{
    std::vector<float> db;
    const size_t n = std::max<size_t> (1, (size_t) (frameSec * sr));
    for (size_t a = 0; a < x.size(); a += n)
    {
        double e = 0.0; const size_t b = std::min (x.size(), a + n);
        for (size_t i = a; i < b; ++i) e += (double) x[i] * x[i];
        db.push_back ((float) (10.0 * std::log10 (e / (double) (b - a) + 1.0e-12)));
    }
    return db;
}

/** Prog "tu ktos mowi": 30 dB pod glosna mowa (95. percentyl ramek), nie nizej niz -60 dBFS. */
inline float speechThreshold (const std::vector<float>& db)
{
    if (db.empty()) return -60.0f;
    std::vector<float> s (db);
    const size_t k = (size_t) (0.95 * (double) (s.size() - 1));
    std::nth_element (s.begin(), s.begin() + (long) k, s.end());
    return std::max (-60.0f, s[k] - 30.0f);
}

/** Cisza na poczatku i koncu (s). Mowa = 3 ramki z rzedu nad progiem (pojedynczy stuk sie nie liczy). */
inline void edgeSilence (const std::vector<float>& x, double sr, double& lead, double& trail)
{
    lead = trail = 0.0;
    const double f = 0.02;
    const auto db = frameDb (x, sr, f);
    if (db.empty()) return;
    const float thr = speechThreshold (db);
    const int need = 3;
    int first = -1, last = -1, run = 0;
    for (int i = 0; i < (int) db.size(); ++i)
    {
        run = db[(size_t) i] > thr ? run + 1 : 0;
        if (run == need) { first = i - need + 1; break; }
    }
    run = 0;
    for (int i = (int) db.size() - 1; i >= 0; --i)
    {
        run = db[(size_t) i] > thr ? run + 1 : 0;
        if (run == need) { last = i + need - 1; break; }
    }
    if (first < 0 || last < first) { lead = 0.0; trail = 0.0; return; }   // same cisza: nic nie ruszamy
    const double total = (double) x.size() / sr;
    lead  = first * f;
    trail = std::max (0.0, total - (last + 1) * f);
}

/** Ile wyciac z poczatku i z konca: tylko cisza dluzsza niz minSec, zostaje keepSec. */
struct EdgeTrim { double head = 0.0, tail = 0.0; bool any() const { return head > 0.0 || tail > 0.0; } };
inline EdgeTrim edgeTrim (const std::vector<float>& x, double sr, double minSec = 1.5, double keepSec = 0.5)
{
    double lead = 0.0, trail = 0.0;
    edgeSilence (x, sr, lead, trail);
    EdgeTrim t;
    if (lead > minSec)  t.head = lead - keepSec;
    if (trail > minSec) t.tail = trail - keepSec;
    return t;
}

/** Dlugie przerwy w srodku nagrania (nie na koncach): [od, do]. */
inline std::vector<std::pair<double, double>> longPauses (const std::vector<float>& x, double sr, double minSec = 4.0)
{
    std::vector<std::pair<double, double>> out;
    const double f = 0.02;
    const auto db = frameDb (x, sr, f);
    if (db.empty()) return out;
    const float thr = speechThreshold (db);
    double lead = 0.0, trail = 0.0;
    edgeSilence (x, sr, lead, trail);
    const double total = (double) x.size() / sr;
    int start = -1;
    for (int i = 0; i <= (int) db.size(); ++i)
    {
        const bool quiet = i < (int) db.size() && db[(size_t) i] <= thr;
        if (quiet && start < 0) start = i;
        if (! quiet && start >= 0)
        {
            const double a = start * f, b = i * f;
            if (b - a >= minSec && a > lead + 0.01 && b < total - trail - 0.01) out.push_back ({ a, b });
            start = -1;
        }
    }
    return out;
}

/** Czas po wycieciu [from, to): pozniejsze przesuwaja sie, srodek trafia na szew. */
inline double afterCut (double t, double from, double to)
{
    if (t >= to) return t - (to - from);
    if (t > from) return from;
    return t;
}

/** Laczy sasiednie miejsca (blizej niz gapSec) w jedno; czerwone wygrywa. */
inline std::vector<Spot> merge (std::vector<Spot> s, double gapSec = 1.0)
{
    std::sort (s.begin(), s.end(), [] (const Spot& a, const Spot& b) { return a.from < b.from; });
    std::vector<Spot> out;
    for (auto& x : s)
    {
        if (! out.empty() && x.from <= out.back().to + gapSec)
        {
            auto& y = out.back();
            y.to = std::max (y.to, x.to);
            if (x.red && ! y.red) { y.red = true; y.why = x.why; }
            else if (x.red == y.red && y.why.find (x.why) == std::string::npos && y.why.size() < 160)
                y.why += " " + x.why;
            continue;
        }
        out.push_back (x);
    }
    return out;
}

/** Odsluch miejsca: od 2 s przed do 2 s po (w granicach nagrania). */
inline std::pair<double, double> listenWindow (const Spot& s, double total, double padSec = 2.0)
{
    return { std::max (0.0, s.from - padSec), std::min (total, s.to + padSec) };
}

//==============================================================================
/* Lampka w trakcie nagrania: zmiany koloru do pliku obok nagrania
   (<nagranie>.lampka.txt), bo Recorder ich nie zapisuje. Wiersz:
   "sekunda<TAB>stan<TAB>zdanie" (stan 1 powtorz, 2 popraw, 3 stop). */
struct LampMark { double sec = 0.0; int state = 0; std::string msg; };

inline std::string lampToText (const std::vector<LampMark>& m)
{
    std::string s;
    char b[48];
    for (const auto& x : m)
    {
        std::snprintf (b, sizeof (b), "%.3f\t%d\t", x.sec, x.state);
        std::string msg = x.msg;
        std::replace (msg.begin(), msg.end(), '\n', ' ');
        std::replace (msg.begin(), msg.end(), '\t', ' ');
        s += b + msg + "\n";
    }
    return s;
}

inline std::vector<LampMark> lampFromText (const std::string& t)
{
    std::vector<LampMark> out;
    size_t a = 0;
    while (a < t.size())
    {
        size_t e = t.find ('\n', a); if (e == std::string::npos) e = t.size();
        const std::string line = t.substr (a, e - a);
        a = e + 1;
        const size_t t1 = line.find ('\t'); if (t1 == std::string::npos) continue;
        const size_t t2 = line.find ('\t', t1 + 1); if (t2 == std::string::npos) continue;
        LampMark m;
        char* end = nullptr;
        m.sec = std::strtod (line.c_str(), &end);
        if (end == line.c_str() || ! std::isfinite (m.sec) || m.sec < 0.0) continue;
        m.state = std::atoi (line.c_str() + t1 + 1);
        if (m.state < 1 || m.state > 3) continue;
        m.msg = line.substr (t2 + 1);
        if (! m.msg.empty() && m.msg.back() == '\r') m.msg.pop_back();
        out.push_back (m);
    }
    return out;
}

} // namespace zs::doubt
