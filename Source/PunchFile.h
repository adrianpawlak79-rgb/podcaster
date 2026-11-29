/*
    PunchFile.h — po zatrzymaniu: surowe nagranie + klawisz R -> czysty plik.

    Zasady ciecia sa w DSP/Punch.h (test: Tests/punch-test.cpp). Tu tylko pliki:

      1. czytamy surowe nagranie (wszystkie kanaly),
      2. szukamy pauz (CutPoint.h) i liczymy wyciecia z zapisu wersow,
      3. zapisujemy czysty plik do pliku TYMCZASOWEGO obok,
      4. surowe nagranie przenosimy do podfolderu "surowe",
      5. tymczasowy dostaje nazwe nagrania.

    Kolejnosc jest po to, zeby zadna awaria w polowie nie zostawila
    czlowieka bez nagrania: do kroku 4 surowe lezy tam, gdzie lezalo; po
    kroku 4 czysty juz istnieje. Gdy krok 5 sie nie uda, surowe wraca na
    miejsce.
*/

#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include "FinishedFiles.h"

#include "DSP/LineLog.h"
#include "DSP/Punch.h"
#include "DSP/CutList.h"
#include "DSP/PrompterLines.h"
#include "DSP/TakeJournal.h"
#include "DSP/BackingEdit.h"
#include "DSP/ReplaceRange.h"
#include "DSP/EditedView.h"
#include "ReadMono.h"
#include "DSP/Mix/Colour.h"
#include "DSP/CutEdit.h"

