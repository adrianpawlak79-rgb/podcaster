#pragma once
/*
    FinishedFiles.h — gdzie leza gotowe odcinki i jak sie nazywaja.

    Audyt 29.11 (wszyscy): plik "Odcinek 5_2026-11-28_10-15-00__miks.mp3"
    nic laikowi nie mowi. Gotowy odcinek nazywa sie jak odcinek
    ("Odcinek 5.mp3"), a numer dostaje tylko przy kolizji ("Odcinek 5 (2).mp3").

    Pliki ida do podfolderu "Gotowe odcinki" w folderze nagran: nie mieszaja
    sie z surowymi nagraniami (ekran startowy pokazuje tylko nagrania z
    folderu glownego) i nie moga nadpisac nagrania o tej samej nazwie.
    Obok nagrania zostaje maly plik "<nagranie>.gotowe.txt" z pelnymi
    sciezkami gotowych plikow — po nim ekran startowy wie, ze nagranie ma
    gotowy miks, a poprawka (PunchFile.h) odsuwa nieaktualny miks.
*/
#include <juce_core/juce_core.h>
#include <regex>

namespace zs::gotowe
{
    inline juce::String folderName() { return juce::String::fromUTF8 ("Gotowe odcinki"); }

    /** Folder gotowych odcinkow dla nagrania. */
    inline juce::File folderFor (const juce::File& recording)
    {
        return recording.getParentDirectory().getChildFile (folderName());
    }

    /** Plik z lista gotowych plikow, obok nagrania. */
    inline juce::File sidecar (const juce::File& recording)
    {
        return recording.getSiblingFile (recording.getFileNameWithoutExtension() + ".gotowe.txt");
    }

    /** Tytul odcinka z nazwy nagrania: bez "__..." i bez znacznika czasu,
        ktory dopisuje Recorder ("Odcinek 5_2026-11-28_10-15-00"). */
    inline juce::String titleFromRecording (const juce::File& recording)
    {
        auto name = recording.getFileNameWithoutExtension().upToFirstOccurrenceOf ("__", false, false).toStdString();
        static const std::regex stamp (R"(_\d{4}-\d{2}-\d{2}_\d{2}-\d{2}-\d{2}( ?\(\d+\))?$)");
        const auto bare = std::regex_replace (name, stamp, "");
        if (! bare.empty()) name = bare;
        return juce::String::fromUTF8 (name.c_str()).trim();
    }

    /** Nazwa bezpieczna dla Windows: bez \ / : * ? " < > | i znakow sterujacych,
        bez kropek i spacji na koncu, bez nazw zarezerwowanych (CON, NUL...).
        Polskie litery zostaja. Pusta -> "Odcinek". */
    inline juce::String safeName (const juce::String& title)
    {
        juce::String out;
        for (auto p = title.getCharPointer(); ! p.isEmpty(); ++p)
        {
            const auto c = *p;
            if (c < 32 || juce::String ("\\/:*?\"<>|").containsChar (c)) out << ' ';
            else out << juce::String::charToString (c);
        }
        out = out.replace ("  ", " ").trim();
        while (out.endsWithChar ('.') || out.endsWithChar (' ')) out = out.dropLastCharacters (1);
        if (out.length() > 80) out = out.substring (0, 80).trimEnd();
        const auto upper = out.toUpperCase();
        for (const char* r : { "CON", "PRN", "AUX", "NUL", "COM1", "COM2", "COM3", "COM4", "LPT1", "LPT2", "LPT3" })
            if (upper == r) out << " (odcinek)";
        return out.isEmpty() ? juce::String::fromUTF8 ("Odcinek") : out;
    }

    /** Wolny WAV w folderze: "<nazwa>.wav", przy kolizji "<nazwa> (2).wav" itd.
        Kolizja liczy sie dla WAV i MP3 naraz — para ma ta sama nazwe. */
    inline juce::File freeTarget (const juce::File& folder, const juce::String& name)
    {
        auto t = folder.getChildFile (name + ".wav");
        for (int n = 2; t.existsAsFile() || t.withFileExtension ("mp3").existsAsFile(); ++n)
            t = folder.getChildFile (name + " (" + juce::String (n) + ").wav");
        return t;
    }

    /** Gotowe pliki zapisane z tego nagrania (istniejace). */
    inline juce::Array<juce::File> listed (const juce::File& recording)
    {
        juce::Array<juce::File> out;
        juce::StringArray lines;
        lines.addLines (sidecar (recording).loadFileAsString());
        for (const auto& l : lines)
            if (l.trim().isNotEmpty() && juce::File::isAbsolutePath (l.trim()))
            {
                const juce::File f (l.trim());
                if (f.existsAsFile()) out.add (f);
            }
        return out;
    }

    /** Dopisuje gotowe pliki do listy przy nagraniu. */
    inline bool remember (const juce::File& recording, const juce::Array<juce::File>& files)
    {
        juce::String text = sidecar (recording).loadFileAsString();
        for (const auto& f : files)
            if (f != juce::File()) text << f.getFullPathName() << "\n";
        return sidecar (recording).replaceWithText (text);
    }

    /** Czy nagranie ma gotowy miks (nowy zapis albo dawne "__miks"). */
    inline bool hasMix (const juce::File& recording)
    {
        return ! listed (recording).isEmpty()
            || recording.getSiblingFile (recording.getFileNameWithoutExtension() + "__miks.wav").existsAsFile();
    }

    /** Sciezka skrocona srodkiem: "C:\Users\Ma…\Gotowe odcinki". */
    inline juce::String elideMiddle (const juce::String& s, int maxChars)
    {
        if (maxChars < 8 || s.length() <= maxChars) return s;
        const int tail = (maxChars - 1) * 3 / 5, head = maxChars - 1 - tail;
        return s.substring (0, head) + juce::String::fromUTF8 ("…") + s.substring (s.length() - tail);
    }
}
