/*
    EditedView.h — fala tak, jak bedzie wygladac PO cieciach (widok, nie plik).

    Adrian 13.10, test z R: po "Czytaj" chcial widziec "nadpisanie" — jak w
    DAW przy punch-in: nowe czytanie pojawia sie od miejsca ciecia, w miejscu
    pomylki. Plik jest ciety dopiero po zatrzymaniu (Punch.h); tu tylko
    pokazujemy ostatnie sekundy z pominieciem odcinkow, ktore wypadna.

    Czas widoku: koniec widoku = "teraz", a kazdy wczesniejszy moment jest
    przesuniety w prawo o dlugosc wycietych odcinkow miedzy nim a "teraz".

    Bez JUCE — testy: Tests/preroll-test.cpp (sekcja 1e), Tests/fala-test.cpp
    (zgodnosc ze stara wersja i czas klatki).
*/

#pragma once

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace tw
{

struct EditedView
{
    using Spans = std::vector<std::pair<double, double>>;   ///< [od, do) w czasie nagrania

    static bool hidden (double t, const Spans& spans)
    {
        for (const auto& s : spans)
            if (t >= s.first && t < s.second) return true;
        return false;
    }

    /** Ile z (t, teraz] wypadnie. */
    static double removedAfter (double t, double now, const Spans& spans)
    {
        double sum = 0.0;
        for (const auto& s : spans)
        {
            const double a = std::max (s.first, t), b = std::min (s.second, now);
            if (b > a) sum += b - a;
        }
        return sum;
    }

    /** Czas w nagraniu -> czas w widoku (widok konczy sie na "teraz"). */
    static double toView (double t, double now, const Spans& spans) { return t + removedAfter (t, now, spans); }

    /** Czas w nagraniu -> czas w czystym pliku (po wszystkich wycieciach przed t).
        Odcinki moga na siebie zachodzic (R dwa razy w tym samym wersie) — liczy
        sie ich suma zbiorow, tak jak w Punch::plan. Podklad muzyczny gra od tej
        pozycji: muzyka jest nieruszalna, wiec glos ma lezec tam, gdzie po
        cieciach wypadnie (Adrian 24.10). */
    static double editedTime (double t, Spans spans)
    {
        std::sort (spans.begin(), spans.end());
        double removed = 0.0, coveredTo = -1.0e300;
        for (const auto& s : spans)
        {
            const double a = std::max (s.first, coveredTo), b = std::min (s.second, t);
            if (b > a) removed += b - a;
            coveredTo = std::max (coveredTo, s.second);
        }
        return t - removed;
    }

    /** Odcinki probek pamieci [k0, k1), ktore zostaja w widoku: do "teraz" i
        poza wycinkami. Granice liczone tym samym wyrazeniem co dawniej dla
        kazdej probki (t = histStart + k / rate), wiec wynik jest identyczny,
        ale praca nie zalezy od liczby probek razy liczby wycinkow. */
    using Runs = std::vector<std::pair<size_t, size_t>>;
    static Runs keptRuns (size_t n, double histStart, double rate, double now, const Spans& spans)
    {
        const auto tAt = [&] (size_t k) { return histStart + (double) k / rate; };
        // pierwszy k, dla ktorego pred(k) == true (pred monotoniczny)
        const auto first = [&] (auto pred)
        {
            size_t lo = 0, hi = n;
            while (lo < hi) { const size_t m = lo + (hi - lo) / 2; if (pred (tAt (m))) hi = m; else lo = m + 1; }
            return lo;
        };
        const size_t end = first ([&] (double t) { return t > now; });
        std::vector<std::pair<size_t, size_t>> cut;
        for (const auto& sp : spans)
        {
            if (! (sp.second > histStart && sp.first < now)) continue;
            const size_t c0 = first ([&] (double t) { return t >= sp.first; });
            const size_t c1 = first ([&] (double t) { return t >= sp.second; });
            if (c1 > c0) cut.push_back ({ c0, c1 });
        }
        std::sort (cut.begin(), cut.end());
        Runs runs;
        size_t at = 0;
        for (const auto& c : cut)
        {
            if (c.first >= end) break;
            if (c.first > at) runs.push_back ({ at, c.first });
            at = std::max (at, c.second);
        }
        if (end > at) runs.push_back ({ at, end });
        return runs;
    }

    /** Ostatnie viewSec sekund bez wycietych odcinkow; brakujace na poczatku = cisza. */
    static std::vector<float> render (const std::vector<float>& hist, double histStart, double rate,
                                      double now, const Spans& spans, double viewSec)
    {
        const size_t want = (size_t) std::lround (viewSec * rate);
        std::vector<float> out (want, 0.0f);
        // Dawniej probka po probce z porownaniem z kazdym wycinkiem: po
        // "Nagraj od linii" (okno 2 x 20 s) i kilku R klatka paska trwala
        // 12-90 ms (pomiar: Tests/fala-test.cpp) i zaglodzala okno.
        const auto runs = keptRuns (hist.size(), histStart, rate, now, spans);
        size_t w = want;
        for (size_t r = runs.size(); r-- > 0 && w > 0;)
        {
            const size_t len = std::min (runs[r].second - runs[r].first, w);
            w -= len;
            std::copy (hist.begin() + (long) (runs[r].second - len), hist.begin() + (long) runs[r].second, out.begin() + (long) w);
        }
        return out;
    }

    /** To samo, co render() i szczyt |x| w kolumnach: kolumna px obejmuje
        probki widoku [(a - viewStart) * rate, (b - viewStart) * rate), gdzie
        a, b to brzegi kolumny (szerokosc width px, jak w drawStrip), a viewStart = now - viewSec.
        Bez kopiowania calego okna — tylko widoczne probki. */
    static std::vector<float> columnPeaks (const std::vector<float>& hist, double histStart, double rate,
                                           double now, const Spans& spans, double viewSec,
                                           double t0, double t1, double width)
    {
        const int columns = (int) width;
        std::vector<float> peaks ((size_t) std::max (0, columns), 0.0f);
        const long want = (long) std::lround (viewSec * rate);
        const auto runs = keptRuns (hist.size(), histStart, rate, now, spans);
        long kept = 0;
        for (const auto& r : runs) kept += (long) (r.second - r.first);
        const long used = std::min (kept, want);
        const long pad = want - used;        // cisza na poczatku widoku
        const long skip = kept - used;        // najstarsze zachowane, ktore nie mieszcza sie
        const double viewStart = now - viewSec, sr = std::max (1.0, rate);
        size_t run = 0; long runBase = 0;     // indeks zachowanej probki na poczatku runs[run]
        for (int px = 0; px < columns; ++px)
        {
            const double a = t0 + (t1 - t0) * px / width, b = t0 + (t1 - t0) * (px + 1) / width;
            long j0 = std::max ({ 0L, (long) ((a - viewStart) * sr), pad });
            const long j1 = std::min ((long) ((b - viewStart) * sr), want);
            float pk = 0.0f;
            while (j0 < j1)
            {
                const long s = j0 - pad + skip;
                if (s < runBase) { run = 0; runBase = 0; }
                while (run < runs.size() && s >= runBase + (long) (runs[run].second - runs[run].first))
                    runBase += (long) (runs[run].second - runs[run].first), ++run;
                if (run >= runs.size()) break;
                const long inRun = std::min (j1 - j0, runBase + (long) (runs[run].second - runs[run].first) - s);
                const float* p = hist.data() + runs[run].first + (size_t) (s - runBase);
                for (long i = 0; i < inRun; ++i) pk = std::max (pk, std::abs (p[i]));
                j0 += inRun;
            }
            peaks[(size_t) px] = pk;
        }
        return peaks;
    }
};

} // namespace tw