namespace zs
{

struct PunchResult
{
    bool        applied = false;
    int         cuts = 0;
    double      removedSec = 0.0;
    int         audibleSeams = 0;   ///< szwy, przy ktorych tlo rozni sie o > 1,5 dB
    juce::File  rawCopy;            ///< gdzie trafilo surowe nagranie
    juce::File  correctionCopy;     ///< podmiana: gdzie trafilo nagranie poprawki (surowe)
    int         staleMixes = 0;     ///< podmiana: ile starych miksow przeniesiono do surowe
    std::vector<tw::Removal> plan;  ///< co wycieto (czas surowego nagrania)
    std::vector<tw::SkippedCut> skipped;   ///< R, po ktorych NIE wycielismy — i dlaczego
    std::vector<tw::CutProposal> proposals;  ///< cala lista dla ekranu Odsluch (pewne + do wskazania)
    juce::String error;
};

/** Wspolne: czytanie nagrania do pamieci. */
struct LoadedTake
{
    juce::AudioBuffer<float> buf;   ///< tylko przy wiecej niz jednym kanale
    std::vector<float> mono;
    int channels = 1;
    double sr = 0.0;
    int bits = 32;
};

inline bool loadTake (const juce::File& wav, LoadedTake& t, juce::String& error)
{
    juce::WavAudioFormat wavFormat;
    std::unique_ptr<juce::AudioFormatReader> reader (
        wavFormat.createReaderFor (wav.createInputStream().release(), true));
    if (reader == nullptr) { error = juce::String::fromUTF8 ("nie moge odczytac nagrania"); return false; }

    const int ch = (int) reader->numChannels;
    const auto len = (int) juce::jmin<juce::int64> (reader->lengthInSamples, std::numeric_limits<int>::max());
    t.sr = reader->sampleRate;
    t.bits = (int) reader->bitsPerSample > 0 ? (int) reader->bitsPerSample : 32;
    t.channels = ch;
    // mono kawalkami, bez drugiej kopii (ReadMono.h); bufor tylko przy wielu
    // kanalach — wtedy kazdy kanal jest ciety osobno
    if (! readMono (*reader, len, t.mono)) { error = juce::String::fromUTF8 ("nie moge odczytac nagrania"); return false; }
    if (ch > 1)
    {
        t.buf.setSize (ch, len);
        if (! reader->read (&t.buf, 0, len, 0, true, true)) { error = juce::String::fromUTF8 ("nie moge odczytac nagrania"); return false; }
    }
    return true;
}

/** Wyciecie podanych kawalkow z pliku: czysty na miejsce nagrania, surowe do
    podfolderu "surowe" (kolejnosc kroków — opis na gorze pliku). marks, gdy
    podane, zostaja przeliczone na czas czystego pliku.
    exact: nagranie do podkladu — wycinamy dokladnie plan, probka w probke
    (BackingEdit::renderExact), zeby glos zostal tam, gdzie gral rozbieg. */
inline PunchResult cutFile (const juce::File& wav, const LoadedTake& t, const std::vector<tw::Removal>& plan,
                            std::vector<tw::LineMark>* marks, bool exact = false)
{
    PunchResult res;
    if (plan.empty()) return res;
    tw::Punch punch;
    const int ch = t.channels;
    const double sr = t.sr;

    // ---- czysty dzwiek, kanal po kanale (mono: prosto z t.mono, bez kopii)
    tw::EditedView::Spans spans;
    for (const auto& p : plan) spans.push_back ({ p.from, p.to });
    const auto render = [&] (const std::vector<float>& in)
    {
        return exact ? tw::BackingEdit::renderExact (in, sr, spans) : punch.render (in, sr, plan);
    };
    std::vector<std::vector<float>> clean ((size_t) ch);
    if (ch == 1) clean[0] = render (t.mono);
    else
        for (int c = 0; c < ch; ++c)
        {
            const int len = t.buf.getNumSamples();
            std::vector<float> in (t.buf.getReadPointer (c), t.buf.getReadPointer (c) + len);
            clean[(size_t) c] = render (in);
        }

    // ---- 3. tymczasowy
    juce::WavAudioFormat wavFormat;
    const auto temp = wav.getSiblingFile (wav.getFileNameWithoutExtension() + ".czysty.tmp.wav");
    temp.deleteFile();
    {
        std::unique_ptr<juce::FileOutputStream> out (temp.createOutputStream());
        if (out == nullptr) { res.error = juce::String::fromUTF8 ("nie moge zapisac czystego pliku"); return res; }

        std::unique_ptr<juce::AudioFormatWriter> w (wavFormat.createWriterFor (
            out.get(), sr, (unsigned) ch, t.bits, {}, 0));
        if (w == nullptr) { res.error = juce::String::fromUTF8 ("nie moge zapisac czystego pliku"); temp.deleteFile(); return res; }
        out.release();

        std::vector<const float*> ptr;
        for (auto& c : clean) ptr.push_back (c.data());
        if (! w->writeFromFloatArrays (ptr.data(), ch, (int) clean[0].size()))
        { w.reset(); temp.deleteFile(); res.error = juce::String::fromUTF8 ("nie moge zapisac czystego pliku"); return res; }
    }

    // ---- 4. surowe do podfolderu
    const auto rawDir = wav.getParentDirectory().getChildFile ("surowe");
    rawDir.createDirectory();
    res.rawCopy = rawDir.getNonexistentChildFile (wav.getFileNameWithoutExtension(), ".wav", false);
    if (! wav.moveFileTo (res.rawCopy)) { temp.deleteFile(); res.error = juce::String::fromUTF8 ("nie moge przeniesc surowego nagrania"); return res; }

    // ---- 5. czysty na miejsce surowego
    if (! temp.moveFileTo (wav))
    {
        res.rawCopy.moveFileTo (wav);
        temp.deleteFile();
        res.error = juce::String::fromUTF8 ("nie moge zapisac czystego pliku");
        return res;
    }

    if (marks != nullptr)
    {
        // zapis wersow surowego nagrania idzie obok niego — do porownania
        tw::LineLog rawLog;
        rawLog.begin();
        for (const auto& m : *marks) rawLog.restart (m, m.source);
        res.rawCopy.getSiblingFile (res.rawCopy.getFileNameWithoutExtension() + ".wersy.txt")
            .replaceWithText (juce::String::fromUTF8 (rawLog.toText().c_str()), false, false, "\n");

        for (auto& m : *marks) m.sec = exact ? tw::EditedView::editedTime (m.sec, spans) : punch.remap (m.sec, plan);
    }

    for (const auto& sm : punch.seams (t.mono, sr, plan))
        if (sm.audible) ++res.audibleSeams;

    res.applied = true;
    res.plan = plan;
    res.cuts = (int) plan.size();
    for (const auto& p : plan) res.removedSec += p.to - p.from;
    return res;
}

/** Nagranie do podkladu (25.10): wycinamy dokladnie odcinki, od ktorych
    liczyl sie rozbieg muzyki przy wznowieniach (PrompterComponent::removedSpans),
    zawsze — bez szukania innej ciszy i bez listy do decyzji. Gdyby ktores
    zostalo, glos po nim wypadlby za pozno wzgledem muzyki. */
inline PunchResult applyBackingCuts (const juce::File& wav, const tw::EditedView::Spans& removed,
                                     std::vector<tw::LineMark>* marks)
{
    PunchResult res;
    if (! wav.existsAsFile()) return res;
    std::vector<tw::Removal> plan;
    for (const auto& s : tw::BackingEdit::exactCuts (removed))
    {
        tw::Removal r; r.from = s.first; r.to = s.second; r.byHand = true;
        plan.push_back (r);
    }
    if (plan.empty()) return res;
    LoadedTake t;
    if (! loadTake (wav, t, res.error)) return res;
    return cutFile (wav, t, plan, marks, true);
}

/** Lista ciec obok nagrania (DSP/CutList.h): sesja_<data>.ciecia.tsv. */
inline juce::File cutListFile (const juce::File& wav)
{
    return wav.getSiblingFile (wav.getFileNameWithoutExtension() + ".ciecia.tsv");
}

inline std::vector<tw::CutProposal> readCutList (const juce::File& wav)
{
    return tw::parseCutList (cutListFile (wav).loadFileAsString().toStdString());
}

inline bool writeCutList (const juce::File& wav, const std::vector<tw::CutProposal>& list)
{
    return cutListFile (wav).replaceWithText (juce::String::fromUTF8 (tw::cutListToText (list).c_str()), false, false, "\n");
}

/** Dla ekranu Odsluch: wytnij to, co na liscie zatwierdzone (stan "wytnij").
    Surowe nagranie idzie do "surowe" razem z lista (zeby mozna bylo wrocic);
    obok czystego pliku listy juz nie ma — jego czasy sa inne. */
inline PunchResult applyCutList (const juce::File& wav, const std::vector<tw::CutProposal>& list)
{
    PunchResult res;
    const auto cuts = tw::acceptedCuts (list);
    if (cuts.empty() || ! wav.existsAsFile()) return res;

    LoadedTake t;
    if (! loadTake (wav, t, res.error)) return res;
    res = cutFile (wav, t, cuts, nullptr);
    if (res.applied)
    {
        const auto listNow = cutListFile (wav);
        listNow.moveFileTo (res.rawCopy.getSiblingFile (res.rawCopy.getFileNameWithoutExtension() + ".ciecia.tsv"));
    }
    return res;
}

/** Poprawka nagrana w innym ukladzie niz nagranie (QA B1: wejscie stereo
    32-bit, nagranie po przycieciu ciszy mono 24-bit): sprowadz ja do liczby
    kanalow i czestotliwosci oryginalu. Stereo -> mono: srednia (t.mono juz ja
    ma); mono -> stereo: ten sam glos w kazdym kanale; inna czestotliwosc:
    mix::Resampler (wysrodkowany, bez przesuniecia w czasie). */
inline bool conformTake (LoadedTake& t, int channels, double sr)
{
    if (std::abs (t.sr - sr) > 0.1)
    {
        const int from = (int) std::lround (t.sr), to = (int) std::lround (sr);
        if (from <= 0 || to <= 0) return false;
        mix::Resampler rs; rs.prepare (from, to);
        std::vector<float> out;
        rs.render (t.mono, out);
        if (t.channels > 1)
        {
            juce::AudioBuffer<float> nb (t.channels, (int) out.size());
            for (int ch = 0; ch < t.channels; ++ch)
            {
                std::vector<float> in (t.buf.getReadPointer (ch), t.buf.getReadPointer (ch) + t.buf.getNumSamples()), o;
                rs.render (in, o);
                nb.clear (ch, 0, nb.getNumSamples());
                nb.copyFrom (ch, 0, o.data(), juce::jmin ((int) o.size(), nb.getNumSamples()));
            }
            t.buf = std::move (nb);
        }
        t.mono = std::move (out);
        t.sr = sr;
    }
    if (t.channels != channels)
    {
        const int n = (int) t.mono.size();
        if (channels == 1) t.buf.setSize (0, 0);
        else
        {
            juce::AudioBuffer<float> nb (channels, n);
            for (int ch = 0; ch < channels; ++ch)
                nb.copyFrom (ch, 0, (t.channels > 1 && ch < t.channels) ? t.buf.getReadPointer (ch)
                                                                         : t.mono.data(), n);
            t.buf = std::move (nb);
        }
        t.channels = channels;
    }
    return true;
}

/** Zmiana w nagraniu zrobiona w pamieci (ekran Odsluch): wyciecie albo
    wyciszenie, czasy jak w chwili zmiany (po poprzednich). */
struct DiskEdit { double from = 0.0, to = 0.0; bool mute = false; };

/** Zapis zmian z pamieci na dysk w formacie pliku zrodlowego (QA W2, B1):
    ta sama liczba kanalow, czestotliwosc i bity. W pamieci jest mono (srednia
    kanalow), wiec przy wielu kanalach te same zmiany powtarzamy na kazdym
    kanale; gdy dlugosc nie wyjdzie taka jak w pamieci, w kazdym kanale
    zapisujemy mono z pamieci (dlugosc i czasy wazniejsze niz stereo).
    Zapisuje do dst (plik tymczasowy); src nie jest ruszany. */
inline bool writeEditedTake (const juce::File& src, const juce::File& dst,
                             const std::vector<float>& monoNow, double sr,
                             const std::vector<DiskEdit>& edits, juce::String& error)
{
    LoadedTake t;
    if (! loadTake (src, t, error)) return false;
    const double rate = t.sr > 0.0 ? t.sr : sr;
    std::vector<std::vector<float>> chans;
    if (t.channels > 1)
    {
        bool okAll = true;
        for (int ch = 0; ch < t.channels && okAll; ++ch)
        {
            std::vector<float> a (t.buf.getReadPointer (ch), t.buf.getReadPointer (ch) + t.buf.getNumSamples());
            for (const auto& e : edits)
            {
                if (e.mute) { okAll = tw::BackingEdit::muteRange (a, rate, e.from, e.to); }
                else { std::vector<float> o; okAll = cutRange (a, rate, e.from, e.to, o); if (okAll) a = std::move (o); }
                if (! okAll) break;
            }
            okAll = okAll && a.size() == monoNow.size();
            chans.push_back (std::move (a));
        }
        if (! okAll) chans.assign ((size_t) t.channels, monoNow);
    }
    else chans.push_back (monoNow);
    t.buf.setSize (0, 0); t.mono.clear();

    dst.deleteFile();
    juce::WavAudioFormat format;
    std::unique_ptr<juce::FileOutputStream> out (dst.createOutputStream());
    if (out == nullptr) { error = juce::String::fromUTF8 ("nie mogę zapisać nagrania"); return false; }
    std::unique_ptr<juce::AudioFormatWriter> writer (format.createWriterFor (
        out.get(), rate, (unsigned) chans.size(), t.bits, {}, 0));
    if (writer == nullptr) { out.reset(); dst.deleteFile(); error = juce::String::fromUTF8 ("nie mogę zapisać nagrania"); return false; }
    out.release();
    std::vector<const float*> ptr;
    for (auto& c : chans) ptr.push_back (c.data());
    const bool wrote = writer->writeFromFloatArrays (ptr.data(), (int) ptr.size(), (int) monoNow.size());
    writer.reset();
    if (! wrote) { dst.deleteFile(); error = juce::String::fromUTF8 ("nie mogę zapisać nagrania"); return false; }
    return true;
}

/** Replace one recorded interval with a separate take. The old full take and
    its timing sidecars are copied to "surowe" before the new WAV is installed.
    skipLead (tylko fixedLength): tyle probek z poczatku poprawki pominac —
    nagrane, zanim muzyka doszla do "from" (QA W6). */
inline PunchResult replaceRecordedRange (const juce::File& wav, const juce::File& correction,
                                         double from, double to, bool fixedLength,
                                         size_t skipLead = 0)
{
    PunchResult res;
    LoadedTake original, fresh;
    if (! loadTake (wav, original, res.error) || ! loadTake (correction, fresh, res.error)) return res;
    if (fresh.sr > 0.0 && std::abs (original.sr - fresh.sr) > 0.1)
        skipLead = (size_t) std::llround ((double) skipLead * original.sr / fresh.sr);
    if (! conformTake (fresh, original.channels, original.sr))
    { res.error = juce::String::fromUTF8 ("poprawka ma inne parametry dźwięku niż nagranie"); return res; }

    size_t firstSample = 0, lastSample = 0;
    if (! tw::ReplaceRange::sampleBounds (original.mono.size(), original.sr, from, to,
                                          firstSample, lastSample))
    { res.error = juce::String::fromUTF8 ("zaznaczony fragment wykracza poza nagranie"); return res; }
    const size_t lead = fixedLength ? skipLead : 0;
    const auto replacementSamples = fixedLength ? lastSample - firstSample : fresh.mono.size();
    if (replacementSamples == 0 || fresh.mono.size() < lead + replacementSamples
        || (original.channels > 1 && fresh.buf.getNumSamples() < (int) (lead + replacementSamples)))
    { res.error = juce::String::fromUTF8 ("poprawka jest krótsza niż zaznaczony fragment"); return res; }

    const auto replace = [&] (const std::vector<float>& a, const std::vector<float>& b,
                              std::vector<float>& out)
    { return tw::ReplaceRange::render (a, b, original.sr, from, to, fixedLength, out); };
    std::vector<std::vector<float>> rendered ((size_t) original.channels);
    if (original.channels == 1)
    {
        std::vector<float> correctionMono (fresh.mono.begin() + (long) lead, fresh.mono.begin() + (long) (lead + replacementSamples));
        if (! replace (original.mono, correctionMono, rendered[0]))
        { res.error = juce::String::fromUTF8 ("nie można podmienić zaznaczonego fragmentu"); return res; }
    }
    else
    {
        for (int ch = 0; ch < original.channels; ++ch)
        {
            const auto n = (size_t) original.buf.getNumSamples();
            const auto m = replacementSamples;
            std::vector<float> a (original.buf.getReadPointer (ch), original.buf.getReadPointer (ch) + n);
            std::vector<float> b (fresh.buf.getReadPointer (ch) + lead, fresh.buf.getReadPointer (ch) + lead + m);
            if (! replace (a, b, rendered[(size_t) ch]))
            { res.error = juce::String::fromUTF8 ("nie można podmienić zaznaczonego fragmentu"); return res; }
        }
    }

    const auto temp = wav.getSiblingFile (wav.getFileNameWithoutExtension() + ".podmiana.tmp.wav");
    temp.deleteFile();
    juce::WavAudioFormat format;
    {
        std::unique_ptr<juce::FileOutputStream> out (temp.createOutputStream());
        if (out == nullptr) { res.error = juce::String::fromUTF8 ("nie mogę zapisać podmienionego nagrania"); return res; }
        std::unique_ptr<juce::AudioFormatWriter> writer (format.createWriterFor (
            out.get(), original.sr, (unsigned) original.channels, original.bits, {}, 0));
        if (writer == nullptr) { res.error = juce::String::fromUTF8 ("nie mogę zapisać podmienionego nagrania"); temp.deleteFile(); return res; }
        out.release();
        std::vector<const float*> ptr;
        for (auto& ch : rendered) ptr.push_back (ch.data());
        if (! writer->writeFromFloatArrays (ptr.data(), original.channels, (int) rendered[0].size()))
        { writer.reset(); temp.deleteFile(); res.error = juce::String::fromUTF8 ("nie mogę zapisać podmienionego nagrania"); return res; }
    }

    const auto rawDir = wav.getParentDirectory().getChildFile ("surowe");
    if (! rawDir.createDirectory()) { temp.deleteFile(); res.error = juce::String::fromUTF8 ("nie mogę utworzyć folderu surowe"); return res; }
    res.rawCopy = rawDir.getNonexistentChildFile (wav.getFileNameWithoutExtension(), ".wav", false);
    if (! wav.copyFileTo (res.rawCopy)) { temp.deleteFile(); res.error = juce::String::fromUTF8 ("nie mogę zachować poprzedniego nagrania"); return res; }
    for (const auto& suffix : { ".wersy.txt", ".ciecia.tsv", ".podklad.txt", ".tekst.txt" })
    {
        const auto side = wav.getSiblingFile (wav.getFileNameWithoutExtension() + suffix);
        if (side.existsAsFile() && ! side.copyFileTo (res.rawCopy.getSiblingFile (res.rawCopy.getFileNameWithoutExtension() + suffix)))
        {
            res.rawCopy.deleteFile();
            for (const auto& cleanup : { ".wersy.txt", ".ciecia.tsv", ".podklad.txt", ".tekst.txt" })
                res.rawCopy.getSiblingFile (res.rawCopy.getFileNameWithoutExtension() + cleanup).deleteFile();
            temp.deleteFile(); res.error = juce::String::fromUTF8 ("nie mogę zachować plików pomocniczych poprzedniego nagrania"); return res;
        }
    }
    wav.deleteFile();
    if (! temp.moveFileTo (wav))
    { res.rawCopy.copyFileTo (wav); temp.deleteFile(); res.error = juce::String::fromUTF8 ("nie mogę podmienić nagrania na dysku"); return res; }

    const auto oldLogFile = res.rawCopy.getSiblingFile (res.rawCopy.getFileNameWithoutExtension() + ".wersy.txt");
    const auto newLogFile = correction.getSiblingFile (correction.getFileNameWithoutExtension() + ".wersy.txt");
    if (oldLogFile.existsAsFile() || newLogFile.existsAsFile())
    {
        const auto oldMarks = oldLogFile.existsAsFile()
            ? tw::LineLog::parse (oldLogFile.loadFileAsString().toStdString()) : std::vector<tw::LineMark> {};
        const auto newMarks = newLogFile.existsAsFile()
            ? tw::LineLog::parse (newLogFile.loadFileAsString().toStdString()) : std::vector<tw::LineMark> {};
        const auto merged = tw::ReplaceRange::remapMarks (oldMarks, newMarks, from, to,
                                                           (double) replacementSamples / fresh.sr);
        tw::LineLog log; log.begin();
        for (const auto& mark : merged) log.restart (mark, mark.source);
        if (! wav.getSiblingFile (wav.getFileNameWithoutExtension() + ".wersy.txt")
                  .replaceWithText (juce::String::fromUTF8 (log.toText().c_str()), false, false, "\n"))
        {
            const auto restore = wav.getSiblingFile (wav.getFileNameWithoutExtension() + ".restore.tmp.wav");
            if (res.rawCopy.copyFileTo (restore)) { wav.deleteFile(); restore.moveFileTo (wav); }
            res.error = juce::String::fromUTF8 ("nie mogę zapisać nowych czasów wersów; przywróciłem poprzednie nagranie");
            res.applied = false;
            return res;
        }
    }
    cutListFile (wav).deleteFile();
    res.applied = true;
    res.removedSec = to - from - (double) replacementSamples / fresh.sr;

    // Porzadki po podmianie (QA W2, W3). Stary miks jest sprzed poprawki:
    // do "surowe", zeby lista nagran nie pokazywala "gotowy plik" dla
    // zmienionego nagrania. Plik poprawki i jego pliki pomocnicze tez do
    // "surowe" — inaczej ekran startowy pokazuje go jako osobne nagranie.
    // Bledy tu nie cofaja podmiany (nagranie jest juz poprawne).
    const auto base = wav.getFileNameWithoutExtension();
    for (const auto& f : wav.getParentDirectory().findChildFiles (juce::File::findFiles, false, base + "__miks*"))
    {
        const auto rest = f.getFileNameWithoutExtension().substring (base.length());
        const auto target = rawDir.getNonexistentChildFile (res.rawCopy.getFileNameWithoutExtension() + rest,
                                                            f.getFileExtension(), false);
        if (f.moveFileTo (target)) ++res.staleMixes;
    }
    // gotowe odcinki z tego nagrania (FinishedFiles.h) tez sa sprzed poprawki
    for (const auto& f : zs::gotowe::listed (wav))
    {
        const auto target = rawDir.getNonexistentChildFile (res.rawCopy.getFileNameWithoutExtension() + " gotowy "
                                                            + f.getFileNameWithoutExtension(), f.getFileExtension(), false);
        if (f.moveFileTo (target)) ++res.staleMixes;
    }
    zs::gotowe::sidecar (wav).deleteFile();
    if (correction.existsAsFile() && correction.getParentDirectory() != rawDir)
    {
        const auto corrBase = correction.getFileNameWithoutExtension();
        res.correctionCopy = rawDir.getNonexistentChildFile (corrBase, ".wav", false);
        for (const auto& suffix : { ".wersy.txt", ".dziennik.txt", ".ciecia.tsv", ".podklad.txt", ".tekst.txt" })
        {
            const auto side = correction.getSiblingFile (corrBase + suffix);
            if (side.existsAsFile())
                side.moveFileTo (res.correctionCopy.getSiblingFile (res.correctionCopy.getFileNameWithoutExtension() + suffix));
        }
        if (! correction.moveFileTo (res.correctionCopy)) res.correctionCopy = juce::File();
    }
    return res;
}

/** marks: zapis wersow tego nagrania; przy powodzeniu czasy zostaja
    przeliczone na czysty plik.
    heard: slowa uslyszane przez rozpoznawanie mowy (Punch::guard / review).
    reallyCut = false (Settings::punchAutoCut wylaczone): nic nie wycinamy,
    zwracamy tylko propozycje (res.proposals) do listy dla ekranu Odsluch. */
inline PunchResult applyPunch (const juce::File& wav, std::vector<tw::LineMark>& marks,
                               const std::vector<tw::HeardWord>& heard, bool reallyCut = true,
                               const std::vector<int>& ambiguousLines = {})
{
    PunchResult res;

    const bool anyRetake = std::any_of (marks.begin(), marks.end(),
                                        [] (const tw::LineMark& m) { return m.source == tw::LineSource::Retake; });
    if (! anyRetake || ! wav.existsAsFile()) return res;

    LoadedTake t;
    if (! loadTake (wav, t, res.error)) return res;

    tw::CutFinder finder;
    finder.analyse (t.mono.data(), t.mono.size(), t.sr);
    tw::Punch punch;

    std::vector<tw::SkippedCut> noStart;              // R bez ciszy przed wersem
    const auto verdicts = punch.review (punch.plan (marks, finder, &noStart), heard, &finder, ambiguousLines);
    auto proposals = tw::proposalsFrom (verdicts);
    for (const auto& n : noStart)                     // tez do wskazania: czlowiek pokaze, gdzie
    {
        tw::CutProposal p; p.from = n.cut.from; p.to = n.cut.to; p.why = n.why;
        proposals.push_back (p);
    }

    // tylko PEWNE tniemy sami; reszta — do wskazania przez czlowieka
    std::vector<tw::Removal> plan;
    for (const auto& v : verdicts)
    {
        if (v.sure) plan.push_back (v.cut);
        else res.skipped.push_back ({ v.cut, v.why });
    }
    for (const auto& n : noStart) res.skipped.push_back (n);

    if (! reallyCut || plan.empty())
    {
        res.plan = plan;
        res.proposals = proposals;
        return res;
    }

    auto cut = cutFile (wav, t, plan, &marks);
    cut.skipped = res.skipped;
    cut.proposals = proposals;
    return cut;
}

//==============================================================================
/** Dziennik nagrania z tekstem (DSP/TakeJournal.h): prompter pisze go w trakcie
    nagrywania, zwykle zatrzymanie go usuwa. Zostaje tylko po awarii. */
inline juce::File journalFile (const juce::File& wav)
{
    return wav.getSiblingFile (wav.getFileNameWithoutExtension() + ".dziennik.txt");
}

struct JournalRecovery
{
    bool found = false;          ///< byl dziennik
    int proposals = 0;           ///< miejsca po R na ekran Montaz
    juce::String lastLine;       ///< wers, na ktorym czytanie sie urwalo
    juce::String error;
};

/** Po awarii (audyt 14.10): z dziennika propozycje ciec po R (.ciecia.tsv —
    tak, jakby nagranie zatrzymano zwyczajnie z wylaczonym automatycznym
    cieciem) i zapis wersow. Dziennik zostaje jako .dziennik.odzyskany.txt,
    zeby nie przetwarzac go drugi raz. */
inline JournalRecovery recoverJournal (const juce::File& wav)
{
    JournalRecovery r;
    const auto jf = journalFile (wav);
    if (! jf.existsAsFile() || ! wav.existsAsFile()) return r;
    r.found = true;

    auto j = tw::TakeJournal::parse (jf.loadFileAsString().toStdString());
    if (const auto* last = j.lastLine()) r.lastLine = juce::String::fromUTF8 (last->text.c_str()).trim();

    if (j.anyRetake())
    {
        tw::PrompterText script;
        script.set (j.script);
        auto marks = j.marks;
        const auto res = applyPunch (wav, marks, j.heard, false,
                                     tw::similarlyStartingLines (script, tw::lineSpans (script)));
        r.error = res.error;
        if (! res.proposals.empty())
        {
            if (writeCutList (wav, res.proposals)) r.proposals = (int) res.proposals.size();
            else r.error = juce::String::fromUTF8 ("nie moge zapisac listy ciec");
        }
    }

    tw::LineLog out;
    out.begin();
    for (const auto& m : j.marks) out.restart (m, m.source);
    wav.getSiblingFile (wav.getFileNameWithoutExtension() + ".wersy.txt")
       .replaceWithText ("# odzyskane z dziennika po awarii\n" + juce::String::fromUTF8 (out.toText().c_str()), false, false, "\n");

    jf.moveFileTo (wav.getSiblingFile (wav.getFileNameWithoutExtension() + ".dziennik.odzyskany.txt"));
    return r;
}

} // namespace zs
