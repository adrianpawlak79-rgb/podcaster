/*
    punch-plik-test.cpp — punch and roll na prawdziwych plikach WAV.

    Zasady ciecia sprawdza punch-test (bez JUCE). Tu sprawdzamy to, co moze
    sie nie udac dopiero na dysku: czy surowe nagranie trafia do "surowe"
    nietkniete, czy czysty plik ma nazwe nagrania i da sie go przeczytac,
    czy nie zostaje plik tymczasowy, czy czasy wersow sa przeliczone.
*/

#include <juce_audio_formats/juce_audio_formats.h>
#include "PunchFile.h"

#include <cmath>
#include <iostream>
#include <random>

static int errors = 0, checks = 0;
static void ok (bool c, const juce::String& what) { ++checks; std::cout << (c ? "  OK    " : "  ZLE   ") << what << std::endl; if (! c) ++errors; }

int main()
{

    std::cout << "\npunch-plik-test\n\n";

    const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("zs-punch-test");
    dir.deleteRecursively(); dir.createDirectory();
    const auto wav = dir.getChildFile ("sesja_test.wav");

    // ---- nagranie: wers 0, wers 1, pomylka w wersie 2 (300 Hz), R, wers 2, wers 3
    const double sr = 48000.0;
    std::vector<float> x;
    std::mt19937 rng (5); std::normal_distribution<float> n (0.0f, 1.0f);
    auto now = [&] { return (double) x.size() / sr; };
    auto silence = [&] (double s) { for (size_t i = 0, e = (size_t) (s * sr); i < e; ++i) x.push_back (0.001f * n (rng)); };
    auto syl = [&] (int k, double hz) {
        for (int j = 0; j < k; ++j) {
            const size_t len = (size_t) (0.15 * sr);
            for (size_t i = 0; i < len; ++i)
                x.push_back ((float) (0.3 * std::sin (2 * M_PI * hz * i / sr) * std::sin (M_PI * i / len)));
            silence (0.04);
        }
    };
    std::vector<tw::LineMark> marks;
    auto mk = [&] (int line, double sec, tw::LineSource s) { tw::LineMark m; m.firstWord = line * 6; m.lastWord = line * 6 + 5; m.shown = line; m.sec = sec; m.source = s; m.text = "wers " + std::to_string (line); marks.push_back (m); };

    silence (0.6);
    mk (0, now() + 0.78, tw::LineSource::Words); syl (6, 140); silence (0.4);
    mk (1, now() + 0.78, tw::LineSource::Words); syl (6, 140); silence (0.4);
    const double bad = now(); mk (2, now() + 0.78, tw::LineSource::Words); syl (3, 300);
    mk (2, now() + 0.05, tw::LineSource::Retake); silence (0.7);
    const double good = now(); syl (6, 140); silence (0.4);
    mk (3, now() + 0.78, tw::LineSource::Words); syl (6, 140); silence (0.6);

    {
        juce::WavAudioFormat f;
        std::unique_ptr<juce::AudioFormatWriter> w (f.createWriterFor (wav.createOutputStream().release(), sr, 1, 32, {}, 0));
        const float* p[1] = { x.data() };
        w->writeFromFloatArrays (p, 1, (int) x.size());
    }
    const auto rawBytes = wav.getSize();

    const double line1Raw = marks[1].sec, line3Raw = marks[4].sec;
    // co uslyszalo rozpoznawanie (z opoznieniem 0,58 s): pomylka 12-13, potem wers 2 od nowa
    const double lag = tw::Punch().heardLagSec;
    const std::vector<tw::HeardWord> heard { { bad + 0.2 + lag, 12 }, { bad + 0.4 + lag, 13 },
                                             { good + 0.1 + lag, 12 }, { good + 0.3 + lag, 13 }, { good + 0.6 + lag, 14 } };

    // najpierw straznik: gdyby po R czytano od razu wers 3, pomylka zostaje, plik nietkniety
    {
        auto copy = marks;
        const std::vector<tw::HeardWord> skipLine { heard[0], heard[1], { good + 0.1 + lag, 18 } };
        const auto noCut = zs::applyPunch (wav, copy, skipLine);
        ok (! noCut.applied && noCut.skipped.size() == 1 && wav.getSize() == rawBytes,
            "po R nie przeczytano wersu jeszcze raz: nic nie wyciete (" + juce::String::fromUTF8 (noCut.skipped.empty() ? "" : noCut.skipped[0].why.c_str()) + ")");
    }

    // po awarii: dziennik nagrania (TakeJournal) -> propozycje ciec po R, plik nietkniety (audyt 14.10)
    {
        const auto crashed = dir.getChildFile ("sesja_awaria.wav");
        wav.copyFileTo (crashed);
        tw::TakeJournal j; j.marks = marks; j.heard = heard;
        j.script = "wers zero\nwers jeden\nwers dwa\nwers trzy\n";
        zs::journalFile (crashed).replaceWithText (juce::String::fromUTF8 (j.toText().c_str()));
        const auto rec = zs::recoverJournal (crashed);
        const auto list = zs::readCutList (crashed);
        ok (rec.found && rec.error.isEmpty() && rec.proposals >= 1 && (int) list.size() == rec.proposals,
            "awaria: z dziennika propozycje ciec po R (" + juce::String (rec.proposals) + ")");
        ok (! list.empty() && list[0].from < good && list[0].to > bad, "awaria: propozycja obejmuje pomylke");
        ok (crashed.getSize() == rawBytes, "awaria: nagranie nietkniete (decyzja w montazu)");
        ok (rec.lastLine == "wers 3", "awaria: wiadomo, na ktorym wersie skonczono (" + rec.lastLine + ")");
        ok (! zs::journalFile (crashed).existsAsFile()
            && crashed.getSiblingFile ("sesja_awaria.dziennik.odzyskany.txt").existsAsFile()
            && crashed.getSiblingFile ("sesja_awaria.wersy.txt").existsAsFile(),
            "awaria: dziennik przetworzony raz, zapis wersow obok");
        ok (! zs::recoverJournal (crashed).found, "awaria: drugi start nie przetwarza drugi raz");
        const auto plain = dir.getChildFile ("bez_tekstu.wav");
        wav.copyFileTo (plain);
        ok (! zs::recoverJournal (plain).found && ! zs::cutListFile (plain).existsAsFile(), "nagranie bez dziennika: nic sie nie dzieje");
    }

    auto res = zs::applyPunch (wav, marks, heard);

    ok (res.applied && res.cuts == 1, "jedno R -> jedno wyciecie (" + juce::String (res.removedSec, 2) + " s)");
    ok (res.rawCopy.existsAsFile() && res.rawCopy.getParentDirectory().getFileName() == "surowe",
        "surowe nagranie w podfolderze 'surowe'");
    ok (res.rawCopy.getSize() == rawBytes, "surowe nagranie nietkniete (ten sam rozmiar)");
    ok (! dir.getChildFile ("sesja_test.czysty.tmp.wav").exists(), "nie zostal plik tymczasowy");
    ok (res.rawCopy.getSiblingFile ("sesja_test.wersy.txt").existsAsFile(), "obok surowego jego zapis wersow");

    juce::WavAudioFormat f;
    std::unique_ptr<juce::AudioFormatReader> r (f.createReaderFor (wav.createInputStream().release(), true));
    ok (r != nullptr, "czysty plik ma nazwe nagrania i da sie go przeczytac");
    if (r != nullptr)
    {
        const double cleanSec = (double) r->lengthInSamples / r->sampleRate;
        ok (std::fabs (cleanSec - ((double) x.size() / sr - res.removedSec - 0.02)) < 0.002,
            "czysty krotszy dokladnie o wyciecie (" + juce::String (cleanSec, 3) + " s)");
        ok (r->bitsPerSample == 32 && r->numChannels == 1, "ten sam format co surowe (32 bity, mono)");
    }

    // czasy wersow: wers 3 przesuniety o wyciecie, wers 1 bez zmian
    ok (std::fabs (marks[1].sec - line1Raw) < 1e-9, "wers przed wycieciem: czas bez zmian");
    ok (std::fabs (marks[4].sec - (line3Raw - res.removedSec - 0.02)) < 1e-6,
        "wers po wycieciu: czas mniejszy dokladnie o wyciecie (" + juce::String (line3Raw, 2) + " -> "
        + juce::String (marks[4].sec, 2) + " s)");
    (void) bad; (void) good;

    // ---- lista ciec dla ekranu Odsluch (bez wycinania od razu) --------------------
    {
        const auto copyWav = dir.getChildFile ("sesja_lista.wav");
        res.rawCopy.copyFileTo (copyWav);
        const auto before = copyWav.getSize();
        auto m2 = marks;   // czasy z czystego pliku nie pasuja — bierzemy z surowego zapisu
        auto rawMarks = tw::LineLog::parse (res.rawCopy.getSiblingFile (res.rawCopy.getFileNameWithoutExtension() + ".wersy.txt")
                                               .loadFileAsString().toStdString());
        const auto prop = zs::applyPunch (copyWav, rawMarks, heard, false);
        ok (! prop.applied && copyWav.getSize() == before && prop.proposals.size() == 1
            && prop.proposals[0].sure && prop.proposals[0].state == tw::CutProposal::State::Accepted,
            "bez wycinania: plik nietkniety, jedna pewna propozycja");
        ok (zs::writeCutList (copyWav, prop.proposals) && zs::readCutList (copyWav).size() == 1,
            "lista obok nagrania zapisana i odczytana");

        auto list = zs::readCutList (copyWav);
        list[0].state = tw::CutProposal::State::Rejected;
        ok (! zs::applyCutList (copyWav, list).applied && copyWav.getSize() == before, "przywrocone: nic nie wyciete");
        list[0].state = tw::CutProposal::State::Accepted;
        const auto done = zs::applyCutList (copyWav, list);
        ok (done.applied && copyWav.getSize() < before && ! zs::cutListFile (copyWav).existsAsFile()
            && done.rawCopy.getSiblingFile (done.rawCopy.getFileNameWithoutExtension() + ".ciecia.tsv").existsAsFile(),
            "zatwierdzone: wyciete, surowe i lista w 'surowe'");
        (void) m2;
    }

    // drugi raz to samo nagranie bez R: nic
    std::vector<tw::LineMark> plain { marks[0], marks[1] };
    plain[0].source = plain[1].source = tw::LineSource::Words;
    ok (! zs::applyPunch (wav, plain, heard).applied, "bez R plik zostaje, jak byl");

    // ---- nagranie do podkladu (25.10): wyciete dokladnie odcinki z wznowien,
    // probka w probke, bez szukania ciszy i bez listy do decyzji
    {
        const auto bw = dir.getChildFile ("sesja_podklad.wav");
        std::vector<float> ramp ((size_t) (sr * 6));
        for (size_t i = 0; i < ramp.size(); ++i) ramp[i] = (float) i / (float) ramp.size();
        {
            juce::WavAudioFormat f;
            std::unique_ptr<juce::AudioFormatWriter> w (f.createWriterFor (bw.createOutputStream().release(), sr, 1, 32, {}, 0));
            const float* p[1] = { ramp.data() };
            w->writeFromFloatArrays (p, 1, (int) ramp.size());
        }
        auto bm = std::vector<tw::LineMark> { marks[0] };
        bm[0].sec = 4.5;
        const auto r = zs::applyBackingCuts (bw, { { 1.0, 2.0 }, { 3.0, 4.0 }, { 3.5, 4.25 } }, &bm);
        zs::LoadedTake t; juce::String err;
        const bool loaded = zs::loadTake (bw, t, err);
        const size_t after = (size_t) std::llround (2.0 * sr) + 960;   // 2,0 s = editedTime (4,25), +20 ms za przenikaniem
        ok (r.applied && loaded && t.mono.size() == ramp.size() - (size_t) (2.25 * sr),
            "podklad: plik krotszy dokladnie o sume odcinkow (2,25 s)");
        ok (loaded && after < t.mono.size()
                && std::abs (t.mono[after] - ramp[(size_t) std::llround (4.25 * sr) + 960]) < 1e-6f,
            "podklad: glos po wznowieniu na editedTime, co do probki");
        ok (std::abs (bm[0].sec - 2.25) < 1e-9, "podklad: zapis wersow przeliczony na czysty plik");
        ok (r.rawCopy.existsAsFile() && r.rawCopy.getParentDirectory().getFileName() == "surowe", "podklad: surowe w 'surowe'");
        ok (! zs::applyBackingCuts (bw, {}, nullptr).applied, "podklad bez wznowien od linii: plik nietkniety");
    }

    // ---- podmiana fragmentu na plikach (zs::replaceRecordedRange, QA: brak testu, W2, W3)
    {
        const auto writeWav = [&] (const juce::File& f, const std::vector<float>& v)
        {
            juce::WavAudioFormat fmt;
            std::unique_ptr<juce::AudioFormatWriter> w (fmt.createWriterFor (f.createOutputStream().release(), sr, 1, 32, {}, 0));
            const float* p[1] = { v.data() };
            w->writeFromFloatArrays (p, 1, (int) v.size());
        };
        std::vector<float> orig ((size_t) (sr * 3.0)), corr ((size_t) (sr * 1.5));
        for (size_t i = 0; i < orig.size(); ++i) orig[i] = (float) (0.4 * std::sin (2 * M_PI * 220.0 * i / sr));
        for (size_t i = 0; i < corr.size(); ++i) corr[i] = (float) (0.2 * std::sin (2 * M_PI * 220.0 * i / sr));
        const auto ow = dir.getChildFile ("Odcinek_2026-11-27.wav");
        const auto cw = dir.getChildFile ("Odcinek poprawka_2026-11-27.wav");
        writeWav (ow, orig); writeWav (cw, corr);
        const auto origBytes = ow.getSize();
        dir.getChildFile ("Odcinek_2026-11-27.wersy.txt").replaceWithText ("");
        cw.getSiblingFile ("Odcinek poprawka_2026-11-27.wersy.txt").replaceWithText ("");
        dir.getChildFile ("Odcinek_2026-11-27__miks.wav").replaceWithText ("stary miks");
        dir.getChildFile ("Odcinek_2026-11-27__miks.mp3").replaceWithText ("stary miks");
        // nowy zapis: "Gotowe odcinki/Odcinek.mp3" + lista przy nagraniu (FinishedFiles.h)
        const auto doneDir = zs::gotowe::folderFor (ow);
        doneDir.createDirectory();
        const auto doneMp3 = doneDir.getChildFile ("Odcinek.mp3");
        doneMp3.replaceWithText ("gotowy");
        zs::gotowe::remember (ow, { doneMp3 });
        ok (zs::gotowe::hasMix (ow) && zs::gotowe::titleFromRecording (ow) == "Odcinek",
            "gotowe: lista przy nagraniu, tytul bez daty");

        // z podkladem dlugosc musi sie zgadzac: 1,5 s poprawki na 2,0 s fragmentu -> odmowa, nic nie ruszone
        const auto refused = zs::replaceRecordedRange (ow, cw, 0.5, 2.5, true);
        ok (refused.applied == false && ow.getSize() == origBytes && cw.existsAsFile()
                && dir.getChildFile ("Odcinek_2026-11-27__miks.wav").existsAsFile(),
            "podmiana: poprawka krotsza niz fragment przy podkladzie -> odmowa, pliki nietkniete");

        const auto r = zs::replaceRecordedRange (ow, cw, 1.0, 2.0, false);
        zs::LoadedTake t; juce::String err;
        const bool loaded = zs::loadTake (ow, t, err);
        ok (r.applied && loaded && t.mono.size() == orig.size() - (size_t) sr + corr.size(),
            "podmiana: dlugosc = 3,0 - 1,0 + 1,5 s");
        bool head = loaded;
        for (size_t i = 0; head && i < (size_t) sr; ++i) head = t.mono[i] == orig[i];
        bool tail = loaded;
        for (size_t i = 0; tail && i < (size_t) sr; ++i) tail = t.mono[t.mono.size() - 1 - i] == orig[orig.size() - 1 - i];
        ok (head && tail, "podmiana: przed i po fragmencie probki bit w bit");
        ok (std::abs (r.removedSec - (-0.5)) < 1e-6, "podmiana: removedSec = -0,5 s");
        ok (r.rawCopy.existsAsFile() && r.rawCopy.getParentDirectory().getFileName() == "surowe"
                && r.rawCopy.getSize() == origBytes,
            "podmiana: oryginal w 'surowe', ten sam rozmiar");
        ok (r.rawCopy.getSiblingFile (r.rawCopy.getFileNameWithoutExtension() + ".wersy.txt").existsAsFile(),
            "podmiana: zapis wersow oryginalu w 'surowe'");
        ok (! cw.existsAsFile() && ! cw.getSiblingFile ("Odcinek poprawka_2026-11-27.wersy.txt").existsAsFile()
                && r.correctionCopy.existsAsFile() && r.correctionCopy.getParentDirectory().getFileName() == "surowe",
            "podmiana: plik poprawki przeniesiony do 'surowe' (nie ma go na liscie nagran)");
        ok (! doneMp3.existsAsFile() && ! zs::gotowe::sidecar (ow).existsAsFile() && ! zs::gotowe::hasMix (ow),
            "podmiana: gotowy odcinek sprzed poprawki odsuniety do 'surowe'");
        ok (r.staleMixes == 3 && ! dir.getChildFile ("Odcinek_2026-11-27__miks.wav").existsAsFile()
                && ! dir.getChildFile ("Odcinek_2026-11-27__miks.mp3").existsAsFile(),
            "podmiana: stary miks (wav i mp3) przeniesiony do 'surowe'");
        ok (dir.findChildFiles (juce::File::findFiles, false, "*.tmp*").isEmpty(), "podmiana: brak plikow tymczasowych");
        ok (dir.findChildFiles (juce::File::findFiles, false, "Odcinek*").size() == 2,
            "podmiana: w folderze nagran zostaje tylko nagranie i jego zapis wersow");

        {
            namespace G = zs::gotowe;
            const auto sn = G::safeName (juce::String::fromUTF8 ("Rozmowa: \"Żółć\" / 2?"));
            ok (! sn.containsAnyOf ("\\/:*?\"<>|") && sn.contains (juce::String::fromUTF8 ("Żółć")),
                "gotowe: nazwa bez znakow zakazanych w Windows");
            ok (G::safeName (juce::String::fromUTF8 ("Żółć.  ")) == juce::String::fromUTF8 ("Żółć") && G::safeName ("") == "Odcinek",
                "gotowe: polskie litery zostaja, bez kropki na koncu, pusta -> Odcinek");
            const auto fd = dir.getChildFile ("kolizja"); fd.createDirectory();
            ok (G::freeTarget (fd, "A").getFileName() == "A.wav", "gotowe: bez kolizji bez numeru");
            fd.getChildFile ("A.mp3").replaceWithText ("x");
            ok (G::freeTarget (fd, "A").getFileName() == "A (2).wav", "gotowe: kolizja -> (2)");
            ok (G::titleFromRecording (juce::File ("/x/Odcinek 5_2026-11-28_10-15-00(2).wav")) == "Odcinek 5",
                "gotowe: tytul z nagrania z numerem kolizji");
            fd.deleteRecursively();
        }
        // z podkladem (stala dlugosc): blok nagrany przed rozbiegiem (QA W6)
        // pomijany — poprawka = ten sam sinus po 512 probkach smieci
        const auto lw = dir.getChildFile ("Lead_2026-11-27.wav");
        const auto lc = dir.getChildFile ("Lead poprawka_2026-11-27.wav");
        std::vector<float> lcorr (512, 0.9f);
        lcorr.insert (lcorr.end(), orig.begin() + (long) sr, orig.begin() + (long) (2 * sr));
        writeWav (lw, orig); writeWav (lc, lcorr);
        const auto lr = zs::replaceRecordedRange (lw, lc, 1.0, 2.0, true, 512);
        zs::LoadedTake lt; juce::String lerr;
        double worst = 1.0;
        if (lr.applied && zs::loadTake (lw, lt, lerr) && lt.mono.size() == orig.size())
        {
            worst = 0.0;
            for (size_t i = 0; i < orig.size(); ++i) worst = std::max (worst, (double) std::abs (lt.mono[i] - orig[i]));
        }
        ok (worst < 1e-5, "podmiana z podkladem: probki sprzed rozbiegu pominiete, wynik = oryginal");
        ok (refused.error.contains (juce::String::fromUTF8 ("krótsza")),
            "podmiana: komunikat bledu z polskimi znakami (UTF-8)");

        // QA B1: nagranie po przycieciu ciszy mono 24-bit, poprawka z wejscia
        // stereo 32-bit float -> poprawka sprowadzona do mono, podmiana sie udaje
        const auto writeAny = [&] (const juce::File& f, const std::vector<float>& l, const std::vector<float>& r2,
                                   int chans, int bits, double rate)
        {
            juce::WavAudioFormat fmt;
            std::unique_ptr<juce::AudioFormatWriter> w (fmt.createWriterFor (f.createOutputStream().release(), rate, (unsigned) chans, bits, {}, 0));
            const float* p[2] = { l.data(), r2.data() };
            w->writeFromFloatArrays (p, chans, (int) l.size());
        };
        const auto mw = dir.getChildFile ("Mono_2026-11-29.wav");
        const auto mc = dir.getChildFile ("Mono poprawka_2026-11-29.wav");
        std::vector<float> slice (orig.begin() + (long) sr, orig.begin() + (long) (2 * sr));
        writeAny (mw, orig, orig, 1, 24, sr);
        writeAny (mc, slice, slice, 2, 32, sr);
        const auto mr = zs::replaceRecordedRange (mw, mc, 1.0, 2.0, true);
        zs::LoadedTake mt; juce::String merr;
        double mworst = 1.0;
        const bool mload = mr.applied && zs::loadTake (mw, mt, merr);
        if (mload && mt.mono.size() == orig.size())
        {
            mworst = 0.0;
            for (size_t i = 0; i < orig.size(); ++i) mworst = std::max (mworst, (double) std::abs (mt.mono[i] - orig[i]));
        }
        ok (mr.applied, "B1: oryginal mono 24-bit + poprawka stereo float -> podmiana sie udaje (" + mr.error + ")");
        ok (mload && mt.channels == 1 && mt.bits == 24 && mt.mono.size() == orig.size(),
            "B1: wynik mono 24-bit, dlugosc bez zmian");
        ok (mworst < 1e-4, "B1: wyrownanie - wynik = oryginal (roznica " + juce::String (mworst, 7) + ")");

        // dowolna dlugosc + stereo oryginal z poprawka mono 44,1 kHz
        const auto sw = dir.getChildFile ("Stereo_2026-11-29.wav");
        const auto sc = dir.getChildFile ("Stereo poprawka_2026-11-29.wav");
        std::vector<float> c441 ((size_t) (44100 * 1.5));
        for (size_t i = 0; i < c441.size(); ++i) c441[i] = (float) (0.2 * std::sin (2 * M_PI * 220.0 * i / 44100.0));
        writeAny (sw, orig, orig, 2, 24, sr);
        writeAny (sc, c441, c441, 1, 16, 44100.0);
        const auto sres = zs::replaceRecordedRange (sw, sc, 1.0, 2.0, false);
        zs::LoadedTake st; juce::String serr;
        const bool sload = sres.applied && zs::loadTake (sw, st, serr);
        ok (sload && st.channels == 2 && st.bits == 24 && std::abs (st.sr - sr) < 0.1
                && st.mono.size() == orig.size() - (size_t) sr + (size_t) (sr * 1.5),
            "poprawka mono 44,1 kHz w nagraniu stereo 48 kHz: 2 kanaly, dlugosc 3,5 s");
        bool same = sload;
        for (int i = 0; same && i < st.buf.getNumSamples(); ++i) same = st.buf.getSample (0, i) == st.buf.getSample (1, i);
        ok (same, "poprawka mono w obu kanalach");

        // QA W2: zapis zmian z pamieci zachowuje kanaly i format oryginalu
        const auto ew = dir.getChildFile ("Edycja_2026-11-29.wav");
        const auto et = dir.getChildFile ("Edycja_2026-11-29.zmiany.tmp.wav");
        std::vector<float> left (orig), right (orig.size());
        for (size_t i = 0; i < right.size(); ++i) right[i] = (float) (0.3 * std::sin (2 * M_PI * 330.0 * i / sr));
        writeAny (ew, left, right, 2, 32, sr);
        std::vector<zs::DiskEdit> edits { { 2.5, 3.0, false }, { 0.0, 0.4, false }, { 1.0, 1.2, true } };
        zs::LoadedTake src; juce::String eerr;
        zs::loadTake (ew, src, eerr);
        std::vector<float> monoNow = src.mono;
        for (const auto& e : edits)
        {
            if (e.mute) tw::BackingEdit::muteRange (monoNow, sr, e.from, e.to);
            else { std::vector<float> o; zs::cutRange (monoNow, sr, e.from, e.to, o); monoNow = o; }
        }
        const bool wroteEdit = zs::writeEditedTake (ew, et, monoNow, sr, edits, eerr);
        zs::LoadedTake ed;
        const bool edLoad = wroteEdit && zs::loadTake (et, ed, eerr);
        ok (edLoad && ed.channels == 2 && ed.bits == 32 && std::abs (ed.sr - sr) < 0.1 && ed.mono.size() == monoNow.size(),
            "zapis zmian: stereo 32-bit zostaje stereo 32-bit, dlugosc jak w pamieci");
        double ewDiff = 0.0, lrDiff = 0.0;
        for (size_t i = 0; edLoad && i < monoNow.size(); ++i)
        {
            ewDiff = std::max (ewDiff, (double) std::abs (ed.mono[i] - monoNow[i]));
            lrDiff = std::max (lrDiff, (double) std::abs (ed.buf.getSample (0, (int) i) - ed.buf.getSample (1, (int) i)));
        }
        ok (edLoad && ewDiff < 1e-5 && lrDiff > 0.1, "zapis zmian: srednia kanalow = pamiec, kanaly rozne (stereo nie przepada)");
        const auto mono24 = dir.getChildFile ("Edycja24_2026-11-29.wav");
        writeAny (mono24, orig, orig, 1, 24, sr);
        zs::LoadedTake m24; juce::String m24err;
        zs::loadTake (mono24, m24, m24err);
        std::vector<float> m24now; zs::cutRange (m24.mono, sr, 0.0, 0.4, m24now);
        const auto m24tmp = dir.getChildFile ("Edycja24.zmiany.tmp.wav");
        zs::LoadedTake m24out;
        ok (zs::writeEditedTake (mono24, m24tmp, m24now, sr, { { 0.0, 0.4, false } }, m24err)
                && zs::loadTake (m24tmp, m24out, m24err) && m24out.channels == 1 && m24out.bits == 24
                && m24out.mono.size() == m24now.size(),
            "zapis zmian: mono 24-bit zostaje mono 24-bit");
    }

    dir.deleteRecursively();
    std::cout << "\n" << (errors == 0 ? "wszystko przeszlo" : "SA BLEDY") << " (" << checks << " sprawdzen)\n\n";
    return errors;
}
