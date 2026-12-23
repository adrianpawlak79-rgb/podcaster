/*
    AiDenoise.h — "Usuwanie tla (AI)": RNNoise jako pierwszy krok toru miksu.

    WYJATEK od zasady "cale DSP od zera": RNNoise (xiph, BSD-3, licencja w
    ThirdParty/rnnoise/COPYING i w LICENCJE.txt) — decyzja wlasciciela
    (badania AI 1.1: telewizor i rozmowa za sciana, z ktorymi nasze widmowe
    odszumianie i ekspander nie daja rady, bo tlo ma ksztalt mowy).

    Siec dziala na 48 kHz, ramkach po 480 probek i skali int16 (x32768).
    Inna czestotliwosc: przejscie na 48 kHz i z powrotem (mix::Resampler).
    RNNoise opoznia o dwie ramki (960 probek, 20 ms; zmierzone) — wynik jest przesuniety z
    powrotem, wiec probka i wyjdzie w miejscu i (Tests/ai-tlo-test.cpp).

    dryDb: ile oryginalu domieszac (np. -30 dB). Ponizej -90 = bez domieszki.

    Kod sieci (C) jest linkowany tylko w programie i testach z -DZS_RNNOISE=1
    (CMakeLists.txt, Tests/rnnoise-lib.sh). Bez niego available() = false
    i denoise() nic nie robi — reszta testow kompiluje sie jak dotad.
*/
#pragma once
#include "Colour.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#if ZS_RNNOISE
extern "C" {
    struct DenoiseState;
    struct RNNModel;
    int  rnnoise_get_frame_size (void);
    DenoiseState* rnnoise_create (RNNModel* model);
    void rnnoise_destroy (DenoiseState* st);
    float rnnoise_process_frame (DenoiseState* st, float* out, const float* in);
    RNNModel* rnnoise_model_from_buffer (const void* ptr, int len);
    const void* zs_rnnoise_model_data (void);
    int zs_rnnoise_model_size (void);
    void zs_rnnoise_tune (DenoiseState* st, float release, int holdFrames, float holdVad);
}
#endif

namespace mix
{
namespace ai
{

inline bool available() noexcept
{
#if ZS_RNNOISE
    return true;
#else
    return false;
#endif
}

/** Ciche koncowki slow (raport audio 29.11, W1). Siec wycinala ostatnie
    80 ms slow lezace na poziomie telewizora: kwiaty 6/41, konopnicka 4/24
    slow ciszej o ponad 6 dB niz na wejsciu (najgorsze -51 i -32 dB). Pasma
    opadaly w oryginale najwyzej o 0,6 na ramke 10 ms (RT60 135 ms). Teraz:
    po pewnej mowie (vad >= 0,8) szczyt wzmocnienia kazdego pasma trzyma sie
    200 ms, potem opada o 0,95 na ramke. Najmniejsze wzmocnienie (podloga
    -20..-40 dB) koncowek nie ratowalo (6/41 dalej), a oddawalo telewizor.
    Pomiar na 6 lektorach z telewizorem -25 dB, caly tor Studyjny
    (Tests/ai-krawedz-test.cpp i raport w commicie): koncowki > 6 dB ciszej
    18/148 -> 0/148, tlo w pauzach nadal 7-46 dB nizej niz bez AI. */
constexpr float releasePerFrame = 0.95f;
constexpr int   holdFrames      = 20;
constexpr float holdVad         = 0.8f;

/** "Powietrze" pokoju po sieci: pauzy po AI byly cisza cyfrowa (mediana
    -98..-152 dBFS, raport audio 29.11, W2). Rowny szum rozowy (od 80 Hz)
    na tym poziomie RMS, dodany do gotowego miksu — 50 dB pod mowa -16 LUFS. */
constexpr float roomToneDbfs = -68.0f;

inline void addRoomTone (std::vector<float>& y, double sr, float dbfs = roomToneDbfs)
{
    if (y.empty()) return;
    std::vector<float> n (y.size());
    uint32_t s = 0x2545F491u;
    float b0 = 0, b1 = 0, b2 = 0, hpX = 0, hpY = 0;
    const float hp = std::exp (-2.0f * 3.14159265f * 80.0f / (float) sr);
    double e = 0.0;
    for (size_t i = 0; i < n.size(); ++i)
    {
        s ^= s << 13; s ^= s >> 17; s ^= s << 5;
        const float w = (float) s * (2.0f / 4294967296.0f) - 1.0f;
        b0 = 0.99765f * b0 + w * 0.0990460f;
        b1 = 0.96300f * b1 + w * 0.2965164f;
        b2 = 0.57000f * b2 + w * 1.0526913f;
        const float p = b0 + b1 + b2 + w * 0.1848f;
        hpY = hp * (hpY + p - hpX); hpX = p;
        n[i] = hpY; e += (double) hpY * hpY;
    }
    const double g = std::pow (10.0, dbfs / 20.0) / std::sqrt (e / (double) n.size() + 1e-30);
    for (size_t i = 0; i < y.size(); ++i) y[i] += (float) (g * n[i]);
}

/** RNNoise na 48 kHz, bez przesuniecia. Zwraca false, gdy sieci nie ma. */
inline bool denoise48 (std::vector<float>& x)
{
#if ZS_RNNOISE
    // model jeden na program (wagi tylko do odczytu, wspolne dla watkow)
    static RNNModel* model = rnnoise_model_from_buffer (zs_rnnoise_model_data(), zs_rnnoise_model_size());
    if (model == nullptr) return false;
    DenoiseState* st = rnnoise_create (model);
    if (st == nullptr) return false;
    zs_rnnoise_tune (st, releasePerFrame, holdFrames, holdVad);

    const size_t F = 480, lag = 960, n = x.size();   // zmierzone: 2 ramki (rnnoise_demo + 1 ramka)
    std::vector<float> out (n, 0.0f);
    float in[480], o[480];
    for (size_t a = 0; a < n + lag; a += F)
    {
        for (size_t k = 0; k < F; ++k)
        {
            const size_t i = a + k;
            in[k] = i < n ? x[i] * 32768.0f : 0.0f;
        }
        rnnoise_process_frame (st, o, in);
        for (size_t k = 0; k < F; ++k)
        {
            const size_t i = a + k;
            if (i >= lag && i - lag < n) out[i - lag] = o[k] * (1.0f / 32768.0f);
        }
    }
    rnnoise_destroy (st);
    x.swap (out);
    return true;
#else
    (void) x;
    return false;
#endif
}

/** Calosc: resampling w razie potrzeby, siec, domieszka oryginalu. */
inline bool denoise (std::vector<float>& x, double sr, float dryDb = -100.0f)
{
    if (! available() || x.empty() || sr < 8000.0) return false;
    const std::vector<float> orig = x;
    const int rate = (int) std::lround (sr);
    if (rate == 48000)
    {
        if (! denoise48 (x)) return false;
    }
    else
    {
        Resampler up, down;
        up.prepare (rate, 48000);
        down.prepare (48000, rate);
        std::vector<float> h, back;
        up.render (x, h);
        if (! denoise48 (h)) return false;
        down.render (h, back);
        back.resize (orig.size(), 0.0f);
        x.swap (back);
    }
    if (dryDb > -90.0f)
    {
        const float g = std::pow (10.0f, dryDb / 20.0f);
        for (size_t i = 0; i < x.size(); ++i) x[i] = (1.0f - g) * x[i] + g * orig[i];
    }
    return true;
}

} // namespace ai
} // namespace mix
