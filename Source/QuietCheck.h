/*
    QuietCheck.h — "Sprawdz cisze (3 s)" na karcie "Przed nagraniem".

    Bez JUCE: czyta to samo, co miernik poziomu (Recorder::inputLevel(), 30 razy
    na sekunde) i mowi, czy tlo jest ciche. Recorder.h zostaje bez zmian.

    Prog: tlo glosniejsze niz ok. -50 dBFS RMS. Dlaczego tyle:
      - kreator sprzetu (DSP/Setup.h) uznaje pokoj za dobry ponizej -58 dBFS,
        a za "da sie pracowac" ponizej -45 dBFS; -50 lezy miedzy nimi;
      - glos przy dobrym poziomie ma ok. -20 dBFS RMS, wiec -50 to 30 dB odstepu.
        Miks podnosi calosc do -16 LUFS, wiec tlo glosniejsze niz -50 dBFS
        (telewizor, radio za sciana) jest potem slychac w pauzach.

    Miernik pokazuje SZCZYT bloku z karty (z wygladzaniem), nie RMS. Dla szumu
    szczyt bloku stoi wyzej niz RMS: pomiar w Tests/cisza-test.cpp (szum
    gaussowski -50 dBFS RMS, bloki 256-1024 probek, wygladzanie jak w
    Recorder.h) daje mediane odczytow -39,5...-38,5 dBFS, czyli ok. 11 dB wiecej.
    Stad prog na odczycie miernika: -50 + 11 = -39 dBFS.

    Mediana, nie srednia: jedno stukniecie albo kaszel w trakcie 3 s nie robi
    z cichego pokoju glosnego. Telewizor gra caly czas — mediana go widzi.
*/

#pragma once

#include <algorithm>
#include <cmath>
#include <deque>
#include <vector>

namespace zs
{

struct QuietCheck
{
    static constexpr double seconds     = 3.0;    ///< tyle trwa sprawdzanie
    static constexpr double limitRmsDb  = -50.0;  ///< tlo glosniejsze = "slysze dzwieki w tle"
    static constexpr double meterCrestDb = 11.0;  ///< odczyt miernika szumu ponad jego RMS (pomiar w tescie)
    static constexpr double limitMeterDb() { return limitRmsDb + meterCrestDb; }

    enum class Result { Idle, Listening, Quiet, Noisy };

    void start() { readings.clear(); elapsed = 0.0; result = Result::Listening; }
    void reset() { readings.clear(); elapsed = 0.0; result = Result::Idle; }

    /** Jeden odczyt miernika (liniowo, 0..1) co dt sekund. */
    void add (float meterLevel, double dt)
    {
        if (result != Result::Listening) return;
        readings.push_back (meterLevel);
        elapsed += dt;
        if (elapsed >= seconds)
            result = medianDb (readings) > limitMeterDb() ? Result::Noisy : Result::Quiet;
    }

    Result state() const noexcept { return result; }
    bool   listening() const noexcept { return result == Result::Listening; }
    double progress() const noexcept { return std::min (1.0, elapsed / seconds); }
    /** Tlo z ostatniego pomiaru, w dBFS RMS (przeliczone z odczytu miernika). */
    double backgroundRmsDb() const { return medianDb (readings) - meterCrestDb; }

    static double medianDb (std::vector<float> v)
    {
        if (v.empty()) return -140.0;
        std::nth_element (v.begin(), v.begin() + (long) (v.size() / 2), v.end());
        const float m = v[v.size() / 2];
        return m > 1.0e-7f ? 20.0 * std::log10 ((double) m) : -140.0;
    }

private:
    std::vector<float> readings;
    double elapsed = 0.0;
    Result result = Result::Idle;
};

/** Ciagly pomiar przed startem (karta ukryta): mediana z ostatnich 3 s. */
struct BackgroundWatch
{
    void add (float meterLevel, double dt)
    {
        const size_t keep = (size_t) std::max (1.0, QuietCheck::seconds / std::max (1.0e-3, dt));
        last.push_back (meterLevel);
        while (last.size() > keep) last.pop_front();
        full = last.size() >= keep;
    }
    void reset() { last.clear(); full = false; }
    bool noisy() const
    {
        return full && QuietCheck::medianDb (std::vector<float> (last.begin(), last.end())) > QuietCheck::limitMeterDb();
    }
private:
    std::deque<float> last;
    bool full = false;
};

} // namespace zs
