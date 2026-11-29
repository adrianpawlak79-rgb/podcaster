/*
    ReviewComponent.h — ekran po nagraniu.

    ---------------------------------------------------------------------------
    CO JEST W PANELU BOCZNYM

    Jedno zdanie: czy to sie nadaje. Nie liczby, nie wykres — zdanie. Czlowiek,
    ktory wlasnie skonczyl mowic, potrzebuje najpierw wiedziec, czy moze
    odejsc od mikrofonu. Wszystko inne jest uzasadnieniem tej jednej
    odpowiedzi i stoi nizej w przewijanym panelu.

    ---------------------------------------------------------------------------
    OS CZASU

    Przebieg nagrania, a pod nim kolorowe kawalki: czerwone to rzeczy, ktorych
    miks nie naprawi, zolte i szare to te, ktore naprawil. Klikniecie w os
    przewija odsluch — bo jedyne sensowne pytanie przy takiej liscie to "jak to
    brzmi w tym miejscu", a nie "ile wynosi".

    Przebieg jest rysowany z PO albo z PRZED, zaleznie od tego, co wlasnie
    gra — zeby bylo widac, co kompresja zrobila z dynamika. To jest ta sama
    informacja, ktora w DAW-ie czyta sie z dwoch sciezek obok siebie.

    ---------------------------------------------------------------------------
    PRZED / PO

    Jeden przycisk i spacja. Pozycja jest wspolna, wiec przelaczenie w polowie
    frazy pokazuje te sama fraze w drugiej wersji. To jedyne pytanie na tym
    ekranie, na ktore liczby nie odpowiadaja, a ucho odpowiada w sekunde.

    ---------------------------------------------------------------------------
    DLACZEGO MIKS LICZY SIE W TLE

    Minuta mowy to kilka sekund pracy lancucha. Robione w watku interfejsu
    zamraza okno — a zamrozone okno nie wyglada na "licze", tylko na "zawiesil
    sie" i czlowiek zabija program. Wiec liczy watek roboczy, a ekran pokazuje
    pasek i pisze, na czym stoi.
*/

#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "DSP/TakeReview.h"
#include "DSP/CutEdit.h"
#include "Look.h"
#include "ScreenFrame.h"
#include "TourOverlay.h"
#include "AssistantToggle.h"
#include "StepBar.h"
#include "Recorder.h"
#include "Wav.h"
#include "Mp3.h"
#include "Id3.h"
#include "Version.h"
#include "MixChainView.h"
#include "ReadMono.h"
#include "CutReviewPanel.h"
#include "Backing.h"
#include "Trace.h"
#include "DSP/BackingEdit.h"
#include "DSP/Mix/MusicBed.h"
#include "DSP/Doubts.h"
#include "DSP/LineLog.h"
#include "PunchFile.h"
#include "FinishedFiles.h"
#include <limits>
#include <memory>
#include <regex>
#include <thread>

class MixStyleCard : public juce::Component, public juce::SettableTooltipClient
{
public:
    std::function<void()> onClick;
    void setText (juce::String title, juce::String description)
    { heading = std::move (title); detail = std::move (description); repaint(); }
    void setSelected (bool s) { selected = s; repaint(); }
    /** Sama nazwa, bez opisu — gdy brak miejsca (960x640 z zaawansowanymi). */
    void setCompact (bool c) { if (c != compact) { compact = c; repaint(); } }
    void mouseUp (const juce::MouseEvent& e) override
    { if (e.mouseWasClicked() && isEnabled() && onClick) onClick(); }
    void paint (juce::Graphics& g) override
    {
        using I = zs::Ink;
        auto r = getLocalBounds().toFloat();
        if (isMouseOver() && isEnabled()) r = r.reduced (0.5f);
        if (! selected && isEnabled()) zs::Depth::shadow (g, r, 8.0f, 5.0f, 0.25f, 2.0f);
        g.setColour (selected ? I::panel().brighter (0.08f) : I::panel());
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (selected ? I::accent() : I::edge());
        g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, selected ? 2.0f : 1.0f);
        auto copy = getLocalBounds().reduced (12, compact ? 0 : 8);
        g.setColour (I::textNow()); g.setFont (juce::Font (zs::type::small, juce::Font::bold));
        if (compact) { g.drawText (heading, copy, juce::Justification::centred, true); return; }
        g.drawText (heading, copy.removeFromTop (24), juce::Justification::centredLeft, true);
        g.setColour (I::textNext()); g.setFont (juce::Font (zs::type::small));
        g.drawFittedText (detail, copy, juce::Justification::topLeft, 2);
    }
private:
    juce::String heading, detail;
    bool selected = false, compact = false;
};

/** Przelacznik "Przed miksem | Po miksie": dwa segmenty, wybrany podswietlony
    jak karta brzmienia. Klik w segment wybiera go; Tab przelacza (ReviewComponent).
    Zamiast napisu "slychac: po miksie", ktory nie wygladal na przycisk (UX W3). */
class MixAbSwitch : public juce::TextButton
{
public:
    void setAfter (bool a) { if (a != after) { after = a; repaint(); } }
    bool isAfter() const { return after; }
    /** Ktory segment kliknieto ostatnio myszka (-1: klawiatura). */
    int takePicked() { return std::exchange (picked, -1); }
    void mouseDown (const juce::MouseEvent& e) override
    { picked = segments().second.contains (e.getPosition()) ? 1 : 0; juce::TextButton::mouseDown (e); }
    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        using I = zs::Ink;
        auto [before, afterR] = segments();
        const auto mouse = getMouseXYRelative();
        for (int i = 0; i < 2; ++i)
        {
            const auto seg = (i == 0 ? before : afterR);
            const bool sel = (i == 1) == after;
            auto rf = seg.toFloat();
            const bool hot = over && isEnabled() && ! sel && seg.contains (mouse);
            g.setColour (sel ? I::panel().brighter (0.08f) : hot ? I::panel().brighter (0.03f) : I::bg());
            g.fillRoundedRectangle (rf, 7.0f);
            g.setColour (sel && isEnabled() ? I::accent() : I::edge());
            g.drawRoundedRectangle (rf.reduced (sel ? 1.0f : 0.5f), 7.0f, sel ? 2.0f : 1.0f);
            g.setColour ((sel ? I::textNow() : I::textNext()).withMultipliedAlpha (isEnabled() ? 1.0f : 0.5f));
            g.setFont (juce::Font (zs::type::small, sel ? juce::Font::bold : juce::Font::plain));
            g.drawText (i == 0 ? PL ("Przed miksem") : PL ("Po miksie"), seg, juce::Justification::centred, true);
        }
        auto key = keyArea();
        if (! key.isEmpty())
        {
            g.setColour (I::textDim());
            g.drawRoundedRectangle (key.toFloat().reduced (0.5f, 6.5f), 4.0f, 1.0f);
            g.setFont (juce::Font (zs::type::tiny, juce::Font::bold));
            g.drawText ("Tab", key, juce::Justification::centred);
        }
    }
private:
    bool after = true;
    int picked = -1;
    juce::Rectangle<int> keyArea() const
    { return getWidth() >= 236 ? getLocalBounds().removeFromRight (40).withTrimmedLeft (6) : juce::Rectangle<int>(); }
    std::pair<juce::Rectangle<int>, juce::Rectangle<int>> segments() const
    {
        auto r = getLocalBounds();
        if (! keyArea().isEmpty()) r.removeFromRight (40);
        auto left = r.removeFromLeft (r.getWidth() / 2);
        left.removeFromRight (2); r.removeFromLeft (2);
        return { left, r };
    }
};

//==============================================================================
namespace plr
{
    /** Liczba z jedną cyfrą po przecinku, z prawdziwym minusem (−) zamiast łącznika. */
    inline juce::String plNumber (double v)
    {
        auto s = juce::String (v, 1).replace (".", ",");
        if (s.startsWithChar ('-')) s = juce::String::charToString ((juce::juce_wchar) 0x2212) + s.substring (1);
        return s;
    }

    /** Nazwa rodzaju zdarzenia. Ta sama co na liscie w trakcie nagrywania —
        czlowiek ma rozpoznac na osi to, co widzial przed chwila. */
    inline juce::String kind (tw::Kind k)
    {
        switch (k)
        {
            case tw::Kind::DigitalSilence: return "cisza cyfrowa";
            case tw::Kind::Clipping:       return "przester";
            case tw::Kind::TooHot:         return PL ("za wysoki poziom");
            case tw::Kind::Plosive:        return PL("uderzenie powietrza");
            case tw::Kind::MouthClick:     return "mlask";
            case tw::Kind::Breath:         return "oddech";
            case tw::Kind::Sibilance:      return PL("ostre s lub sz");
            case tw::Kind::OffAxis:        return PL ("odsunięcie");
            case tw::Kind::LevelDrift:     return PL ("poziom odjeżdża");
            case tw::Kind::NoiseRise:      return PL ("szum tła");
            case tw::Kind::Hum:            return PL ("brum z sieci");
            case tw::Kind::FalseStart:     return PL ("zły start");
            case tw::Kind::LowLevel:       return "za cicho";
        }
        return "?";
    }

    inline juce::String clock (double s)
    {
        const int t = (int) s;
        return juce::String::formatted ("%d:%02d", t / 60, t % 60);
    }
}

//==============================================================================
class ReviewComponent : public juce::Component,
                        private juce::Timer,
                        private juce::Thread
{
public:
    using Ink = zs::Ink;

    /** Wolane, gdy czlowiek chce wrocic do nagrywania. */
    std::function<void()> onClose;
    std::function<void(double, double, const std::vector<float>&, double)> onReplaceSelection;
    std::function<void()> onUndoReplacement;
    void setReplacementUndoAvailable (bool available) { replacementUndoAvailable = available; updateMontageButtons(); resized(); repaint(); }
    /** Po poprawce: dwa szwy jako znaczniki watpliwosci na fali (pomaranczowe). */
    void showReplacementSeams (double from, double to)
    {
        replacementSeams = { juce::jmax (0.0, from), juce::jmax (from, to) };
        rebuildDoubts();
        updateMontageButtons(); repaint();
    }
    /** Nastepne wczytanie to nagranie po poprawce fragmentu (albo powrot z niej):
        bez przycinania ciszy, od razu "Posluchaj i popraw" (miks przy "Dalej: miks"). */
    /** inserted=false: poprawka nie weszla (odrzucona, przerwana, blad) —
        bez "Nowy fragment wstawiony" nad fala (QA W5). */
    void expectReplacementReload (bool inserted = true) { replacementReload = true; replacementInserted = inserted; }
    /** Przejście do przygotowania z paska kroków; bieżący montaż zostaje w pamięci. */
    std::function<void()> onGoToPreparation;
    /** Powrót do istniejącego ekranu startowego z paska workflow. */
    std::function<void()> onGoToStart;
    std::function<void()> onOpenSettings;

    /** Przelacznik "Asystent" obok Pomocy: Main zapamietuje wybor i pilnuje reszty ekranow. */
    std::function<void (bool on)> onToggleAssistant;
    void setAssistantOn (bool on) { assistToggle.setOn (on); }
    /** Pomoc: numer kroku programu (3 miks, 4 posluchaj calosci, 5 po zapisie) — okno pomocy otwiera sie na nim. */
    std::function<void (int flowStep)> onOpenHelp;
    /** Autor odcinkow z Ustawien (tag ID3 w MP3); brak = puste pole autora. */
    std::function<juce::String()> authorProvider;
    /** "Nowy odcinek" na ekranie Gotowe: do ekranu startowego. */
    std::function<void()> onNewProject;

    /** Co kreator zmierzyl w pokoju. Ustawiac przed load(): miks szuka wtedy
        w nagraniu przydzwieku, ktory slyszal kreator, i porownuje tlo. */
    void setRoom (const mix::RoomCheck& r) { wish.room = r; }

    /** Wzorzec brzmienia z ustawien (pusty = brak). */
    void setVoiceProfile (const mix::VoiceProfile& p) { wish.profile = p; }
    /** "Zapamietaj to brzmienie": tekst wzorca do zapisania w ustawieniach. */
    std::function<void (const juce::String&)> onRememberProfile;

    //==========================================================================
    explicit ReviewComponent (Recorder& r)
        : juce::Thread ("miks po nagraniu"), recorder (r)
    {
        setWantsKeyboardFocus (true);

        settingsButton.setButtonText (PL("Ustawienia"));
        settingsButton.onClick = [this] { if (onOpenSettings) onOpenSettings(); };
        addAndMakeVisible (settingsButton);
        helpButton.setButtonText (PL("Pomoc"));
        helpButton.setTooltip (PL("Jak to działa, skróty klawiszy i co robić, gdy coś nie działa (F1)"));
        helpButton.onClick = [this] { if (onOpenHelp) onOpenHelp (flowStepNow()); };
        addAndMakeVisible (helpButton);
        assistToggle.onClick = [this] { if (onToggleAssistant) onToggleAssistant (assistToggle.getToggleState()); assistToggle.setOn (assistToggle.getToggleState()); };
        addAndMakeVisible (assistToggle);

        formats.registerBasicFormats();

        setPlayLabel (false);
        playButton.onClick = [this] { togglePlay(); };
        addAndMakeVisible (playButton);

        abButton.setTooltip (PL ("Porównaj: surowe nagranie albo gotowy miks (klawisz Tab)"));
        abButton.setWantsKeyboardFocus (false);      // Tab i spacja zostaja dla ekranu
        abButton.onClick = [this]
        {
            const int seg = abButton.takePicked();
            if (seg >= 0 && (seg == 1) == player.showingAfter()) return;   // juz wybrany
            toggleAb();
        };
        addAndMakeVisible (abButton);

        // Trzy brzmienia (Decide::Style), wszystkie do tej samej glosnosci —
        // przelaczenie liczy miks od nowa i zostaje do konca sesji.
        for (int i = 0; i < 3; ++i)
        {
            const auto st = static_cast<mix::Decide::Style> (i);
            styleCards[i].setText (PL (mix::Decide::styleName (st)),
                st == mix::Decide::Style::Delikatny ? PL ("Naturalny głos, tylko lekko wyrównany.")
              : st == mix::Decide::Style::Mocny ? PL ("Gęściej i wyraźniej, jak w radiu.")
                                                : PL ("Równe, bliskie brzmienie do podcastu."));
            styleCards[i].onClick = [this, st] { ++activity.styles; chooseStyle (st); };
            styleCards[i].setTooltip (st == mix::Decide::Style::Delikatny ? PL ("Naturalnie: głos prawie bez zmian, tylko równiejszy")
                                      : st == mix::Decide::Style::Mocny    ? PL ("Radiowo: gęściej i bliżej")
                                                                           : PL ("Wyrównany: jak w dobrym podcaście"));
            addAndMakeVisible (styleCards[i]);
        }
        updateStyleButtons();

        // Podklad (25.10): glosnosc muzyki wzgledem glosu i sciszanie pod glosem.
        // Zmiana sklada od nowa tylko glos z muzyka — miks glosu zostaje.
        static const char* const levelNames[3] = { "Ciszej", "Średnio", "Głośniej" };
        for (int i = 0; i < 3; ++i)
        {
            musicLevel[i].setButtonText (PL (levelNames[i]));
            musicLevel[i].setTooltip (PL ("Muzyka ") + juce::String (-musicLevels[i], 0) + PL (" dB pod głosem"));
            musicLevel[i].onClick = [this, i] { bedParams.musicDb = musicLevels[i]; remixBed(); };
            addChildComponent (musicLevel[i]);
        }
        duckButton.setButtonText (PL ("Ściszaj pod głosem"));
        duckButton.setTooltip (PL ("Gdy mówisz, muzyka schodzi o 4 dB i wraca w przerwach"));
        duckButton.onClick = [this] { bedParams.duck = duckButton.getToggleState(); remixBed(); };
        addChildComponent (duckButton);
        updateMusicButtons();

        saveButton.setButtonText (PL ("Akceptuję — miksuj całość"));
        // Kolejnosc (wlasciciel 29.11): Nagranie -> "Posluchaj i popraw" (surowe)
        // -> Miks (probka, akceptacja calosci) -> zapis i podsumowanie.
        saveButton.onClick = [this] {
            if (finalMode) goToMix();
            else if (editMode) enterFinal();
            else if (review.isPreview()) { ++activity.accepts; acceptPreview(); }
            else { ++activity.accepts; save(); }

        };
        addAndMakeVisible (saveButton);

        // "Posluchaj zaznaczenia": od poczatku do konca zaznaczenia, potem stop
        listenSelButton.setButtonText (PL ("Posłuchaj zaznaczenia"));
        listenSelButton.onClick = [this] { if (hasSelection()) playRange (cutFrom, cutTo); };
        addChildComponent (listenSelButton);
        // Podejrzane miejsca: po kolei, 2 s przed i 2 s po (Doubts.h)
        doubtsButton.onClick = [this] { nextDoubt(); };
        addChildComponent (doubtsButton);
        keepButton.setButtonText (PL ("Zostaw"));
        keepButton.setTooltip (PL ("To miejsce jest w porządku — przejdź do następnego"));
        keepButton.onClick = [this] { keepDoubt(); };
        addChildComponent (keepButton);
        trimUndoButton.setButtonText (PL ("Cofnij"));
        trimUndoButton.setTooltip (PL ("Przywróć ciszę na początku i końcu nagrania"));
        trimUndoButton.onClick = [this] { undoEdgeTrim(); };
        addChildComponent (trimUndoButton);
        // przyciski karty dzialaja od razu na biezacym miejscu (bez wczesniejszego odsluchu)
        doubtCutButton.onClick = [this] { ensureDoubtSelection(); cutSelection(); };
        doubtFixButton.onClick = [this] { ensureDoubtSelection(); recordCorrection(); };
        doubtFixButton.setButtonText (PL ("Nagraj poprawkę"));
        addChildComponent (doubtCutButton); addChildComponent (doubtFixButton);

        savedPath.setJustification (juce::Justification::centred);

        // Jeden przycisk glowny: zapis wybranego fragmentu. Reszta drugorzedna.
        zs::Look::setKind (saveButton, zs::ui::ButtonKind::Primary);

        // Zdania programu w polu tekstowym, a nie malowane recznie.
        //
        // Malowane konczyly sie tam, gdzie konczylo sie okno: przy dziewieciu
        // zdaniach i oknie 940x620 ostatnie dwa po prostu nie istnialy na
        // ekranie i nic tego nie zdradzalo. Pole przewija sie samo, a przy
        // okazji pozwala zaznaczyc i skopiowac liczbe — co jest potrzebne
        // dokladnie wtedy, gdy program pisze "zglos to".
        words.setMultiLine (true);
        words.setReadOnly (true);
        words.setScrollbarsShown (true);
        words.setCaretVisible (false);
        words.setFont (juce::Font (zs::type::small));
        words.setColour (juce::TextEditor::backgroundColourId, Ink::bg());
        words.setColour (juce::TextEditor::textColourId,       Ink::textNext());
        words.setColour (juce::TextEditor::outlineColourId,    juce::Colours::transparentBlack);
        words.setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
        words.setColour (juce::TextEditor::highlightColourId,  Ink::edge());
        addAndMakeVisible (words);
        assessment.setMultiLine (true);
        assessment.setReadOnly (true);
        assessment.setCaretVisible (false);
        assessment.setScrollbarsShown (true);
        assessment.setFont (juce::Font (zs::type::small));
        assessment.setColour (juce::TextEditor::backgroundColourId, Ink::bar());
        assessment.setColour (juce::TextEditor::textColourId, Ink::textNext());
        assessment.setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
        assessment.setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
        assessment.setIndents (0, 4);                      // rowno z naglowkiem panelu (bylo 5 px w prawo)
        addAndMakeVisible (assessment);
        // Miks na koncu (ustalone 13.10, ZADANIA zad. 11): najpierw odsluch i montaz
        // SUROWEGO nagrania, potem raz liczony miks z wyborem brzmienia, potem zapis.
        // Kolejnosc po uwagach wlasciciela (29.11, test na Windows): najpierw
        // "Posluchaj i popraw" na SUROWYM nagraniu (ciecia bez przeliczania —
        // miksu jeszcze nie ma), potem Miks (probka, calosc) i zapis.
        flow.setSteps ({ PL("Ekran startowy"), PL("Przygotowanie"), PL("Nagranie"),
                         PL("Posłuchaj i popraw"), PL("Miks") });
        flow.setTileMode();
        flow.canClickStep = [this] (int step)
        {
            if (isThreadRunning() || job != nullptr) return false;
            if (step == 0 || step == 1 || step == 2) return true;
            const bool take = review.stage() != zs::TakeReview::Stage::Empty && cutPanel.empty();
            if (step == 3) return take && ! finalMode;
            if (step == 4) return take && (finalMode || doneMode);
            return false;
        };
        flow.onStepClick = [this] (int step)
        {
            if (step == 0) { if (onGoToStart) onGoToStart(); }
            else if (step == 1) { if (onGoToPreparation) onGoToPreparation(); }
            else if (step == 2) askBackToRecording();
            else if (step == 3) enterFinal();
            else if (step == 4) goToMix();
        };
        addAndMakeVisible (flow);

        editToggle.setButtonText(PL("← Posłuchaj i popraw"));
        editToggle.onClick=[this] { enterFinal(); };
        detailsToggle.setButtonText(PL("Zaawansowane ustawienia"));
        detailsToggle.onClick=[this] { detailsMode=!detailsMode;resized();repaint(); };
        // Tor miksu: kazda zmiana to miks od nowa w tle, jak zmiana brzmienia.
        defaultsButton.setButtonText (PL ("Przywróć ustawienia domyślne"));
        defaultsButton.onClick = [this] { chainView.resetAll(); };
        addChildComponent (defaultsButton);
        chainView.onChange = [this] (const mix::Tweaks& t)
        {
            tweaks = t;
            defaultsButton.setEnabled (chainView.canReset());
            if (! mixReady()) return;
            note = PL ("Miks z Twoimi zmianami liczy się…");
            styleNote = true;
            startMix();
            repaint();
        };
        chainPort.setViewedComponent (&chainView, false);
        chainPort.setScrollBarsShown (true, false);
        addChildComponent (chainPort);
        // Powiekszenie fali: wokol igly (kolko myszy — wokol kursora).
        zoomIn.setButtonText ("+"); zoomOut.setButtonText (PL ("−")); zoomAllButton.setButtonText (PL ("Całość"));
        zoomIn.setTooltip (PL ("Powiększ falę (kółko myszy albo +)"));
        zoomOut.setTooltip (PL ("Pomniejsz falę (kółko myszy albo −)"));
        zoomAllButton.setTooltip (PL ("Całe nagranie (0)"));
        zoomIn.onClick  = [this] { if (canEdit()) zoomBy (1.0 / zs::ui::review::zoomStep, player.positionSec()); };
        zoomOut.onClick = [this] { if (canEdit()) zoomBy (zs::ui::review::zoomStep, player.positionSec()); };
        zoomAllButton.onClick = [this] { zoomAll(); };
        for (auto* b : { &zoomIn, &zoomOut, &zoomAllButton }) { b->setWantsKeyboardFocus (false); addChildComponent (b); }
        addChildComponent (jobShield);
        for(auto* b:{&editToggle,&detailsToggle})addAndMakeVisible(b);
        cutButton.setButtonText(PL("Wytnij"));
        undoButton.setButtonText(PL("Cofnij"));
        replaceButton.setButtonText (PL("Nagraj poprawkę"));
        replaceButton.setTooltip (PL("Nagraj zaznaczony fragment jeszcze raz. Reszta nagrania zostaje."));
        replaceButton.onClick = [this] { recordCorrection(); };
        cutButton.onClick=[this] { cutSelection(); };
        undoButton.onClick=[this] {
            if (! canEdit() || ! finalMode) return;
            if (! undoStack.empty()) { undoCut(); return; }
            if (replacementUndoAvailable && onUndoReplacement) { onUndoReplacement(); return; }
        };
        for(auto* b:{&cutButton,&undoButton,&replaceButton}) addChildComponent(b);
        selection.setColour(juce::Label::textColourId,Ink::textNext());
        selection.setText(PL("Zaznacz fragment na fali (przeciągnij), żeby go wyciąć albo nagrać jeszcze raz."),juce::dontSendNotification);
        // Gdzie jest plik: pytanie, ktore padlo przy pierwszym prawdziwym
        // nagraniu ("nie wiem, gdzie mi sie zapisala sesja").
        folderButton.setButtonText (PL("Pokaż w folderze"));
        folderButton.onClick = [this] { (doneMode ? saved : (saved.existsAsFile() ? saved : file)).revealToUser(); };
        addAndMakeVisible (folderButton);
        copyPathButton.setButtonText (PL("Kopiuj ścieżkę"));
        copyPathButton.onClick = [this] {
            const auto f = savedMp3 != juce::File() ? savedMp3 : saved;
            if (f == juce::File()) return;
            juce::SystemClipboard::copyTextToClipboard (f.getFullPathName());
            copyPathButton.setButtonText (PL("Skopiowano ✓"));
        };
        addChildComponent (copyPathButton);
        doneEditButton.setButtonText (PL("← Posłuchaj i popraw"));
        doneEditButton.setTooltip (PL ("Wróć do „Posłuchaj i popraw”: wytnij albo nagraj poprawkę, potem miks i zapis jeszcze raz."));
        doneEditButton.onClick = [this] { enterFinal(); };
        // Nowe nagranie tego samego odcinka (ten sam tekst i podklad) — wraca
        // na ekran nagrywania jak przed #142 (QA B1). Poprawka fragmentu jest
        // na ekranie "Posluchaj i popraw" ("Nagraj poprawke").

        retakeButton.setButtonText (PL("Nagraj od nowa"));
        retakeButton.setTooltip (PL("Nowe nagranie tego samego odcinka (ten sam tekst i podkład). Obecne nagranie zostaje na dysku."));
        retakeButton.onClick = [this] { if (job == nullptr && onClose) onClose(); };
        addChildComponent (retakeButton);
        newProjectButton.setButtonText (PL("Nowy odcinek"));
        newProjectButton.setTooltip (PL("Zacznij kolejny odcinek. Ten zostaje na dysku."));
        newProjectButton.onClick = [this] { if (job == nullptr && onNewProject) onNewProject(); };
        addAndMakeVisible (doneEditButton); addChildComponent (newProjectButton);
        profileButton.onClick = [this] { rememberProfile(); };
        addAndMakeVisible (profileButton);
        for (auto* editor : { &savedPath, &savedName }) {
            editor->setMultiLine (true); editor->setReadOnly (true);
            editor->setCaretVisible (false); editor->setScrollbarsShown (true);
            editor->setFont (juce::Font (zs::type::small));
            editor->setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack);
            editor->setColour (juce::TextEditor::textColourId, Ink::textNext());
            editor->setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
            editor->setColour (juce::TextEditor::focusedOutlineColourId, Ink::edge());
            editor->setIndents (0, 0);                      // rowno z etykietami nad nim
            addAndMakeVisible (*editor);
        }
        addChildComponent(selection);
        // Dwa niebieskie uchwyty na krawedziach zaznaczenia (poprawiane mysza
        // albo strzalkami, gdy maja fokus).
        startHandle.move = [this] (double t) { moveSelectionEdge (true, t); };
        endHandle.move = [this] (double t) { moveSelectionEdge (false, t); };
        startHandle.step = [this] (double d) { moveSelectionEdge (true, cutFrom + d); };
        endHandle.step = [this] (double d) { moveSelectionEdge (false, cutTo + d); };
        startHandle.setName (PL("Początek zaznaczenia"));
        endHandle.setName (PL("Koniec zaznaczenia"));
        addChildComponent (startHandle); addChildComponent (endHandle);
        addChildComponent(cutPanel);
        cutPanel.onError = [this](const juce::String& error) { note=error; repaint(); };
        cutPanel.onListen = [this](double from, double to) { listenCut(from,to); };
        cutPanel.onApply = [this](const auto& list) { applyProposals(list); };
        updateAbText();
        startTimerHz (30);
    }

    void setRecordingDamaged(bool bad) { damagedRecording=bad; }

    ~ReviewComponent() override
    {
        recorder.attachPlayer (nullptr);

        // Watek roboczy trzyma wskazniki do naszych wektorow, wiec musi
        // skonczyc, zanim cokolwiek zniknie. stopThread czeka; signalThreadShould
        // Exit sam nie wystarcza, bo lancuch nie sprawdza flagi w srodku
        // przebiegu.
        signalThreadShouldExit();
        waitForThreadToExit(-1);
        abandonJob();
        ready.store(false);
        player.clear();
    }

    //==========================================================================
    /** Wczytuje nagranie z pliku i zaczyna liczyc miks w tle.

        Z pliku, nie z pamieci. Nagranie i tak lezy juz na dysku — a wziecie go
        stamtad znaczy, ze ekran ocenia DOKLADNIE to, co czlowiek dostal, razem
        ze skutkami zapisu. Gdyby kiedys zapis psul probki, ten ekran to pokaze,
        zamiast przepuscic. */
    /** @param waitForIt  policz miks od razu, zanim ktokolwiek zobaczy ekran.

        Istnieje po to, zeby ten ekran dalo sie OBEJRZEC przy budowaniu. Pod
        Wine, na wirtualnym ekranie, okno maluje sie raz — pierwsze malowanie
        trafia na zrzut i na tym koniec; kazde pozniejsze repaint() nie daje
        juz nowej klatki (sprawdzone: trzy zrzuty nagrania trzyminutowego, co
        dwadziescia sekund, bajt w bajt identyczne, mimo ze etap miksu w tym
        czasie sie zmienil). Czyli wszystko, co pojawia sie PO pierwszej
        klatce, jest dla zrzutu niewidoczne.

        Wiec zamiast zgadywac, jak wyglada gotowy ekran: liczymy przed
        pokazaniem okna i pierwsza klatka jest juz ta wlasciwa. Program
        uruchamiany normalnie nigdy tedy nie idzie. */
    void load (const juce::File& wavFile, std::vector<tw::Event> events,
               bool watchedLive, bool waitForIt = false, std::function<void()> then = nullptr)
    {
        signalThreadShouldExit();
        waitForThreadToExit(-1);
        abandonJob();
        ready.store(false);
        seamPlayer.clear(); seamPlaying=false;
        player.clear();
        recorder.attachPlayer (nullptr);

        const bool afterReplacement = std::exchange (replacementReload, false);
        const bool insertedNow = std::exchange (replacementInserted, true);
        previewSync = waitForIt;
        undoStack.clear(); editLog.clear(); diskEdits.clear(); untrimmed.clear(); trimHead = trimTail = 0.0; cutsDone = 0; cutSecDone = 0.0;
        replacementUndoAvailable = false; replacementSeams.clear(); cutFrom=cutTo=-1;editMode=detailsMode=finalMode=doneMode=false;
        doubts.clear(); doubtIndex = -1; hoverDoubt = -1; keptDoubts.clear(); thenFinal = false; finalHint.clear();
        words.clear(); assessment.clear(); reviewSummary.clear(); resized();
        for (auto* b : std::initializer_list<juce::Button*> { &playButton, &abButton, &saveButton, &editToggle,
                         &cutButton, &undoButton }) b->setEnabled (false);
        cutPanel.load(wavFile, {}, 48000);
        file  = wavFile;
        musicFile = zs::BackingTrack::musicFor (wavFile);
        withMusic = musicFile != juce::File();
        music = {}; bed = {}; bedRaw = {}; musicEnv = {}; musicProblem.clear();
        rawBedMono.clear(); rawBedEnv = {}; rawBedVersion = -1; bedMono.clear(); bedEnv = {};
        musicLufs = std::numeric_limits<double>::quiet_NaN(); queuedStyle = -1;
        cutButton.setButtonText (withMusic ? PL("Wycisz") : PL("Wytnij"));
        cutButton.setTooltip (withMusic ? PL("Wycisz zaznaczony głos (muzyka gra dalej, długość bez zmian) — Delete")
                                        : PL("Wytnij zaznaczony fragment z odcinka — Delete"));
        lampMarks = zs::doubt::lampFromText (lampFile (wavFile).loadFileAsString().toStdString());
        updateSelection();
        saved = juce::File(); savedMp3 = juce::File();
        folderButton.setTooltip ({});
        note.clear();
        // stara kopia nie jest juz potrzebna (godzina = 0,7 GB), a fala nie
        // moze pokazywac poprzedniego nagrania pod napisem "wczytuje"
        review.setTake ({}, 48000.0, {});
        beforeEnv = {}; afterEnv = {};
        resized();

        // Odczyt i przesluchanie w tle: godzina nagrania to ok. minuty pracy.
        struct Out { juce::String error; std::vector<float> mono, untrimmed; double rate = 48000.0;
                     double head = 0.0, tail = 0.0;   ///< przycieta cisza (s)
                     std::vector<tw::Event> events; zs::Envelope env;
                     zs::BackingTrack music; juce::String musicError; };
        auto out = std::make_shared<Out>();
        auto reader = std::shared_ptr<juce::AudioFormatReader> (formats.createReaderFor (wavFile));
        (void) events; (void) watchedLive;   // plik jest wazniejszy niz zdarzenia z nagrywania

        double expect = 0.0;
        if (reader != nullptr && reader->sampleRate > 0)
            expect = (double) reader->lengthInSamples / reader->sampleRate;

        runJob (PL ("Wczytuję i słucham nagrania…"), zs::ui::review::listenEstimateSec (expect),
            [out, reader, stop = &jobStop, musicPath = musicFile, trimEdges = ! afterReplacement]
            {
                if (reader == nullptr) { out->error = "read"; return; }
                if (reader->lengthInSamples <= 0 || reader->lengthInSamples > std::numeric_limits<int>::max()
                    || reader->sampleRate <= 0 || reader->numChannels == 0) { out->error = "size"; return; }

                // Nagrywamy mono (Recorder::writeMono), ale jesli kiedys bedzie inaczej,
                // srednia kanalow jest lepsza niz wziecie pierwszego i zdziwienie.
                // Kawalkami, bez drugiej kopii w buforze (ReadMono.h — godzina to 0,7 GB).
                if (! zs::readMono (*reader, (int) reader->lengthInSamples, out->mono, stop)) { out->error = "part"; return; }
                out->rate = reader->sampleRate;

                // Cisza dluzsza niz 1,5 s na poczatku i koncu znika od razu po
                // wczytaniu (komunikat i "Cofnij" w "Posluchaj i popraw"). Z
                // podkladem tylko koniec — poczatek trzyma glos w takcie muzyki.
                if (trimEdges)
                {
                    auto t = zs::doubt::edgeTrim (out->mono, out->rate);
                    if (musicPath != juce::File()) t.head = 0.0;
                    const double total = (double) out->mono.size() / out->rate;
                    if (t.any() && total - t.head - t.tail > 2.0)
                    {
                        out->untrimmed = out->mono;
                        std::vector<float> cut;
                        if (t.tail > 0.0 && zs::cutRange (out->mono, out->rate, total - t.tail, total, cut)) { out->mono = std::move (cut); out->tail = t.tail; }
                        if (t.head > 0.0 && zs::cutRange (out->mono, out->rate, 0.0, t.head, cut)) { out->mono = std::move (cut); out->head = t.head; }
                        if (out->head == 0.0 && out->tail == 0.0) out->untrimmed.clear();
                    }
                }

                // Zdarzenia z nagrywania moga sie spoznic albo zgubic, wiec
                // przesluchujemy plik tym samym wykrywaczem.
                out->events = zs::TakeReview::listenOffline (out->mono, out->rate, stop);
                if (stop->load()) return;
                out->env.build (out->mono, out->rate, 1400);
                // podklad w czestotliwosci nagrania: do fali, odsluchu i miksu
                if (musicPath != juce::File())
                    out->musicError = musicPath.existsAsFile() ? out->music.load (musicPath, out->rate)
                                    : PL ("Nie ma pliku muzyki „") + musicPath.getFileName() + PL ("” — miks bez podkładu.");
            },
            [this, out, waitForIt, then, afterReplacement, insertedNow, name = wavFile.getFileName()]
            {
                if (out->error.isNotEmpty())
                {
                    note = out->error == "read" ? PL ("Nie mogę odczytać ") + name + "."
                         : out->error == "size" ? PL ("Plik jest pusty lub za duży do wczytania.")
                                                : PL ("Nie udało się odczytać całego nagrania.");
                    review.setTake ({}, 48000.0, {});
                    editMode = false; detailsMode = false;
                    resized(); repaint();
                    return;
                }

                sr = out->rate;
                if (! out->events.empty())
                    note = PL ("Nagranie wczytane z pliku — przesłuchałem je od nowa.");

                review.setTake (std::move (out->mono), sr, std::move (out->events), afterReplacement);
                ++takeVersion; viewLen = 0.0; viewFrom = 0.0;
                loadedVersion = takeVersion;     // to, co na dysku — nic do stracenia
                untrimmed = std::move (out->untrimmed); trimHead = out->head; trimTail = out->tail;
                if (trimTail > 0.0) editLog.push_back ({ review.seconds() + trimHead, review.seconds() + trimHead + trimTail });
                if (trimHead > 0.0) editLog.push_back ({ 0.0, trimHead });
                for (const auto& c : editLog) diskEdits.push_back ({ c.first, c.second, false });
                if (! editLog.empty()) ++takeVersion;   // kopia w pamieci rozni sie od pliku

                cutPanel.load(file, review.rawAudio(), sr);
                beforeEnv = std::move (out->env);
                afterEnv = {};
                music = std::move (out->music);
                musicProblem = out->musicError;
                buildMusicEnv();

                setRawMaterial();
                if (trimHead > 0.0 || trimTail > 0.0) note = trimNote();

                if (! cutPanel.empty())
                {
                    // Lista "Powtorki po R" tylko po odzysku po awarii albo przy
                    // wylaczonym samoczynnym cieciu: pytanie przed odsluchem.
                    editMode = true;
                    assessment.setText (decideSummary(), false);
                    updateMontageButtons();
                    if (! waitForIt) askAboutRecoveredCuts();
                }
                else
                {
                    // od razu "Posluchaj i popraw" na surowym nagraniu; miks
                    // policzy sie dopiero przy "Dalej: miks"
                    if (afterReplacement && insertedNow) finalHint = PL ("Nowy fragment wstawiony. Posłuchaj szwów (pomarańczowe znaczniki).");
                    enterFinal();
                }

                resized();
                repaint();
                if (then) then();
            },
            waitForIt);
    }

    /** Ekran "Posluchaj i popraw" (surowe nagranie). hint: zdanie nad fala. */
    void showFinal (const juce::String& hint = {})
    {
        if (hint.isNotEmpty()) finalHint = hint;
        enterFinal();
    }

    // Podglad przechodzi ta sama droga zapisu co zwykly przycisk.
    /** --preview-ui tor: szczegoly miksu z torem (Delikatny, jedna zmiana, jeden modul wlaczony recznie). */
    void previewChain()
    {
        if (editMode) return;
        finalMode = false; detailsMode = true;
        // Delikatny: wiekszosc modulow nieuzyta; korektor wlaczony recznie
        wish.style = mix::Decide::Style::Delikatny;
        updateStyleButtons();
        tweaks = {};
        tweaks.amount[(size_t) mix::Stage::Odszumianie] = 0.5f;
        tweaks.forced[(size_t) mix::Stage::Korektor] = true;
        mixTweaks = tweaks;
        review.run (wish, mixTweaks);
        adoptResult();
        resized(); repaint();
    }
    /** --preview-ui: "Posluchaj i popraw" (load z waitForIt juz tam jest). */
    void previewFinal()
    {
        if (editMode || review.stage() == zs::TakeReview::Stage::Empty) return;
        if (! finalMode) enterFinal();
    }
    /** --preview-ui review: Miks z probka, od razu (bez watku). */
    void previewMix()
    {
        if (editMode || review.stage() == zs::TakeReview::Stage::Empty) return;
        finalMode = false; doneMode = false;
        mixTweaks = tweaks; mixBedParams = bedParams;
        review.run (wish, mixTweaks, previewSec);
        if (hasMusic() && review.mixValid()) renderBed();
        adoptResult();
        resized(); repaint();
    }
    /** --preview-ui done: miks calosci i zapis, od razu. */
    void previewDone()
    {
        previewMix();
        if (finalMode || editMode || review.stage() != zs::TakeReview::Stage::Ready) return;
        if (review.isPreview())
        {
            review.run (wish, mixTweaks, 0.0, true);
            if (hasMusic() && review.mixValid()) renderBed();
            adoptResult();
        }
        previewSave = true; save(); previewSave = false;
    }

    void previewReplacementSelection()
    {
        previewFinal();
        if (! finalMode || review.seconds() < 2.0) return;
        cutFrom = review.seconds() * 0.28;
        cutTo = juce::jmin (review.seconds() * 0.40, cutFrom + 3.0);
        updateSelection(); resized(); repaint();
    }
    /** Znaczniki watpliwosci: pierwsze podejrzane miejsce wybrane, jak po "Posluchaj podejrzanych miejsc". */
    void previewDoubts()
    {
        previewFinal();
        if (! finalMode) return;
        if (doubts.empty())   // przyklad bez watpliwosci: dwa szwy jak po poprawce
        { replacementSeams = { review.seconds() * 0.3, review.seconds() * 0.62 }; rebuildDoubts(); }
        if (! doubts.empty())
        {
            openDoubt (0);              // jak po "Posluchaj podejrzanych miejsc": zaznaczenie wokol miejsca
            player.pause(); stopAt = -1.0;
        }
        updateDoubtUi(); resized(); repaint();
    }
    /** Po cieciu: jeden fragment wyciety (bez watku). */
    void previewAfterCut()
    {
        previewReplacementSelection();
        if (! hasSelection()) return;
        previewSave = true; cutSelection(); previewSave = false;
    }

    bool hasTake() const { return review.stage() != zs::TakeReview::Stage::Empty; }

    /** Montaz w pamieci (wyciecie, przyciecie), ktory nie trafil do zapisanego
        miksu — zamkniecie programu by go zgubilo. Oryginal i decyzje po R sa
        na dysku zawsze, wiec ich to nie dotyczy. */
    bool hasUnsavedEdits() const { return takeVersion != loadedVersion && savedVersion != takeVersion; }
    juce::File sourceFile() const { return file; }
    /** Ekran Gotowe: czy obok WAV powstal MP3 (samouczek nie obiecuje MP3, gdy go nie ma). */
    bool savedHasMp3() const { return savedMp3 != juce::File(); }

    void end()
    {
        zs::trace ("odsluch end: pauza");
        player.pause(); seamPlayer.pause(); seamPlaying=false;
        zs::trace ("odsluch end: odpinam odtwarzanie od karty");
        recorder.attachPlayer (nullptr);
        zs::trace ("odsluch end: odpiete");
    }

    void begin()
    {
        recorder.attachPlayer (&player);
        grabKeyboardFocus();
    }

    //==========================================================================
    /** Krok programu, na ktorym jest ekran: 3 montaz, 4 miks, 5 gotowe (jak zakladki u gory). */
    /** Czy ekran jest gotowy na przewodnik: nic sie nie liczy (sluchanie, miks, zapis). */
    bool tourReady() const { return editMode || finalMode ? canEdit() : mixReady(); }

    /** Ktory ekran (nie kolejnosc krokow): 3 miks, 4 "Posluchaj i popraw"
        (tez decyzje po R), 5 po zapisie. Kolejnosc od 29.11: 4 -> 3 -> 5. */
    int flowStepNow() const { return doneMode ? 5 : (finalMode || editMode) ? 4 : 3; }

    /** Samouczek (Tutorial.h): liczniki czynnosci czlowieka na tym ekranie.
        Tylko rosna; miksu ani montazu nie zmieniaja. */
    struct Activity { int listens = 0, cuts = 0, abToggles = 0, styles = 0, accepts = 0; };
    const Activity& activityNow() const noexcept { return activity; }

    /** Samouczek: element do wskazania ("fala", "ciecie", "dalej", "przedpo",
        "brzmienia", "zapisz", "folder", "asystent"); pusty krok, gdy go nie ma. */
    zs::TourStep tutorialTarget (const juce::String& id)
    {
        namespace T = zs::tour;
        if (id == "fala")      return T::rectIn (*this, [this] { return waveArea(); }, {});
        // najpierw fala (przeciagnij), po zaznaczeniu sam przycisk "Wytnij"
        if (id == "ciecie")    return T::rectIn (*this, [this] {
                                   return cutButton.isVisible() && cutButton.isEnabled() ? cutButton.getBounds() : waveArea(); }, {});
        if (id == "dalej" || id == "zapisz") return T::of (saveButton, {});
        if (id == "podejrzane") return T::of (doubtsButton, {});
        if (id == "przedpo")   return T::of (abButton, {});
        if (id == "brzmienia") return T::both (styleCards[0], styleCards[2], {});
        if (id == "folder")    return doneMode ? T::rectIn (*this, [this] { return doneInfoRect(); }, {}) : T::of (folderButton, {});
        if (id == "asystent")  return T::of (assistToggle, {});
        return {};
    }

    /** Samouczek bez mikrofonu ("Dalej"): to samo, co klikniecie glownego
        przycisku ("Akceptuje — miksuj calosc", "Zapisz odcinek"), gdy jest dostepny. */
    void pressPrimary() { if (saveButton.isVisible() && saveButton.isEnabled() && saveButton.onClick) saveButton.onClick(); }

    /** Przewodnik po biezacym ekranie (TourOverlay.h). Elementy ukryte sa pomijane,
        wiec lista moze byc dluzsza niz to, co widac w danym trybie. */
    std::vector<zs::TourStep> tourSteps()
    {
        namespace T = zs::tour;
        std::vector<zs::TourStep> s;
        if (doneMode)
        {
            // dymek przy przyciskach pod sciezka: nie zaslania zdania o braku MP3 i nie obiecuje MP3, gdy go nie ma
            s.push_back (T::rectIn (*this, [this] { return doneInfoRect(); }, savedMp3 != juce::File()
                ? T::T ("„Pokaż w folderze” otwiera folder z gotowym odcinkiem (MP3 i WAV). „Kopiuj ścieżkę” — wkleisz ją przy wysyłaniu pliku na stronę serwisu.")
                : T::T ("„Pokaż w folderze” otwiera folder z gotowym plikiem WAV. „Kopiuj ścieżkę” kopiuje jego pełną ścieżkę.")));
            s.push_back (T::of (doneEditButton, T::T ("„Posłuchaj i popraw” — jeszcze coś wyciąć albo nagrać poprawkę; potem miks i zapis jeszcze raz.")));
            s.push_back (T::of (retakeButton, T::T ("„Nagraj od nowa” zaczyna nowe nagranie tego samego odcinka. Obecne zostaje na dysku.")));
            s.push_back (T::of (newProjectButton, T::T ("„Nowy odcinek” wraca na ekran startowy.")));
        }
        else if (finalMode)
        {
            s.push_back (T::rectIn (*this, [this] { return waveArea(); },
                         T::T ("To Twoje nagranie, jeszcze przed miksem. Kliknij falę, żeby posłuchać od tego miejsca. Przeciągnij po niej, żeby zaznaczyć fragment.")));
            s.push_back (T::rectIn (*this, [this] { return stripArea(); },
                         T::T ("Kolorowe znaczki to miejsca, gdzie program ma wątpliwości: pomarańczowe — warto posłuchać, czerwone — prawie na pewno problem. Najedź, żeby przeczytać co.")));
            s.push_back (T::of (doubtsButton, T::T ("„Posłuchaj podejrzanych miejsc” przeskakuje po nich po kolei. Przy każdym: Zostaw, Wytnij albo Nagraj poprawkę.")));
            s.push_back (T::of (cutButton, T::T ("„Wytnij” usuwa zaznaczony fragment od razu. „Cofnij” go przywraca. Pełne nagranie zostaje w folderze „surowe (oryginały)”.")));
            s.push_back (T::of (replaceButton, T::T ("„Nagraj poprawkę”: nagrasz zaznaczony fragment jeszcze raz. Przed startem możesz przesunąć czerwoną linię.")));
            s.push_back (T::of (saveButton, T::T ("Wszystko gra? „Dalej: miks” — wybierzesz brzmienie, a program zmiksuje odcinek.")));
        }
        else
        {
            s.push_back (T::both (styleCards[0], styleCards[2],
                         T::T ("Trzy brzmienia głosu. Ta sama głośność, więc porównasz je uczciwie. Kliknij, żeby przeliczyć miks.")));
            s.push_back (T::of (abButton, T::T ("Przełącznik „Przed miksem” i „Po miksie” (klawisz Tab): usłyszysz, co zmienił miks.")));
            s.push_back (T::of (detailsToggle, T::T ("Zaawansowane ustawienia — dla ciekawych. Zwykle nie trzeba ich ruszać.")));
            s.push_back (T::of (editToggle, T::T ("„← Posłuchaj i popraw” — jeszcze coś wyciąć albo nagrać poprawkę. Miks policzy się potem od nowa.")));
            s.push_back (T::of (saveButton, T::T ("Brzmi dobrze? „Akceptuję — miksuj całość”. Program zmiksuje cały odcinek i zapisze pliki WAV i MP3.")));
        }
        return s;
    }

    //==========================================================================
    bool keyPressed (const juce::KeyPress& k) override
    {
        const int c = k.getKeyCode();
        if (job != nullptr) return true;      // praca w tle: plik sesji wlasnie sie zmienia
        if (doneMode) {
            if (c == juce::KeyPress::escapeKey) { enterFinal(); return true; }
            return false;
        }

        if (cutPanel.isVisible() && cutPanel.keyPressed(k)) return true;
        if (c == juce::KeyPress::spaceKey)     { togglePlay(); return true; }
        if (c == juce::KeyPress::tabKey)       { if (! editMode && ! finalMode) toggleAb(); return true; }
        // Esc cofa o krok: z miksu do "Posluchaj i popraw", stamtad do nagrania
        // — z pytaniem, bo "Nagraj od linii" na skonczonym nagraniu wycina
        // wszystko od linii do konca (wymaganie Adriana 29.11).
        if (c == juce::KeyPress::escapeKey)
        {
            if (finalMode && hasSelection()) { cutFrom = cutTo = -1; updateSelection(); }
            else if (finalMode || editMode) askBackToRecording();
            else enterFinal();
            return true;
        }

        if (finalMode && (c == juce::KeyPress::deleteKey || c == juce::KeyPress::backspaceKey)
            && hasSelection()) { cutSelection(); return true; }
        if (c == juce::KeyPress::leftKey)  { player.seekSec (player.positionSec() - 2.0); follow (player.positionSec()); return true; }
        if (c == juce::KeyPress::rightKey) { player.seekSec (player.positionSec() + 2.0); follow (player.positionSec()); return true; }
        if (c == juce::KeyPress::homeKey)  { player.seekSec (0.0); follow (0.0); return true; }

        // Skok do nastepnego miejsca, ktore wymaga powtorzenia. Gdy jest ich
        // kilka, przeklikanie listy jest tym, co czlowiek i tak zrobi — wiec
        // niech bedzie jeden klawisz, a nie polowanie myszka na paski.
        if (finalMode && canEdit())
        {
            const auto ch = k.getTextCharacter();
            if (ch == '+' || ch == '=') { zoomBy (1.0 / zs::ui::review::zoomStep, player.positionSec()); return true; }
            if (ch == '-')              { zoomBy (zs::ui::review::zoomStep, player.positionSec()); return true; }
            if (ch == '0')              { zoomAll(); return true; }
        }

        if (finalMode && (k.getTextCharacter() == 'n' || k.getTextCharacter() == 'N'))
        {
            nextDoubt();
            return true;
        }

        return false;
    }

    /* Mysz na przebiegu.

       Miks: klikniecie = posluchaj od tego miejsca.
       Odsluch i montaz: klikniecie = posluchaj od tego miejsca (po puszczeniu
       przycisku), przeciagniecie zaznacza fragment do wyciecia. Dawniej klikniecie w montazu od razu gralo, a
       granice ciecia ustawialo sie przyciskami w miejscu, w ktorym akurat
       bylo odtwarzanie — Adrian: "nie mam mozliwosci wskazania myszka
       poczatku i konca ciecia". Liczby: zs::ui::review::dragRange. */
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (doneMode || editMode) return;
        const auto strip = waveArea();
        dragX0 = -1.0f;

        if (! strip.contains (e.getPosition()) || review.seconds() <= 0.0 || ! (finalMode ? canEdit() : mixReady()))
            return;

        // klik w znaczek watpliwosci: zdanie, co zauwazono, i odsluch wokol
        if (finalMode && stripArea().contains (e.getPosition()))
        {
            const int i = doubtAt (e.position.x);
            if (i >= 0) { openDoubt (i); return; }
        }

        const double t = tAt (e.position.x, strip);

        stopSeam();
        player.seekSec (t);

        if (finalMode)
        {
            stopAt = -1.0;
            dragX0 = e.position.x;
        }
        else if (! player.isPlaying())
        {
            player.play();
            ++activity.listens;
        }

        repaint();
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! finalMode || dragX0 < 0.0f || ! canEdit()) return;

        const auto strip = waveArea();
        const auto v = view();
        const auto r = zs::ui::review::dragRange (dragX0, e.position.x, strip.getX(),
                                                  strip.getWidth(), v.len);
        if (! r.isDrag()) return;

        player.pause();
        cutFrom = v.from + r.from;
        cutTo   = juce::jmin (review.seconds(), v.from + r.to);   // ogon muzyki po glosie nie do ciecia
        if (cutTo <= cutFrom) { cutFrom = cutTo = -1; }
        updateSelection();
        resized();
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        // klikniecie bez przeciagniecia: posluchaj od tego miejsca
        if (finalMode && dragX0 >= 0.0f && std::abs (e.position.x - dragX0) < 4.0f)
        {
            if (hasSelection()) { cutFrom = cutTo = -1; updateSelection(); resized(); }
            if (! player.isPlaying()) player.play();
            ++activity.listens;
        }
        dragX0 = -1.0f;
    }

    /** Najechanie na znaczek: jedno zdanie, co zauwazono (rysuje drawStrip). */
    void mouseMove (const juce::MouseEvent& e) override
    {
        if (! finalMode) return;
        const int i = stripArea().contains (e.getPosition()) ? doubtAt (e.position.x) : -1;
        if (i != hoverDoubt) { hoverDoubt = i; repaint(); }
    }
    void mouseExit (const juce::MouseEvent&) override
    {
        if (hoverDoubt >= 0 && hoverDoubt != doubtIndex) { hoverDoubt = doubtIndex; repaint(); }
    }

    /** Montaz: kolko nad fala powieksza wokol kursora, z Shiftem (albo
        kolko poziome) przesuwa widok. */
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        const auto strip = waveArea();
        if (! finalMode || ! strip.contains (e.getPosition()) || ! canEdit()) return;
        const float dx = e.mods.isShiftDown() ? w.deltaY : w.deltaX;
        if (std::abs (dx) > std::abs (e.mods.isShiftDown() ? 0.0f : w.deltaY))
        {
            const auto v = view();
            viewFrom = v.from - dx * v.len * 0.5;
            zoomChanged();
            return;
        }
        if (w.deltaY == 0.0f) return;
        zoomBy (w.deltaY > 0 ? 1.0 / zs::ui::review::zoomStep : zs::ui::review::zoomStep, tAt (e.position.x, strip));
    }

    //==========================================================================
    /* Powiekszenie fali (audyt 14.10). Tylko w "Posluchaj i popraw" — tam sie
       tnie; miks zawsze pokazuje cale nagranie. viewLen 0 = cale nagranie. */
    struct View { double from = 0.0, len = 1.0; };
    /** Os czasu ekranu: z podkladem do konca podkladu (glos + ogon muzyki, MusicBed::bedLength). */
    double timelineSec() const
    {
        return ! editMode && ! finalMode && ! bed.left.empty() && sr > 0.0 ? juce::jmax (review.seconds(), (double) bed.left.size() / sr)
                                                            : review.seconds();
    }
    View view() const
    {
        const double total = timelineSec();
        if (! finalMode || total <= 0.0 || viewLen <= 0.0 || viewLen >= total)
            return { 0.0, juce::jmax (0.001, total) };
        const double len = juce::jlimit (juce::jmin (zs::ui::review::minViewSec, total), total, viewLen);
        return { juce::jlimit (0.0, total - len, viewFrom), len };
    }
    bool zoomed() const { return view().len < timelineSec() - 1.0e-6; }
    float xAt (double t, juce::Rectangle<int> r) const
    {
        const auto v = view();
        return r.getX() + (float) ((t - v.from) / v.len * r.getWidth());
    }
    double tAt (float x, juce::Rectangle<int> r) const
    {
        const auto v = view();
        return v.from + juce::jlimit (0.0, 1.0, (double) (x - r.getX()) / juce::jmax (1, r.getWidth())) * v.len;
    }
    /** factor < 1 = blizej; anchor zostaje w tym samym miejscu ekranu. */
    void zoomBy (double factor, double anchor)
    {
        const double total = timelineSec();
        if (! finalMode || total <= 0.0) return;
        const auto v = view();
        const double len = juce::jlimit (juce::jmin (zs::ui::review::minViewSec, total), total, v.len * factor);
        const double rel = (anchor - v.from) / v.len;
        viewLen = len;
        viewFrom = anchor - rel * len;
        zoomChanged();
    }
    void zoomAll() { viewLen = 0.0; viewFrom = 0.0; zoomChanged(); }
    void zoomChanged()
    {
        const auto v = view();
        viewFrom = v.from;
        if (v.len >= timelineSec() - 1.0e-6) viewLen = 0.0;
        resized();      // przyciski i uchwyty (uchwyt poza widokiem znika)
        repaint();
    }
    /** Odtwarzanie albo skok poza widok: widok idzie za igla. */
    void follow (double t)
    {
        if (! zoomed()) return;
        const auto v = view();
        if (t >= v.from && t <= v.from + v.len) return;
        viewFrom = t - v.len * 0.1;
        zoomChanged();
    }
    /** Odtwarzanie: strona dalej tylko wtedy, gdy igla byla w widoku i wyszla
        za prawa krawedz. Dawniej follow() co klatke — nie dalo sie przewinac
        widoku w trakcie odtwarzania, wracal do igly (przeglad 19.10). */
    void followPlayback (double t)
    {
        const auto v = view();
        const bool wasIn = followPrev >= v.from && followPrev <= v.from + v.len;
        followPrev = t;
        if (zoomed() && wasIn && t > v.from + v.len) { viewFrom = t - v.len * 0.1; zoomChanged(); followPrev = t; }
    }
    /** Fala widoku liczona z probek tylko dla tego, co widac (surowe, z podkladem: glos z muzyka). */

    const zs::Envelope& viewEnvelope (int columns)
    {
        const auto v = view();
        if (viewEnvFrom != v.from || viewEnvLen != v.len || viewEnvCols != columns || viewEnvVersion != takeVersion)
        {
            viewEnv.buildRange (finalAudio(), sr, columns, v.from, v.from + v.len);
            viewEnvFrom = v.from; viewEnvLen = v.len; viewEnvCols = columns; viewEnvVersion = takeVersion;
        }
        return viewEnv;
    }

    /* W trakcie sluchania i miksu: komunikat na caly ekran.

       Maly napis "Miksuje…" w rogu przeoczyl pierwszy czlowiek, ktory nagral
       4,5 minuty — klikal wszedzie i uznal, ze program sie zawiesil. Miks
       takiego nagrania trwa okolo minuty, wiec ekran ma mowic wprost: pracuje,
       ile minelo, ile zwykle trwa. Procentow nie pokazujemy: lancuch nie
       raportuje postepu w trakcie, pasek stalby na 35% przez pol minuty. */
    void paintOverChildren (juce::Graphics& g) override
    {
        if (job != nullptr) { drawJob (g); return; }
        const auto st = review.stage();
        // tylko gdy watek naprawde liczy: w montazu etap jest "Listening" (miksu
        // jeszcze nie bylo), a nakladka zaslonilaby caly ekran
        if (! isThreadRunning() || (st != zs::TakeReview::Stage::Listening && st != zs::TakeReview::Stage::Mixing)) return;

        auto area = getLocalBounds().withTrimmedTop (zs::ui::frame::header + zs::ui::frame::steps)
                                    .withTrimmedBottom (zs::ui::frame::footer);
        g.setColour (Ink::bg().withAlpha (0.88f));
        g.fillRect (area);

        auto box = area.withSizeKeepingCentre (juce::jmin (560, area.getWidth() - 40), 196);
        g.setColour (Ink::panel()); g.fillRoundedRectangle (box.toFloat(), 8.0f);
        g.setColour (Ink::edge());  g.drawRoundedRectangle (box.toFloat().reduced (0.5f), 8.0f, 1.0f);

        auto r = box.reduced (28, 24);
        g.setColour (Ink::textNow());
        g.setFont (juce::Font (zs::type::title, juce::Font::bold));
        g.drawText (st == zs::TakeReview::Stage::Listening ? PL ("Słucham nagrania…")
                                                         : PL ("Miksuję nagranie…"),
                    r.removeFromTop (40), juce::Justification::centredLeft);

        // Pasek "pracuje": odcinek wedrujacy w kolko, bez udawania procentow.
        r.removeFromTop (10);
        const auto bar = r.removeFromTop (8).toFloat();
        g.setColour (Ink::raised()); g.fillRoundedRectangle (bar, 4.0f);
        const float phase = (float) (juce::Time::getMillisecondCounter() % 1600u) / 1600.0f;
        const float w = bar.getWidth() * 0.28f;
        const float x = bar.getX() - w + phase * (bar.getWidth() + w);
        g.setColour (Ink::accent());
        g.fillRoundedRectangle (juce::Rectangle<float> (x, bar.getY(), w, bar.getHeight())
                                    .getIntersection (bar), 4.0f);

        r.removeFromTop (16);
        const int elapsed = busySinceMs == 0 ? 0
                          : (int) ((juce::Time::getMillisecondCounter() - busySinceMs) / 1000u);
        const int expect  = zs::ui::review::mixEstimateSec (review.seconds());

        juce::String text = PL ("Minęło ") + juce::String (elapsed) + PL (" s. Przy nagraniu ")
                          + plr::clock (review.seconds()) + PL (" trwa to zwykle ok. ")
                          + juce::String (expect) + " s.";
        text << "\n" << (elapsed > expect * 3 / 2
                            ? PL ("Trwa dłużej niż zwykle, ale program pracuje — nie zamykaj go.")
                            : PL ("Ekran sam się odświeży, gdy miks będzie gotowy."));

        g.setColour (Ink::textNext());
        g.setFont (juce::Font (zs::type::body));
        g.drawFittedText (text, r, juce::Justification::topLeft, 3);
    }

    /** Praca w tle (runJob): ten sam wyglad co "Miksuje…", inny napis. */
    void drawJob (juce::Graphics& g)
    {
        auto area = getLocalBounds().withTrimmedTop (zs::ui::frame::header + zs::ui::frame::steps)
                                    .withTrimmedBottom (zs::ui::frame::footer);
        g.setColour (Ink::bg().withAlpha (0.88f));
        g.fillRect (area);

        auto box = area.withSizeKeepingCentre (juce::jmin (560, area.getWidth() - 40), 196);
        g.setColour (Ink::panel()); g.fillRoundedRectangle (box.toFloat(), 8.0f);
        g.setColour (Ink::edge());  g.drawRoundedRectangle (box.toFloat().reduced (0.5f), 8.0f, 1.0f);

        auto r = box.reduced (28, 24);
        g.setColour (Ink::textNow());
        g.setFont (juce::Font (zs::type::title, juce::Font::bold));
        g.drawText (jobLabel, r.removeFromTop (40), juce::Justification::centredLeft);

        r.removeFromTop (10);
        const auto bar = r.removeFromTop (8).toFloat();
        g.setColour (Ink::raised()); g.fillRoundedRectangle (bar, 4.0f);
        const float phase = (float) (juce::Time::getMillisecondCounter() % 1600u) / 1600.0f;
        const float w = bar.getWidth() * 0.28f;
        const float x = bar.getX() - w + phase * (bar.getWidth() + w);
        g.setColour (Ink::accent());
        g.fillRoundedRectangle (juce::Rectangle<float> (x, bar.getY(), w, bar.getHeight())
                                    .getIntersection (bar), 4.0f);

        r.removeFromTop (16);
        const int elapsed = jobSinceMs == 0 ? 0
                          : (int) ((juce::Time::getMillisecondCounter() - jobSinceMs) / 1000u);
        juce::String text = PL ("Minęło ") + juce::String (elapsed) + " s.";
        if (jobExpectSec > 0) text << PL (" Zwykle trwa to do ") << juce::String (jobExpectSec) << " s.";
        text << "\n" << PL ("Program pracuje — nie zamykaj go. Ekran sam się odświeży.");

        g.setColour (Ink::textNext());
        g.setFont (juce::Font (zs::type::body));
        g.drawFittedText (text, r, juce::Justification::topLeft, 3);
    }

    //==========================================================================
    void resized() override
    {
        jobShield.setBounds (getLocalBounds()); jobShield.toFront (false);
        cutPanel.setVisible(!doneMode && !finalMode && editMode && !cutPanel.empty());   // decyzje po R: przed odsluchem
        chainPort.setVisible (false);                           // tylko w szczegolach miksu
        for (auto& b : styleCards) b.setVisible (false);
        for (auto& b : musicLevel) b.setVisible (false);
        duckButton.setVisible (false); defaultsButton.setVisible (false);
        for (auto* b : { &zoomIn, &zoomOut, &zoomAllButton }) b->setVisible (false);   // tylko w "Posluchaj i popraw"
        for (auto* c : std::initializer_list<juce::Component*> { &listenSelButton, &doubtsButton, &keepButton, &cutButton, &undoButton,
                                                                  &replaceButton, &startHandle, &endHandle, &selection, &trimUndoButton }) c->setVisible (false);
        if (doneMode) { layoutDone(); return; }
        doneEditButton.setVisible (false); retakeButton.setVisible (false); profileButton.setVisible (false); newProjectButton.setVisible (false);
        savedPath.setVisible (false); savedName.setVisible (false); copyPathButton.setVisible (false);
        playButton.setVisible (true); abButton.setVisible (true);
        saveButton.setVisible (true); editToggle.setVisible (true);
        zs::Look::setKind (folderButton, zs::ui::ButtonKind::Secondary);
        if (editMode) { layoutEdit(); return; }
        if (finalMode) { layoutFinal(); return; }
        namespace L = zs::ui::review;
        flow.setBounds (zs::ScreenFrame::stepsArea (getLocalBounds()));
        flow.setCurrent (4);                         // krok "Miks"
        settingsButton.setBounds (getWidth() - 196, 14, 174, 36);
        settingsButton.setVisible (true);
        helpButton.setBounds (getWidth() - 296, 14, 96, 36);
        helpButton.setVisible (true);
        assistToggle.setBounds (getWidth() - 296 - 8 - zs::AssistantToggle::width, 14, zs::AssistantToggle::width, zs::AssistantToggle::height);
        assistToggle.setVisible (true);
        detailsToggle.setVisible(true);
        saveButton.setButtonText(review.isPreview() || review.stage() != zs::TakeReview::Stage::Ready
                                 ? PL("Akceptuję — miksuj całość") : PL("Zapisz odcinek (WAV + MP3)"));
        assessment.setText(reviewSummary, false);
        auto main = zs::ScreenFrame::mainArea (getLocalBounds());
        main.removeFromTop (headH() + waveHeight() + L::strip + 8);
        auto row = main.removeFromTop (L::buttons);
        playButton.setBounds (row.removeFromLeft (132)); row.removeFromLeft (10);
        // Style obok przed/po, gdy sie mieszcza (3 x 96 px); w malym oknie w osobnym
        // wierszu — inaczej przy 960 px byly to puste kafelki po 19 px (przeglad 14.10, nr 4).
        const int styleW = 3 * 104 + 2 * 6, abMin = 200;
        const bool styleInRow = tightDetails() || (getWidth() >= 1240 && row.getWidth() >= abMin + 16 + styleW);
        abButton.setBounds (row.removeFromLeft (tightDetails() ? 210 : juce::jmin (styleInRow ? 240 : 290, styleInRow ? row.getWidth() - 16 - styleW : row.getWidth())));
        if (styleInRow) row.removeFromLeft (tightDetails() ? 10 : 16);
        else { main.removeFromTop (6); row = main.removeFromTop (L::buttons); }
        {
            const int w = juce::jmax (0, (row.getWidth() - 2 * 6) / 3);
            const int cardH = tightDetails() ? L::buttons : getHeight() < 720 ? 64 : 70;
            for (int i = 0; i < 3; ++i)
            {
                auto card = row.removeFromLeft (w); row.removeFromLeft (6);
                styleCards[i].setVisible (true);
                styleCards[i].setCompact (tightDetails());
                styleCards[i].setBounds (card.withHeight (cardH));
            }
            main.removeFromTop (juce::jmax (0, cardH - L::buttons));
        }
        if (hasMusic())
        {
            main.removeFromTop (getHeight() < 720 ? 4 : 8);
            auto mrow = main.removeFromTop (L::buttons);
            musicLabelArea = mrow.removeFromLeft (70);
            const int w = juce::jlimit (0, 104, (mrow.getWidth() - 220) / 3);
            for (auto& b : musicLevel) { b.setVisible (true); b.setBounds (mrow.removeFromLeft (w)); mrow.removeFromLeft (6); }
            mrow.removeFromLeft (10);
            duckButton.setVisible (true);
            duckButton.setBounds (mrow.removeFromLeft (juce::jmin (190, mrow.getWidth())));
            main.removeFromTop (4);
        }
        main.removeFromTop (getHeight() < 720 ? 4 : 8);
        auto tools = main.removeFromBottom (getHeight() < 720 ? 30 : L::tools);
        const int toolW = juce::jmin (220, tools.getWidth() / 2);
        detailsToggle.setButtonText (getWidth() < 1100 ? PL ("Zaawansowane…") : PL ("Zaawansowane ustawienia"));
        detailsToggle.setBounds (tools.removeFromLeft (toolW));
        // obok "Ukryj zaawansowane", nie w rogu nad kaflami - tam nikt go nie widzial (Adrian 25.10)
        defaultsButton.setVisible (detailsMode);
        // bez "Pokaz w folderze" przed zapisem (audyt 29.11): gotowy plik jest dopiero na ekranie Gotowe
        folderButton.setVisible (false);
        if (detailsMode)
        {
            // caly napis; gdy sie nie miesci (960x640) — krotszy, nadal jasny
            tools.removeFromLeft (10); tools.removeFromRight (10);
            const juce::Font bf (zs::type::body, juce::Font::bold);
            const juce::String full = PL ("Przywróć ustawienia domyślne"), shortText = PL ("Ustawienia domyślne");
            const bool fits = bf.getStringWidth (full) + 32 <= tools.getWidth();
            defaultsButton.setButtonText (fits ? full : shortText);
            defaultsButton.setBounds (tools.removeFromLeft (juce::jmin (tools.getWidth(), bf.getStringWidth (defaultsButton.getButtonText()) + 32)));
            defaultsButton.setEnabled (chainView.canReset());
        }
        tools.removeFromLeft (12); tools.removeFromRight (12);
        feedbackArea = tools;
        if (detailsMode) main.removeFromBottom (8);     // kafle nie dochodza do przyciskow
        main.removeFromTop (getHeight() < 720 ? 4 : 8);
        if (detailsMode)
        {
            // w malym oknie tor sie przewija; tekst pod nim znika, gdy brak miejsca
            chainView.setCompact (tightDetails());
            const int need = chainView.heightFor (main.getWidth());
            const int h = juce::jmin (main.getHeight(), need);
            chainPort.setVisible (true);
            chainPort.setBounds (main.removeFromTop (h));
            // bez paska w bok: kafle w dwoch wierszach na szerokosc ekranu (Adrian 25.10)
            const int contentW = main.getWidth() - (need > h ? chainPort.getScrollBarThickness() + 4 : 0);
            chainView.setSize (contentW, chainView.heightFor (contentW));
            main.removeFromTop (8);
        }
        summaryArea = main;
        words.setVisible (detailsMode && main.getHeight() >= 48);
        words.setBounds (main);
        detailsToggle.setEnabled(true);
        if (detailsMode) detailsToggle.setButtonText (getWidth() < 1100 ? PL ("Ukryj zaawansowane") : PL("Ukryj zaawansowane"));

        auto side = zs::ScreenFrame::sidebar (getLocalBounds()).reduced (22, 24);
        side.removeFromTop (32 + 84 + 8);
        auto actions = side.removeFromBottom (80);
        saveButton.setBounds (actions.removeFromBottom (36)); actions.removeFromBottom (8);
        editToggle.setBounds (actions.removeFromBottom (36));
        editToggle.setButtonText (PL("← Posłuchaj i popraw"));
        assessment.setVisible (true);
        assessment.setBounds (side);

    }

    void paint (juce::Graphics& g) override
    {
        if (doneMode) { paintDone (g); return; }
        if (editMode) { paintEdit (g); return; }
        if (finalMode) { paintFinal (g); return; }
        g.fillAll (Ink::bg());
        zs::ScreenFrame::paint (g, getLocalBounds(), file.getFileNameWithoutExtension(),
            PL("Spacja — odtwarzanie · Tab — przed / po · Esc — wróć do „Posłuchaj i popraw”"));
        auto side = zs::ScreenFrame::sidebar (getLocalBounds());
        zs::ScreenFrame::paintPanel (g, side);
        auto main = zs::ScreenFrame::paintHead (g, getLocalBounds(), PL("04 / MIKS"), PL("Wybierz brzmienie"), subtitle());
        drawWave (g, main.removeFromTop (waveHeight()));
        drawStrip (g, main.removeFromTop (zs::ui::review::strip));
        if (abButton.isVisible())
            zs::Depth::well (g, abButton.getBounds().toFloat().expanded (4.0f, 3.0f), 9.0f);
        side = side.reduced (22, 24);
        g.setColour (Ink::textNow()); g.setFont (juce::Font (zs::type::heading, juce::Font::bold));
        g.drawText (PL("Co zrobił miks"), side.removeFromTop (32), juce::Justification::centredLeft);
        drawVerdict (g, side.removeFromTop (84));
        g.setColour (Ink::textNext()); g.setFont (juce::Font (zs::type::small));
        if (note.isNotEmpty()) g.drawFittedText (note, feedbackArea, juce::Justification::centredLeft, 2);
        if (hasMusic())
        {
            g.setColour (Ink::textDim()); g.setFont (juce::Font (zs::type::tiny, juce::Font::bold));
            g.drawText (PL("MUZYKA"), musicLabelArea, juce::Justification::centredLeft);
        }
        auto summary = summaryArea;
        // sama nazwa pliku — pelna sciezka zajmowala dwa wiersze; folder otwiera "Pokaz w folderze"
        if (!detailsMode && file != juce::File() && summary.getHeight() > 130)
            zs::ScreenFrame::wrapped (g, PL("Nagranie: ") + file.getFileName()
                                        + (saved.existsAsFile() ? PL("   ·   Gotowy odcinek: ") + saved.getFileName() : juce::String()),
                                      summary.removeFromBottom (20), juce::Font (zs::type::small), Ink::textDim());
    }

private:
    juce::Rectangle<int> doneContent() const {
        auto main = zs::ScreenFrame::mainArea (getLocalBounds());
        return main.withSizeKeepingCentre (main.getWidth(), juce::jmin (412, main.getHeight()));
    }
    void layoutDone() {
        for (auto* child : getChildren()) child->setVisible (false);
        flow.setVisible (true);
        flow.setBounds (zs::ScreenFrame::stepsArea (getLocalBounds()));
        flow.setCurrent (4);
        settingsButton.setBounds (getWidth() - 196, 14, 174, 36);
        settingsButton.setVisible (true);
        helpButton.setBounds (getWidth() - 296, 14, 96, 36);
        helpButton.setVisible (true);
        assistToggle.setBounds (getWidth() - 296 - 8 - zs::AssistantToggle::width, 14, zs::AssistantToggle::width, zs::AssistantToggle::height);
        assistToggle.setVisible (true);
        auto main = doneContent();
        main.removeFromTop (doneHeadH());
        // gdzie jest plik: nazwa i pelna sciezka folderu (skrocona srodkiem), pod nia dwa przyciski
        auto pathBox = main.removeFromTop (48).reduced (12, 0);
        savedPath.setBounds (pathBox); savedPath.setVisible (true);
        savedPath.setText (savedPathText (juce::jmax (24, pathBox.getWidth() / 7)), false);
        main.removeFromTop (8);
        auto buttons = main.removeFromTop (40);
        const int bw = juce::jmin (210, (buttons.getWidth() - 12) / 2);
        buttons = buttons.withSizeKeepingCentre (2 * bw + 12, 40);
        folderButton.setBounds (buttons.removeFromLeft (bw)); buttons.removeFromLeft (12);
        copyPathButton.setBounds (buttons);
        folderButton.setVisible (true); copyPathButton.setVisible (true);
        folderButton.setEnabled (saved.existsAsFile()); copyPathButton.setEnabled (saved.existsAsFile());
        zs::Look::setKind (folderButton, zs::ui::ButtonKind::Primary);
        zs::Look::setKind (copyPathButton, zs::ui::ButtonKind::Secondary);
        copyPathButton.setTooltip (PL("Kopiuje pełną ścieżkę pliku ") + (savedMp3 != juce::File() ? PL("MP3") : PL("WAV"))
                                   + PL(" — wkleisz ją w oknie wyboru pliku na stronie serwisu."));
        auto side = zs::ScreenFrame::sidebar (getLocalBounds()).reduced (22, 24);
        side.removeFromTop (40 + 24);
        savedName.setBounds (side.removeFromTop (44)); savedName.setVisible (true);
        side = zs::ScreenFrame::sidebar (getLocalBounds()).reduced (22, 24);
        // w niskim oknie (960x640) nizsze przyciski, zeby "Gotowa glosnosc" sie miescila
        const int bh = doneButtonH(), bg = doneButtonGap();
        auto actions = side.removeFromBottom (3 * bh + 2 * bg);
        newProjectButton.setBounds (actions.removeFromBottom (bh)); actions.removeFromBottom (bg);
        retakeButton.setBounds (actions.removeFromBottom (bh)); actions.removeFromBottom (bg);
        doneEditButton.setBounds (actions.removeFromBottom (bh));
        retakeButton.setVisible (true); doneEditButton.setVisible (true); newProjectButton.setVisible (true);
        // nad nimi: wzorzec brzmienia dla kolejnych odcinkow
        side = zs::ScreenFrame::sidebar (getLocalBounds()).reduced (22, 24);
        side.removeFromBottom (3 * bh + 2 * bg + bg);
        profileButton.setBounds (side.removeFromBottom (bh));
        profileButton.setVisible (true);
        profileButton.setButtonText (profileRemembered ? PL("Brzmienie zapamiętane ✓")
                                   : wish.profile.valid() ? PL("Ustaw to brzmienie jako wzorzec")
                                                          : PL("Zapamiętaj to brzmienie"));
        profileButton.setEnabled (! profileRemembered && saved.existsAsFile());
        profileButton.setTooltip (PL("Następne odcinki dostaną tę barwę — seria brzmi jak z jednego studia. Wzorzec można usunąć w Ustawieniach."));
    }
    struct DoneVerdict { juce::String text; bool good = true; };
    /** Jedno zdanie dla laika na ekranie Gotowe. Zielone tylko wtedy, gdy miks
        jest poprawny, pliki sa zapisane i nic nie kaze sluchac drugi raz. */
    DoneVerdict doneVerdict() const
    {
        if (damagedRecording || ! review.mixValid())
            return { PL("Nie publikuj tej wersji: nagranie lub miks wymaga sprawdzenia."), false };
        if (review.nearlySilent())
            return { PL("Sprawdź przed publikacją: nagranie jest prawie ciche. Mikrofon mógł nie dochodzić do programu."), false };
        // Miejsca do odsluchu (watpliwosci) byly do rozstrzygniecia przed zapisem,
        // na osi w "Posluchaj i popraw" — tu ich nie ma, wiec o nich nie mowimy
        // (audyt 29.11: "Posluchaj 3 miejsc... nie wymagaja poprawki" na ekranie bez osi).
        if (savedMp3 == juce::File())
            return { mp3Problem.isNotEmpty() ? mp3ProblemSentence() : PL("Miks zapisany jako WAV, ale bez MP3."), false };
        return { PL("Plik MP3 gotowy do wrzucenia na Spotify, YouTube lub inny serwis."), true };
    }
    /** Dlaczego nie ma MP3 — jedno zdanie i co z tym zrobic. */
    juce::String mp3ProblemSentence() const
    {
        const auto p = mp3Problem;
        if (p.contains ("Media Foundation") || p.contains ("kodera MP3") || p.contains ("koder MP3"))
            return PL("MP3 nie powstał: system nie ma kodera MP3. Na Windows w wersji N doinstaluj „Media Feature Pack”, potem zapisz jeszcze raz. WAV jest gotowy.");
        if (p.contains ("pełny dysk") || p.contains ("pelny dysk"))
            return PL("MP3 nie powstał: brak miejsca na dysku albo dostępu do folderu. Zwolnij miejsce i zapisz jeszcze raz.");
        if (p.contains ("tylko w wersji dla Windows"))
            return PL("MP3 nie powstał: zapis MP3 działa tylko w Windows. WAV jest gotowy.");
        return PL("MP3 nie powstał (") + p + PL("). WAV jest zapisany i można go użyć.");
    }
    /** Nazwa pliku i pelna sciezka folderu (skrocona srodkiem do maxChars). */
    juce::String savedPathText (int maxChars) const
    {
        if (saved == juce::File()) return {};
        const auto shown = savedMp3 != juce::File() ? savedMp3.getFileName() + PL("  (i ") + saved.getFileName() + ")"
                                                    : saved.getFileName();
        return PL("Plik: ") + shown + PL("\nFolder: ")
             + zs::gotowe::elideMiddle (saved.getParentDirectory().getFullPathName(), maxChars - 8);
    }
    /** Tagi ID3: tytul z nazwy nagrania, autor z Ustawien, numer odcinka z nazwy. */
    zs::id3::Tags mp3Tags() const
    {
        // recorder dopisuje do nazwy znacznik czasu: "Odcinek 5_2026-11-28_10-15-00"
        const auto name = zs::gotowe::titleFromRecording (file).toStdString();
        zs::id3::Tags t;
        t.title   = name;
        t.artist  = authorProvider ? authorProvider().toStdString() : std::string();
        t.episode = zs::id3::episodeFromName (name);
        t.year    = juce::String (juce::Time::getCurrentTime().getYear()).toStdString();
        t.comment = std::string ("Nagrano w Zielone światło ") + zs::versionString();
        return t;
    }
    /** Dopisuje tag na poczatku gotowego MP3. Blad tagu nie psuje MP3: plik gra i bez niego. */
    static bool tagMp3 (const std::string& path, const zs::id3::Tags& tags)
    {
        const juce::File f (juce::String::fromUTF8 (path.c_str()));
        juce::MemoryBlock block;
        if (! f.loadFileAsData (block) || block.getSize() < 128) return false;
        const auto* bytes = static_cast<const uint8_t*> (block.getData());
        const auto tagged = zs::id3::withTag (std::vector<uint8_t> (bytes, bytes + block.getSize()), tags);
        return f.replaceWithData (tagged.data(), tagged.size());
    }
    bool doneTight() const { return getHeight() < 720; }
    int doneVerdictH() const { return 56; }
    /** Werdykt, sciezka i przyciski jako jedno wskazanie dymka: dymek nie
        zaslania zdania o braku MP3, bo to zdanie jest w podswietlonym polu. */
    juce::Rectangle<int> doneInfoRect() const
    {
        if (! doneMode) return {};
        auto r = doneContent();
        r.removeFromTop (68 + 10 + 18 + 40);
        return r.removeFromTop (doneVerdictH() + 8 + 48 + 8 + 40).reduced (8, 0).expanded (0, 4);
    }
    /** Wysokosc naglowka Gotowe: znak, napis, tytul, werdykt, odstep. */
    int doneHeadH() const { return 68 + 10 + 18 + 40 + doneVerdictH() + 8; }
    int doneButtonH() const { return doneTight() ? 32 : 36; }
    int doneButtonGap() const { return doneTight() ? 6 : 8; }
    void paintDone (juce::Graphics& g) {
        g.fillAll (Ink::bg());
        zs::ScreenFrame::paint (g, getLocalBounds(), file.getFileNameWithoutExtension(), PL("Plik zapisany na dysku · Esc — wróć do „Posłuchaj i popraw”"));
        auto side = zs::ScreenFrame::sidebar (getLocalBounds());
        zs::ScreenFrame::paintPanel (g, side);
        auto main = doneContent();
        // aneks E, pkt 8: kolo #102E26 z obrysem #168B50, znak #39CF7B kreska 5 px
        const auto emblem = main.removeFromTop (68).withSizeKeepingCentre (68, 68).toFloat();
        zs::Depth::glow (g, emblem, emblem.getWidth() / 2, Ink::green(), 10.0f, 0.18f);
        g.setColour (juce::Colour (0xff102e26)); g.fillEllipse (emblem);
        g.setColour (juce::Colour (0xff168b50)); g.drawEllipse (emblem.reduced (0.75f), 1.5f);
        juce::Path check; check.startNewSubPath (emblem.getX()+21, emblem.getY()+34);
        check.lineTo (emblem.getX()+30, emblem.getY()+43); check.lineTo (emblem.getX()+48, emblem.getY()+25);
        g.setColour (Ink::green()); g.strokePath (check, juce::PathStrokeType (5, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        main.removeFromTop (10);
        // Werdykt dla laika: gratulacje i "gotowy do publikacji" albo pomaranczowe zdanie,
        // co sprawdzic (nagranie/miks, prawie cisza, brak MP3).
        const auto verdict = doneVerdict();
        const bool publish = verdict.good;
        const bool fine = ! damagedRecording && review.mixValid() && ! review.nearlySilent();
        g.setColour (fine ? Ink::green() : Ink::textDim()); g.setFont (juce::Font (zs::type::tiny, juce::Font::bold));
        g.drawText (fine ? PL("GRATULACJE!") : PL("ZAPISANE"), main.removeFromTop (18), juce::Justification::centred);
        g.setColour (Ink::textNow()); g.setFont (juce::Font (zs::type::title, juce::Font::bold));
        g.drawFittedText (fine && publish ? PL("Odcinek gotowy do publikacji") : PL("Odcinek zapisany"),
                          main.removeFromTop (40), juce::Justification::centred, 1);
        g.setColour (publish ? Ink::green() : Ink::yellow());
        g.setFont (juce::Font (publish ? zs::type::body : zs::type::small, juce::Font::bold));
        g.drawFittedText (verdict.text, main.removeFromTop (doneVerdictH()).reduced (12, 0), juce::Justification::centred, 3);
        side = side.reduced (22, 24);
        g.setColour (Ink::textNow()); g.setFont (juce::Font (zs::type::heading, juce::Font::bold));
        g.drawText (PL("Gotowy odcinek"), side.removeFromTop (40), juce::Justification::centredLeft);
        g.setFont (juce::Font (zs::type::small)); g.setColour (Ink::textDim());
        // rowny rytm: etykieta, wartosc, odstep (nazwa pliku w polu do zaznaczenia, 2 wiersze)
        g.drawText (PL("Nazwa"), side.removeFromTop (24), juce::Justification::centredLeft);
        const bool tight = doneTight();
        side.removeFromTop (44 + (tight ? 4 : 14));
        // Zarezerwuj miejsce na profil i trzy przyciski. Bez tego szczegoly
        // pliku schodzily pod akcje w niskim oknie (np. 960x640).
        side.removeFromBottom (4 * doneButtonH() + 4 * doneButtonGap());
        const auto row = [&] (const juce::String& label, const juce::String& value, int height) {
            auto r = side.removeFromTop (tight ? 38 : height);
            g.setColour (Ink::textDim()); g.drawText (label, r.removeFromTop (tight ? 16 : 18), juce::Justification::centredLeft);
            g.setColour (Ink::textNow()); g.drawText (value, r.removeFromTop (tight ? 20 : 22), juce::Justification::centredLeft);
        };
        // jeden wiersz na oba pliki — miejsce na przycisk wzorca brzmienia w 960x640
        row (PL("Pliki"), savedMp3 != juce::File() ? PL("WAV 24-bit i MP3 ") + juce::String (mp3Kbps) + " kbit/s"
                                                   : PL("WAV 24-bit (MP3 nie powstał)"), 54);
        const bool withBed = ! bed.left.empty();
        const double length = withBed ? (double) bed.left.size() / sr : review.seconds();
        row (PL("Długość"), plr::clock (length) + " (" + plr::plNumber (length) + " s)", 54);
        // Audyt 14.10: "LUFS" i "dBTP" na glownym ekranie wymagaja wiedzy audio.
        row (PL("Gotowa głośność"), withBed ? PL("Jak w podcastach (stereo, z muzyką)") : PL("Jak w podcastach (stereo)"), 42);
        // liczby tylko drobnym drukiem i tylko gdy jest miejsce (w 960x640 ich nie ma)
        if (! tight)
        {
            g.setColour (Ink::textDim()); g.setFont (juce::Font (zs::type::tiny));
            // bez podkladu: tor mierzy mono, plik ma ten kanal dwa razy (Loudness.h)
            g.drawText (PL("Szczegóły: ") + plr::plNumber (withBed ? bed.lufs : mix::dualMonoLufs (review.whatIDid().lufsAfter)) + PL(" LUFS · szczyt ")
                            + plr::plNumber (withBed ? bed.peakDbtp : review.whatIDid().peakAfter) + " dBTP",
                        side.removeFromTop (20), juce::Justification::centredLeft);
            g.setFont (juce::Font (zs::type::small));
        }
        if (wish.profile.valid() && side.getHeight() >= (tight ? 42 : 56))
        {
            side.removeFromTop (tight ? 4 : 14);
            row (PL("Wzorzec brzmienia"), juce::String::fromUTF8 (wish.profile.label.c_str()), 42);
        }
    }
    /** Praca w tle: przezroczysta zaslona nad wszystkim. Lapie mysz i
        klawisze, zeby nic (np. panel decyzji po R, ktory ma wlasny fokus)
        nie zmienialo plikow sesji, ktore watek wlasnie przepisuje (przeglad
        19.10). Napis "pracuje" rysuje paintOverChildren. */
    struct JobShield : public juce::Component {
        JobShield() { setWantsKeyboardFocus (true); setInterceptsMouseClicks (true, false); }
        bool keyPressed (const juce::KeyPress&) override { return true; }
    };
    class TrimHandle : public juce::Component {
    public:
        std::function<void(double)> move, step;
        juce::Rectangle<int> axis;
        double seconds = 0, from = 0;   ///< widoczny fragment osi (powiekszenie)
        TrimHandle() { setWantsKeyboardFocus (true); setMouseCursor (juce::MouseCursor::LeftRightResizeCursor); }
        void paint (juce::Graphics& g) override {
            g.setColour (Ink::accent()); g.fillRect (getWidth()/2-1, 0, 2, getHeight());
            g.fillRoundedRectangle (1.f, getHeight()-knobH, getWidth()-2.f, knobH, 4.f);
            if (hasKeyboardFocus (false)) { g.setColour (Ink::textNow()); g.drawRect (getLocalBounds(), 1); }
        }
        /** Uchwyt lapie tylko za galke na srodku (50 px). Dawniej caly pas 14 px
            na wysokosc fali: przeciagniecie zaczete przy krawedzi nagrania
            przycinalo koniec, zamiast zaznaczac fragment do wyciecia (Adrian
            25.10, dwa razy: koniec na 16,9 s i na 7,5 s). Poza galka mysz idzie
            do fali pod spodem. */
        /** Galka na dole fali, nie na srodku: przeciagniecie od srodka fali
            przy krawedzi znow przycinalo koniec do 4,9 s zamiast zaznaczac
            (Adrian 25.10, trzeci raz). */
        static constexpr float knobH = 26.0f;
        bool hitTest (int, int y) override { return y >= getHeight() - (int) knobH - 4; }
        void mouseDown (const juce::MouseEvent&) override { grabKeyboardFocus(); }
        void mouseDrag (const juce::MouseEvent& e) override {
            if (move && axis.getWidth()>0) move (from + (e.getEventRelativeTo(getParentComponent()).position.x-axis.getX())/axis.getWidth()*seconds);
        }
        bool keyPressed (const juce::KeyPress& k) override {
            if (k.getKeyCode()!=juce::KeyPress::leftKey && k.getKeyCode()!=juce::KeyPress::rightKey) return false;
            if (step) step (k.getKeyCode()==juce::KeyPress::leftKey ? -0.1 : 0.1); return true;
        }
    };
    /** Uchwyty zaznaczenia na krawedziach (niebieskie), poza widokiem schowane. */
    void positionHandles() {
        auto axis = waveArea().withHeight (waveHeight());
        const auto v = view();
        for (auto* h : { &startHandle, &endHandle }) { h->axis=axis; h->seconds=v.len; h->from=v.from; }
        auto place = [&] (TrimHandle& h, double t) {
            const int x = (int) xAt (t, axis);
            h.setBounds (x - 7, axis.getY(), 14, axis.getHeight());
            h.setVisible (finalMode && hasSelection() && x >= axis.getX() - 1 && x <= axis.getRight() + 1);
        };
        place (startHandle, cutFrom);
        place (endHandle, cutTo);
    }

    void layoutTopButtons()
    {
        settingsButton.setBounds (getWidth() - 196, 14, 174, 36);
        settingsButton.setVisible (true);
        helpButton.setBounds (getWidth() - 296, 14, 96, 36);
        helpButton.setVisible (true);
        assistToggle.setBounds (getWidth() - 296 - 8 - zs::AssistantToggle::width, 14, zs::AssistantToggle::width, zs::AssistantToggle::height);
        assistToggle.setVisible (true);
    }

    /** Powtorki po R po odzysku z awarii (albo przy wylaczonym samoczynnym
        cieciu): lista decyzji przed miksem. Zwykle nagranie tu nie trafia. */
    void layoutEdit() {
        flow.setBounds (zs::ScreenFrame::stepsArea (getLocalBounds())); flow.setCurrent (3);
        layoutTopButtons();
        namespace L = zs::ui::review;
        abButton.setVisible (false); detailsToggle.setVisible (false); words.setVisible (false);
        auto main = zs::ScreenFrame::mainArea (getLocalBounds()); main.removeFromTop (headH() + waveHeight() + L::strip + 8);
        auto row = main.removeFromTop (36);
        playButton.setBounds (row.removeFromLeft (112));
        main.removeFromTop (8);
        feedbackArea = main.removeFromTop (24);
        cutPanel.setBounds (main); summaryArea = {};
        auto side = zs::ScreenFrame::sidebar (getLocalBounds()).reduced (22, 24); side.removeFromTop (40);
        auto actions = side.removeFromBottom (124);
        retakeButton.setVisible (true); retakeButton.setBounds (actions.removeFromBottom (36)); actions.removeFromBottom (8);
        saveButton.setBounds (actions.removeFromBottom (36)); actions.removeFromBottom (8);
        folderButton.setBounds (actions.removeFromBottom (36)); folderButton.setVisible (true);
        editToggle.setVisible (false);
        assessment.setBounds (side); assessment.setVisible (true);
        saveButton.setButtonText (PL("Dalej: posłuchaj →"));
    }

    juce::String decideSummary() const
    {
        return PL("Po przerwanym nagraniu zostały powtórzone wersy. Przy każdej posłuchaj połączenia i zdecyduj — zaznacz do wycięcia albo zostaw. ")
             + PL("Nagranie zmieni się dopiero po „Wytnij zaznaczone”. Potem posłuchasz całości i poprawisz, co trzeba.");
    }

    /** Pytanie po wczytaniu, przed odsluchem (decyzja 29.11, p. 4): wyciac pewne czy pokazac liste. */
    void askAboutRecoveredCuts()
    {
        auto list = zs::readCutList (file);
        if (list.empty()) return;
        int sure = 0;
        for (const auto& c : list) if (c.sure) ++sure;
        const int n = (int) list.size(), d = n % 10, dd = n % 100;
        const juce::String word = n == 1 ? PL ("powtórkę") : (d >= 2 && d <= 4 && (dd < 12 || dd > 14)) ? PL ("powtórki") : PL ("powtórek");
        juce::AlertWindow::showOkCancelBox (juce::AlertWindow::QuestionIcon, PL ("Powtórzone wersy"),
            PL ("Po przerwanym nagraniu znalazłem ") + juce::String (n) + " " + word
              + (sure > 0 ? PL (" (pewnych: ") + juce::String (sure) + PL ("). Wyciąć pewne? Resztę zostawię w nagraniu.")
                          : PL (". Żadna nie jest pewna — pokażę listę, żebyś zdecydował.")),
            sure > 0 ? PL ("Tak, wytnij pewne") : PL ("Pokaż listę"), PL ("Pokaż listę"), this,
            juce::ModalCallbackFunction::create ([safe = juce::Component::SafePointer<ReviewComponent> (this), sure] (int r)
            {
                if (safe == nullptr || r != 1 || sure == 0) return;
                auto l = zs::readCutList (safe->file);
                for (auto& c : l) c.state = c.sure ? tw::CutProposal::State::Accepted : tw::CutProposal::State::Rejected;
                safe->applyProposals (l);
            }));
    }

    void paintEdit(juce::Graphics& g) {
        g.fillAll(Ink::bg());
        zs::ScreenFrame::paint(g,getLocalBounds(),file.getFileNameWithoutExtension(),
            PL("Spacja — połączenie · Enter — zaznacz do wycięcia · Backspace — zostaw · ↑↓ — miejsca · Esc — wróć"));
        auto side=zs::ScreenFrame::sidebar(getLocalBounds());zs::ScreenFrame::paintPanel(g,side);
        auto main=zs::ScreenFrame::paintHead(g,getLocalBounds(),PL("03 / POSŁUCHAJ I POPRAW"),PL("Najpierw powtórzone wersy"),subtitle());
        drawWave(g,main.removeFromTop(waveHeight()));
        drawStrip(g,main.removeFromTop(zs::ui::review::strip));
        g.setColour(Ink::textNow());g.setFont(juce::Font(zs::type::heading,juce::Font::bold));g.drawText(PL("Do decyzji"),side.reduced(22,24).removeFromTop(32),juce::Justification::centredLeft);
        g.setFont(juce::Font(zs::type::small));g.setColour(Ink::textNext());g.drawFittedText(note,feedbackArea,juce::Justification::topLeft,2);
    }

    //==========================================================================
    /* "Posluchaj i popraw" (krok 3, przed miksem): fala SUROWEGO nagrania (z
       podkladem: glos z muzyka), odsluch, zaznaczanie, ciecie (bez przeliczania
       — miksu jeszcze nie ma), poprawka fragmentu, znaczniki watpliwosci,
       przyciecie ciszy z "Cofnij" i "Dalej: miks". */
    void layoutFinal()
    {
        namespace L = zs::ui::review;
        flow.setBounds (zs::ScreenFrame::stepsArea (getLocalBounds())); flow.setCurrent (3);
        layoutTopButtons();
        for (auto* c : std::initializer_list<juce::Component*> { &abButton, &detailsToggle, &words, &editToggle, &assessment, &retakeButton })
            c->setVisible (false);
        const bool tight = getHeight() < 720;
        const int bh = tight ? 32 : 36;
        auto main = zs::ScreenFrame::mainArea (getLocalBounds());
        main.removeFromTop (headH() + waveHeight() + L::strip + (tight ? 6 : 8));
        auto row = main.removeFromTop (bh);
        playButton.setBounds (row.removeFromLeft (112)); row.removeFromLeft (8);
        // powiekszenie po prawej: najpierw znika "Calosc" (zostaje klawisz 0)
        const bool all = row.getWidth() >= 260 + 16 + 40 + 6 + 40 + 6 + 80;
        if (row.getWidth() >= 200 + 16 + 86)
        {
            if (all) { zoomAllButton.setVisible (true); zoomAllButton.setBounds (row.removeFromRight (80)); row.removeFromRight (6); }
            zoomIn.setVisible (true);  zoomIn.setBounds (row.removeFromRight (40)); row.removeFromRight (6);
            zoomOut.setVisible (true); zoomOut.setBounds (row.removeFromRight (40)); row.removeFromRight (16);
        }
        zoomIn.setEnabled (view().len > juce::jmin (L::minViewSec, timelineSec()) + 1.0e-6);
        zoomOut.setEnabled (zoomed()); zoomAllButton.setEnabled (zoomed());
        doubtsButton.setVisible (! doubts.empty());
        doubtsButton.setBounds (row.removeFromLeft (juce::jmin (320, row.getWidth())));
        main.removeFromTop (tight ? 6 : 8);
        {
            auto r2 = main.removeFromTop (bh);
            const int w = (r2.getWidth() - 3 * 8) / 4;
            listenSelButton.setButtonText (w < 170 ? PL ("Posłuchaj") : PL ("Posłuchaj zaznaczenia"));
            listenSelButton.setTooltip (PL ("Odtwórz zaznaczony fragment"));
            juce::TextButton* bs[] = { &listenSelButton, &cutButton, &replaceButton, &undoButton };
            for (int i = 0; i < 4; ++i) { bs[i]->setVisible (true); bs[i]->setBounds (r2.removeFromLeft (w)); if (i < 3) r2.removeFromLeft (8); }
            replaceButton.setButtonText (w < 150 ? PL ("Popraw") : PL ("Nagraj poprawkę"));
        }
        main.removeFromTop (6);
        // jedna linia statusu (audyt 29.11): po cieciu sam komunikat, bez wcietego "Brak zaznaczenia" nad nim
        const bool statusOnly = ! hasSelection() && note.isNotEmpty();
        selection.setBorderSize ({});
        selection.setVisible (! statusOnly); selection.setBounds (main.removeFromTop (statusOnly ? 4 : 24));
        feedbackArea = main.removeFromTop (juce::jmin (statusOnly ? 64 : 44, main.getHeight()));
        // przyciecie ciszy po wczytaniu: "Cofnij" obok komunikatu (do pierwszego ciecia)
        if (trimUndoable() && feedbackArea.getWidth() > 300)
        {
            trimUndoButton.setVisible (true);
            trimUndoButton.setBounds (feedbackArea.removeFromRight (96).withSizeKeepingCentre (96, juce::jmin (bh, feedbackArea.getHeight())));
            feedbackArea.removeFromRight (8);
        }
        summaryArea = {};

        // prawy panel: watpliwosci (podsumowanie, biezace miejsce), zapis
        auto side = zs::ScreenFrame::sidebar (getLocalBounds()).reduced (22, 24);
        auto actions = side.removeFromBottom (bh);
        folderButton.setVisible (false);
        saveButton.setBounds (actions); saveButton.setVisible (true);
        saveButton.setButtonText (PL ("Dalej: miks →"));
        side.removeFromTop (32);
        doubtSummaryArea = side.removeFromTop (tight ? 46 : 56);
        side.removeFromTop (tight ? 6 : 10);
        doubtCard = {};
        const bool card = doubtIndex >= 0 && doubtIndex < (int) doubts.size();
        for (auto* b : { &keepButton, &doubtCutButton, &doubtFixButton }) b->setVisible (card);
        if (card)
        {
            // karta tak wysoka jak tekst miejsca: bez pustego pasa nad przyciskami
            juce::AttributedString why;
            why.append (juce::String::fromUTF8 (doubts[(size_t) doubtIndex].why.c_str()), juce::Font (zs::type::small));
            juce::TextLayout tl; tl.createLayout (why, (float) (side.getWidth() - 20));
            const int textH = 18 + 2 + (int) std::ceil (tl.getHeight()) + 8;
            auto c = side.removeFromTop (juce::jmin (side.getHeight() - 8, textH + 2 * bh + 8 + 4 + 16));
            doubtCard = c;
            c = c.reduced (10, 8);
            doubtTextArea = c.removeFromTop (c.getHeight() - 2 * bh - 8 - 4);
            auto b1 = c.removeFromBottom (bh); c.removeFromBottom (8);
            auto b0 = c.removeFromBottom (bh);
            const int half = (b0.getWidth() - 8) / 2;
            keepButton.setBounds (b0.removeFromLeft (half)); b0.removeFromLeft (8);
            doubtCutButton.setBounds (b0);
            doubtCutButton.setButtonText (withMusic ? PL ("Wycisz") : PL ("Wytnij"));
            doubtFixButton.setBounds (b1);
        }
        legendArea = side.removeFromBottom (juce::jmin (side.getHeight(), 44));
        positionHandles();
        updateMontageButtons();
    }

    void paintFinal (juce::Graphics& g)
    {
        g.fillAll (Ink::bg());
        zs::ScreenFrame::paint (g, getLocalBounds(), file.getFileNameWithoutExtension(),
            PL ("Klik — posłuchaj · przeciągnij — zaznacz · Delete — ") + (withMusic ? PL ("wycisz") : PL ("wytnij"))
            + PL (" · N — podejrzane miejsce · kółko — powiększ · Esc — wróć do nagrania"));
        auto side = zs::ScreenFrame::sidebar (getLocalBounds()); zs::ScreenFrame::paintPanel (g, side);
        auto main = zs::ScreenFrame::paintHead (g, getLocalBounds(), PL ("03 / POSŁUCHAJ I POPRAW"), PL ("Posłuchaj i popraw"), subtitle());
        drawWave (g, main.removeFromTop (waveHeight()));
        drawStrip (g, main.removeFromTop (zs::ui::review::strip));

        g.setFont (juce::Font (zs::type::small)); g.setColour (Ink::textNext());
        if (note.isNotEmpty()) g.drawFittedText (note, feedbackArea, juce::Justification::topLeft, 2);

        auto s = side.reduced (22, 24);
        g.setColour (Ink::textNow()); g.setFont (juce::Font (zs::type::heading, juce::Font::bold));
        g.drawText (PL ("Wątpliwości"), s.removeFromTop (32), juce::Justification::centredLeft);
        // podsumowanie u gory: kolor jak lampka
        const bool any = ! doubts.empty();
        int reds = 0; for (const auto& d : doubts) if (d.red) ++reds;
        const auto c = ! any ? Ink::green() : reds > 0 ? Ink::clip() : Ink::yellow();
        auto sum = doubtSummaryArea;
        auto dot = sum.removeFromLeft (22).withSizeKeepingCentre (14, 14).withY (sum.getY() + 4).toFloat();
        g.setColour (c.withAlpha (0.25f)); g.fillEllipse (dot.expanded (4.0f));
        g.setColour (c); g.fillEllipse (dot);
        g.setFont (juce::Font (zs::type::body, juce::Font::bold));
        g.drawFittedText (doubtSummary(), sum.withTrimmedLeft (6), juce::Justification::topLeft, 3);

        if (! doubtCard.isEmpty() && doubtIndex >= 0 && doubtIndex < (int) doubts.size())
        {
            const auto& d = doubts[(size_t) doubtIndex];
            g.setColour (Ink::raised()); g.fillRoundedRectangle (doubtCard.toFloat(), 6.0f);
            g.setColour (d.red ? Ink::clip() : Ink::yellow()); g.drawRoundedRectangle (doubtCard.toFloat().reduced (0.5f), 6.0f, 1.5f);
            auto t = doubtTextArea;
            g.setFont (juce::Font (zs::type::tiny, juce::Font::bold));
            g.drawText (PL ("MIEJSCE ") + juce::String (doubtIndex + 1) + PL (" Z ") + juce::String ((int) doubts.size())
                        + "  ·  " + plr::clock (d.from), t.removeFromTop (18), juce::Justification::centredLeft);
            zs::ScreenFrame::wrapped (g, juce::String::fromUTF8 (d.why.c_str()), t.withTrimmedTop (2), juce::Font (zs::type::small), Ink::textNow());
        }
        else if (! doubts.empty() && doubtSummaryArea.getBottom() + 80 < legendArea.getY())
        {
            g.setColour (Ink::textNext()); g.setFont (juce::Font (zs::type::small));
            zs::ScreenFrame::wrapped (g, PL ("Kliknij znacznik pod falą albo „Posłuchaj podejrzanych miejsc”. Przy każdym miejscu zdecydujesz: Zostaw, ")
                                         + (withMusic ? PL ("Wycisz") : PL ("Wytnij")) + PL (" albo Nagraj poprawkę."),
                                      juce::Rectangle<int> (s.getX(), doubtSummaryArea.getBottom() + 10, s.getWidth(), 80),
                                      juce::Font (zs::type::small), Ink::textNext());
        }
        // legenda kolorow
        if (legendArea.getHeight() >= 36)
        {
            auto l = legendArea;
            g.setFont (juce::Font (zs::type::tiny));
            for (int i = 0; i < 2; ++i)
            {
                auto r = l.removeFromTop (18);
                g.setColour (i == 0 ? Ink::yellow() : Ink::clip());
                g.fillRoundedRectangle (r.removeFromLeft (10).withSizeKeepingCentre (8, 12).toFloat(), 2.0f);
                g.setColour (Ink::textDim());
                g.drawText (i == 0 ? PL ("  wątpliwość — warto posłuchać") : PL ("  prawie pewny problem (przester)"), r, juce::Justification::centredLeft);
            }
        }
    }

    juce::String doubtSummary() const
    {
        if (doubts.empty()) return PL ("Wszystko wygląda dobrze. Posłuchaj całości i przejdź do miksu.");

        const int n = (int) doubts.size(), d = n % 10, dd = n % 100;
        return PL ("Program ma wątpliwości w ") + juce::String (n)
             + (n == 1 ? PL (" miejscu.") : (d >= 2 && d <= 4 && (dd < 12 || dd > 14)) ? PL (" miejscach.") : PL (" miejscach."));
    }

    /** "Dalej: miks" z "Posluchaj i popraw": ekran Miks z obecnym miksem albo
        probka od nowa, gdy material (ciecie, poprawka) lub brzmienie sie zmienily. */
    void goToMix() {
        if (! canEdit()) return;
        if (! cutPanel.empty()) {
            note = PL("Najpierw zdecyduj o powtórzonych wersach i kliknij „Wytnij zaznaczone”.");
            if (! editMode) { editMode = true; setRawMaterial(); }
            assessment.setText (decideSummary(), false); resized();
            repaint(); return;
        }
        player.pause(); stopSeam(); stopAt = -1.0;
        editMode = false; detailsMode = false; doneMode = false; finalMode = false;
        finalHint.clear(); doubtIndex = hoverDoubt = -1; cutFrom = cutTo = -1.0;
        note.clear();
        viewLen = 0.0; viewFrom = 0.0;
        if (mixedVersion == takeVersion && mixedStyle == wish.style && mixedTweaks == tweaks
            && review.stage() == zs::TakeReview::Stage::Ready)
            adoptResult();
        else
            startMix();
        resized(); repaint();
    }

    /** Krok 3 "Posluchaj i popraw": surowe nagranie (z podkladem: glos z
        muzyka). Miks, jesli juz byl, zostaje — liczy sie od nowa dopiero, gdy
        tu cos sie zmieni (goToMix porownuje wersje). */
    void enterFinal()
    {
        if (job != nullptr || isThreadRunning() || review.stage() == zs::TakeReview::Stage::Empty) return;
        if (! cutPanel.empty()) { goToMix(); return; }   // najpierw decyzje po R (goToMix to mowi)
        player.pause(); stopSeam(); stopAt = -1.0;
        editMode = false; doneMode = false; detailsMode = false; finalMode = true;
        note = cutsDone > 0 ? cutsNote() : trimNote();
        viewLen = 0.0; viewFrom = 0.0;
        rebuildDoubts();
        updateSelection();
        resized(); repaint();
        if (isShowing()) grabKeyboardFocus();
        setListenMaterial ([this] { repaint(); });
    }

    /** Odsluch w "Posluchaj i popraw": surowe nagranie, z podkladem glos z
        muzyka na dlugosci glosu (jak dawny montaz) — skladane w tle. */
    void setListenMaterial (std::function<void()> then = nullptr)
    {
        auto apply = [this, then]
        {
            const auto& src = rawBedMono.empty() ? review.rawAudio() : rawBedMono;
            const double rate = recorder.currentSampleRate() > 0 ? recorder.currentSampleRate() : sr;
            if (std::abs (rate - sr) > 0.1) {
                mix::Resampler convert; convert.prepare ((int) sr, (int) rate, 64);
                std::vector<float> r; convert.render (src, r);
                player.setMaterial (r, r, rate, true);
            } else player.setMaterial (src, src, sr, true);
            player.showAfter (false);
            recorder.attachPlayer (&player);
            playButton.setEnabled (true);
            viewEnvVersion = -1;
            if (then) then();
        };
        if (! hasMusic()) { rawBedMono.clear(); rawBedEnv = {}; apply(); return; }
        if (! rawBedMono.empty() && rawBedVersion == takeVersion && rawBedDb == bedParams.musicDb && rawBedDuck == bedParams.duck)
        { apply(); return; }
        struct Out { std::vector<float> mono; zs::Envelope env; };
        auto out = std::make_shared<Out>();
        const auto params = bedParams;
        runJob (PL ("Składam głos z muzyką…"), juce::jmax (2, (int) (music.seconds() / 100.0)),
            [this, out, params]
            {
                if (std::isnan (musicLufs)) musicLufs = mix::MusicBed::lufsOf (music.left, music.right, sr);
                const auto& voice = review.rawAudio();
                const auto b = mix::MusicBed::render (voice, music.left, music.right, sr, params, false, musicLufs);
                out->mono.assign (voice.size(), 0.0f);
                for (size_t i = 0; i < out->mono.size() && i < b.left.size(); ++i)
                    out->mono[i] = 0.5f * (b.left[i] + (i < b.right.size() ? b.right[i] : b.left[i]));
                out->env.build (out->mono, sr, 1400);
            },
            [this, out, params, apply]
            {
                rawBedMono = std::move (out->mono); rawBedEnv = std::move (out->env);
                rawBedVersion = takeVersion; rawBedDb = params.musicDb; rawBedDuck = params.duck;
                apply();
            },
            previewSave || previewSync);
    }

    /** Esc / "← Wroc do nagrania" / kafel Nagranie po zakonczonym nagraniu.
        "Nagraj od linii" na skonczonym nagraniu wycina wszystko od linii do
        konca, wiec pytamy, o co chodzi (Adrian 29.11). */
    void askBackToRecording()
    {
        if (job != nullptr || isThreadRunning()) return;
        player.pause();
        juce::AlertWindow::showYesNoCancelBox (juce::AlertWindow::QuestionIcon, PL ("Wrócić do nagrania?"),
            PL ("Chcesz nagrać poprawkę fragmentu czy wszystko od nowa?\n\n")
            + PL ("„Nagraj poprawkę” — zaznaczysz miejsce na fali i nagrasz tylko je; reszta zostaje.\n")
            + PL ("„Nagraj od nowa” — nowe nagranie tego odcinka; obecne zostaje na dysku."),
            PL ("Nagraj poprawkę"), PL ("Nagraj od nowa"), PL ("Anuluj"), this,
            juce::ModalCallbackFunction::create ([safe = juce::Component::SafePointer<ReviewComponent> (this)] (int r)
            {
                if (safe == nullptr) return;
                if (r == 1) safe->showFinal (PL ("Zaznacz fragment i kliknij „Nagraj poprawkę”."));
                else if (r == 2 && safe->job == nullptr && safe->onClose) safe->onClose();
            }));
    }

    void startMix() {
        player.pause(); recorder.attachPlayer (nullptr); ready.store (false); player.clear();
        for (auto* b : std::initializer_list<juce::Button*> { &playButton, &abButton, &saveButton, &editToggle }) b->setEnabled (false);
        afterEnv = {}; words.clear(); assessment.clear();
        busySinceMs = juce::jmax (1u, juce::Time::getMillisecondCounter());
        mixTweaks = tweaks;                     // watek czyta tylko te kopie
        mixBedParams = bedParams;
        bed = {}; bedRaw = {}; bedMono.clear(); bedEnv = {};
        chainView.setBusy (true); defaultsButton.setEnabled (false);
        startThread();
    }

    /** Odsluch surowego nagrania (decyzje po R, przed miksem). */
    void setRawMaterial() {
        const double rate = recorder.currentSampleRate() > 0 ? recorder.currentSampleRate() : sr;
        const auto& voice = review.rawAudio();
        if (std::abs (rate - sr) > 0.1) {
            mix::Resampler convert; convert.prepare ((int) sr, (int) rate, 64);
            std::vector<float> r; convert.render (voice, r);
            player.setMaterial (r, r, rate, true);
        } else player.setMaterial (voice, voice, sr, true);
        player.showAfter (false);
        recorder.attachPlayer (&player);
        playButton.setEnabled (true);
    }

    /** Odsluch miksu: przed = surowe, po = miks (z podkladem: glos z muzyka). */
    void setMixMaterial()
    {
        const double playbackRate=recorder.currentSampleRate()>0?recorder.currentSampleRate():sr;
        if(std::abs(playbackRate-sr)>0.1) {
            mix::Resampler convert;convert.prepare((int)sr,(int)playbackRate,64);
            std::vector<float> before,after;
            convert.render(review.rawAudio(),before);convert.render(review.mixedAudio(),after);
            player.setMaterial(std::move(before),std::move(after),playbackRate,true);
        } else player.setMaterial (review.rawAudio(), review.mixedAudio(), sr, true);
        if (! bed.left.empty()) setBedMaterial();
        recorder.attachPlayer (&player);
    }

    void updateMontageButtons() {
        const bool editable = canEdit();
        playButton.setEnabled (editable);
        const bool sel = editable && hasSelection();
        listenSelButton.setEnabled (sel);
        cutButton.setEnabled (sel);
        replaceButton.setEnabled (sel && onReplaceSelection != nullptr);
        const juce::String need = PL ("Najpierw zaznacz fragment na fali (przeciągnij myszą).");
        listenSelButton.setTooltip (sel ? PL ("Odtwórz zaznaczony fragment") : need);
        cutButton.setTooltip (sel ? (withMusic ? PL("Wycisz zaznaczony głos (muzyka gra dalej, długość bez zmian) — Delete")
                                               : PL("Wytnij zaznaczony fragment z odcinka — Delete")) : need);
        replaceButton.setTooltip (sel ? PL ("Nagraj zaznaczony fragment jeszcze raz. Reszta nagrania zostaje.") : need);
        undoButton.setEnabled (editable && (! undoStack.empty() || replacementUndoAvailable));
        const bool card = editable && doubtIndex >= 0;
        keepButton.setEnabled (card); doubtCutButton.setEnabled (card); doubtFixButton.setEnabled (card && onReplaceSelection != nullptr);
        doubtsButton.setEnabled (editable && ! doubts.empty());
        trimUndoButton.setEnabled (editable && trimUndoable());

        saveButton.setEnabled (finalMode ? editable : (editable && cutPanel.empty()));
    }

    /** Material jest i nic sie nie liczy w tle. */
    bool canEdit() const { return review.stage() != zs::TakeReview::Stage::Empty && ! isThreadRunning() && job == nullptr; }
    /** Miks: policzony i nic sie nie liczy w tle. */
    bool mixReady() const { return review.stage() == zs::TakeReview::Stage::Ready && ! isThreadRunning() && job == nullptr; }

    /** Brzmienie miksu: ten sam surowy dzwiek, miks od nowa w tle. */
    void chooseStyle (mix::Decide::Style st)
    {
        // Klik w trakcie liczenia miksu przepadal bez sladu (przeklikanie 25.10:
        // "pierwszy klik w Studyjny nie zadzialal"). Teraz czeka w kolejce i
        // rusza, gdy biezacy miks sie skonczy; watek czyta wish, wiec go nie ruszamy.
        if (! mixReady())
        {
            if (review.stage() == zs::TakeReview::Stage::Empty || editMode) return;
            queuedStyle = (int) st;
            for (int i = 0; i < 3; ++i) styleCards[i].setSelected (i == queuedStyle);
            return;
        }
        queuedStyle = -1;
        if (st == wish.style) return;
        wish.style = st;
        updateStyleButtons();
        note = PL ("Miks ") + PL (mix::Decide::styleName (st)).toLowerCase() + PL (" liczy się…");
        styleNote = true;
        startMix();
        repaint();
    }

    void updateStyleButtons()
    {
        for (int i = 0; i < 3; ++i)
            styleCards[i].setSelected (static_cast<mix::Decide::Style> (i) == wish.style);
    }

    bool hasSelection() const { return cutFrom >= 0.0 && cutTo > cutFrom; }

    void updateSelection() {
        if (hasSelection())
            selection.setText ((withMusic ? PL ("Do wyciszenia: ") : PL ("Zaznaczone: ")) + plr::clock (cutFrom) + PL ("–") + plr::clock (cutTo)
                               + " (" + plr::plNumber (cutTo - cutFrom) + PL (" s). Popraw krawędzie niebieskimi uchwytami."),
                               juce::dontSendNotification);
        else
            selection.setText (PL ("Brak zaznaczenia — przeciągnij po fali, żeby zaznaczyć fragment do ")
                               + (withMusic ? PL ("wyciszenia") : PL ("wycięcia")) + PL (" albo poprawki."),
                               juce::dontSendNotification);
        selection.setColour (juce::Label::textColourId, hasSelection() ? Ink::textNow() : Ink::textDim());
        if (finalMode)
        {
            // linia statusu: zaznaczenie albo komunikat po cieciu (layoutFinal)
            if (selection.isVisible() == (! hasSelection() && note.isNotEmpty())) resized();
            updateMontageButtons(); positionHandles();
        }
        repaint();
    }

    void moveSelectionEdge (bool start, double t)
    {
        if (! hasSelection()) return;
        t = juce::jlimit (0.0, review.seconds(), t);
        if (start) cutFrom = juce::jmin (t, cutTo - 0.05);
        else       cutTo   = juce::jmax (t, cutFrom + 0.05);
        cutFrom = juce::jmax (0.0, cutFrom); cutTo = juce::jmin (review.seconds(), cutTo);
        updateSelection();
    }

    /** Odsluch od a do b, potem stop (timerCallback). */
    void playRange (double a, double b)
    {
        stopSeam();
        player.seekSec (a); follow (a);
        player.play();
        stopAt = b;
        ++activity.listens;
        repaint();
    }

    //==========================================================================
    /** Cofniecie ciecia: surowe nagranie i stan znacznikow sprzed niego. */
    struct UndoStep
    {
        std::vector<float> raw; std::vector<tw::Event> events;
        size_t logSize = 0, diskSize = 0; int cuts = 0; double cutSec = 0.0;
        std::vector<double> seams, kept; std::vector<zs::doubt::LampMark> lamp;
    };

    /** "Wytnij" (z podkladem "Wycisz") w surowym nagraniu, przed miksem — nic
        do przeliczania; miks (jesli juz byl) przestaje pasowac i policzy sie
        od nowa przy "Dalej: miks". Z podkladem glos sie wycisza — dlugosc bez
        zmian, glos zostaje w takcie muzyki. */
    void cutSelection()
    {
        if (! finalMode || ! canEdit() || ! hasSelection()) return;
        const double from = juce::jmax (0.0, cutFrom), to = juce::jmin (cutTo, review.seconds());
        if (to - from < 0.02) return;
        if (! withMusic && to - from >= review.seconds() - 0.5)
        { note = PL ("Nie wytnę całego odcinka. Zaznacz krótszy fragment."); repaint(); return; }
        ++activity.cuts;
        player.pause(); stopAt = -1.0;
        struct Out { bool ok = false; std::vector<float> raw; std::vector<tw::Event> events; zs::Envelope before; };
        auto out = std::make_shared<Out>();
        const bool mute = withMusic; const double rate = sr;
        auto events = review.events();
        runJob (mute ? PL ("Wyciszam fragment…") : PL ("Wycinam fragment…"), 0,
            [this, out, from, to, mute, rate, events]
            {
                auto raw = review.rawAudio();
                if (mute)
                {
                    if (! tw::BackingEdit::muteRange (raw, rate, from, to)) return;
                    out->raw = std::move (raw);
                }
                else if (! zs::cutRange (raw, rate, from, to, out->raw)) return;
                for (auto e : events)
                {
                    if (e.timeSec >= from && e.timeSec < to) continue;   // wyciete razem z fragmentem
                    if (! mute) { e.timeSec = zs::doubt::afterCut (e.timeSec, from, to); e.redoFrom = zs::doubt::afterCut (e.redoFrom, from, to); }
                    out->events.push_back (e);
                }
                out->before.build (out->raw, rate, 1400);
                out->ok = ! out->raw.empty();
            },
            [this, out, from, to, mute]
            {
                if (! out->ok) { note = PL ("Nie udało się wyciąć tego fragmentu. Zaznacz go jeszcze raz."); repaint(); return; }
                UndoStep u;
                u.raw = review.rawAudio(); u.events = review.events();
                u.logSize = editLog.size(); u.diskSize = diskEdits.size(); u.cuts = cutsDone; u.cutSec = cutSecDone;
                u.seams = replacementSeams; u.kept = keptDoubts; u.lamp = lampMarks;
                undoStack.push_back (std::move (u));
                if (undoStack.size() > 5) undoStack.erase (undoStack.begin());
                review.setTake (std::move (out->raw), sr, std::move (out->events), true);   // miks od nowa przy "Dalej: miks"
                beforeEnv = std::move (out->before); afterEnv = {};
                diskEdits.push_back ({ from, to, mute });
                if (! mute)
                {
                    editLog.push_back ({ from, to });
                    for (auto& t : replacementSeams) t = zs::doubt::afterCut (t, from, to);
                    for (auto& t : keptDoubts) t = zs::doubt::afterCut (t, from, to);
                    for (auto& m : lampMarks) m.sec = zs::doubt::afterCut (m.sec, from, to);
                }
                ++cutsDone; cutSecDone += to - from;
                afterEdit (from);
            }, previewSave);
    }

    /** Wspolny koniec ciecia i cofniecia: nowa wersja (miks juz nie pasuje),
        odsluch, znaczniki. */
    void afterEdit (double seekTo)
    {
        ++takeVersion;
        saved = juce::File(); savedMp3 = juce::File();
        bed = {}; bedRaw = {}; bedMono.clear(); bedEnv = {}; afterEnv = {};
        cutFrom = cutTo = -1.0; doubtIndex = -1; hoverDoubt = -1;
        note = cutsNote();
        rebuildDoubts(); updateSelection(); resized(); repaint();
        setListenMaterial ([this, seekTo] { player.seekSec (seekTo); repaint(); });
    }

    juce::String cutsNote() const
    {
        if (cutsDone == 0) return {};
        const int n = cutsDone, d = n % 10, dd = n % 100;
        const char* frag = n == 1 ? " fragment" : (d >= 2 && d <= 4 && (dd < 12 || dd > 14)) ? " fragmenty" : " fragmentów";
        return (withMusic ? PL ("Wyciszono ") : PL ("Wycięto ")) + juce::String (n) + PL (frag) + PL (", razem ")
             + plr::plNumber (cutSecDone) + PL (" s · „Cofnij” przywraca ostatnią zmianę.");
    }

    void undoCut()
    {
        if (undoStack.empty() || ! canEdit()) return;
        auto u = std::move (undoStack.back()); undoStack.pop_back();
        const double at = player.positionSec();
        review.setTake (std::move (u.raw), sr, std::move (u.events), true);
        editLog.resize (u.logSize); diskEdits.resize (u.diskSize); cutsDone = u.cuts; cutSecDone = u.cutSec;
        replacementSeams = u.seams; keptDoubts = u.kept; lampMarks = u.lamp;
        beforeEnv.build (review.rawAudio(), sr, 1400);
        afterEdit (juce::jmin (at, review.seconds()));
        note = cutsDone > 0 ? cutsNote() : PL ("Cofnięte — nagranie jak przed cięciem.");
        repaint();
    }

    /** Przyciecie ciszy da sie cofnac do pierwszego ciecia (potem czasy sie rozjezdzaja). */
    bool trimUndoable() const { return ! untrimmed.empty() && cutsDone == 0 && undoStack.empty(); }
    /** Komunikat o przycieciu ciszy po wczytaniu (z "Cofnij" obok). */
    juce::String trimNote() const
    {
        if (untrimmed.empty() || (trimHead <= 0.0 && trimTail <= 0.0)) return {};
        juce::String t = PL ("Wyciąłem ");
        if (trimHead > 0.0) t << plr::plNumber (trimHead) << PL (" s ciszy z początku");
        if (trimHead > 0.0 && trimTail > 0.0) t << PL (" i ");
        if (trimTail > 0.0) t << plr::plNumber (trimTail) << PL (" s z końca");
        return t + PL (". Oryginał zostaje na dysku.");
    }

    /** "Cofnij" przy przycieciu ciszy: pelne nagranie (miks policzy sie od nowa). */
    void undoEdgeTrim()
    {
        if (! trimUndoable() || job != nullptr || isThreadRunning() || ! finalMode) return;
        struct Out { std::vector<float> mono; std::vector<tw::Event> events; zs::Envelope env; };
        auto out = std::make_shared<Out>();
        out->mono = std::move (untrimmed); untrimmed.clear();
        const double rate = sr;
        runJob (PL ("Przywracam ciszę…"), zs::ui::review::listenEstimateSec (out->mono.size() / rate),
            [out, rate, stop = &jobStop] { out->events = zs::TakeReview::listenOffline (out->mono, rate, stop); out->env.build (out->mono, rate, 1400); },
            [this, out]
            {
                review.setTake (std::move (out->mono), sr, std::move (out->events), true);
                beforeEnv = std::move (out->env); afterEnv = {};
                trimHead = trimTail = 0.0; editLog.clear(); diskEdits.clear();
                afterEdit (0.0);
                loadedVersion = takeVersion;   // jak na dysku
                note = PL ("Cisza przywrócona — nagranie jak na dysku.");
                repaint();
            });
    }

    //==========================================================================
    /** "Nagraj poprawke": istniejacy przeplyw poprawki fragmentu (#149).
        Czasy zaznaczenia sa czasami kopii w pamieci; gdy kopia rozni sie od
        pliku (ciecia, przyciecie ciszy), najpierw trafia na dysk (oryginal do
        "surowe"), wiec czasy zgadzaja sie z nagraniem, ktore czyta poprawka. */
    void recordCorrection()
    {
        if (! finalMode || ! canEdit() || ! hasSelection() || ! onReplaceSelection) return;
        player.pause(); stopAt = -1.0;
        const double from = cutFrom, to = juce::jmin (cutTo, review.seconds());
        auto go = [this, from, to]
        {
            replacementReload = true;
            onReplaceSelection (from, to, review.rawAudio(), sr);
        };
        if (takeVersion != loadedVersion) commitEditsToDisk (go); else go();
    }

    void commitEditsToDisk (std::function<void()> then)
    {
        auto err = std::make_shared<juce::String>();
        const auto wav = file;
        const auto log = editLog;
        const auto edits = diskEdits;
        const auto lamp = zs::doubt::lampToText (lampMarks);
        const double rate = sr;
        runJob (PL ("Zapisuję zmiany w nagraniu…"), 0,
            [this, err, wav, log, edits, lamp, rate]
            {
                const auto temp = wav.getSiblingFile (wav.getFileNameWithoutExtension() + ".zmiany.tmp.wav");
                // format i kanaly jak w oryginale (QA W2/B1), nie mono 24-bit
                juce::String e;
                if (! zs::writeEditedTake (wav, temp, review.rawAudio(), rate, edits, e))
                { *err = PL ("nie mogę zapisać nagrania"); temp.deleteFile(); return; }
                const auto dir = wav.getParentDirectory().getChildFile ("surowe");
                dir.createDirectory();
                const auto rawCopy = dir.getNonexistentChildFile (wav.getFileNameWithoutExtension(), ".wav", false);
                if (! wav.moveFileTo (rawCopy)) { *err = PL ("nie mogę przenieść oryginału do „surowe”"); temp.deleteFile(); return; }
                if (! temp.moveFileTo (wav)) { rawCopy.moveFileTo (wav); *err = PL ("nie mogę zapisać nagrania"); return; }
                // wersy promptera: na czas nowego pliku (poprawka szuka w nich zdania)
                const auto lines = wav.getSiblingFile (wav.getFileNameWithoutExtension() + ".wersy.txt");
                if (lines.existsAsFile())
                {
                    lines.copyFileTo (rawCopy.getSiblingFile (rawCopy.getFileNameWithoutExtension() + ".wersy.txt"));
                    auto marks = tw::LineLog::parse (lines.loadFileAsString().toStdString());
                    tw::LineLog out; out.begin();
                    for (auto m : marks)
                    {
                        for (const auto& c : log) m.sec = zs::doubt::afterCut (m.sec, c.first, c.second);
                        out.restart (m, m.source);
                    }
                    lines.replaceWithText (juce::String::fromUTF8 (out.toText().c_str()), false, false, "\n");
                }
                const auto lf = lampFile (wav);
                if (lf.existsAsFile()) lf.copyFileTo (lampFile (rawCopy));
                if (! lamp.empty()) lf.replaceWithText (juce::String::fromUTF8 (lamp.c_str()), false, false, "\n");
            },
            [this, err, then]
            {
                if (err->isNotEmpty())
                {
                    note = PL ("Nie udało się przygotować poprawki: ") + *err + PL (". Nagranie jest bez zmian.");
                    repaint(); return;
                }
                loadedVersion = takeVersion; editLog.clear(); diskEdits.clear(); untrimmed.clear(); trimHead = trimTail = 0.0;
                // plik na dysku i .wersy.txt sa juz po zmianach — cofanie w pamieci
                // rozjechaloby je z dyskiem (QA W4); stare wersje leza w "surowe"
                undoStack.clear();
                if (then) then();
            });
    }

    //==========================================================================
    /* Znaczniki watpliwosci (Doubts.h): kolory jak lampka nagrania. */
    static juce::String doubtWhy (const zs::Trouble& t)
    {
        switch (t.kind)
        {
            case tw::Kind::Clipping:       return PL ("Przester: próbki są ścięte i miks tego nie naprawi. Wytnij albo nagraj poprawkę.");
            case tw::Kind::LowLevel:       return PL ("Za cicho — głos mógł być daleko od mikrofonu.");
            case tw::Kind::TooHot:         return PL ("Bardzo głośno — blisko przesteru.");
            case tw::Kind::NoiseRise:      return PL ("Szum tła wyraźnie wzrósł.");
            case tw::Kind::Hum:            return PL ("Buczenie (brum z sieci) w tle.");
            case tw::Kind::DigitalSilence: return PL ("Cisza cyfrowa — dźwięk mógł się urwać.");
            case tw::Kind::LevelDrift:     return PL ("Poziom głosu odjeżdża.");
            case tw::Kind::OffAxis:        return PL ("Głos brzmi jak odsunięty od mikrofonu.");
            default: break;
        }
        return PL ("Warto posłuchać: ") + plr::kind (t.kind) + ".";
    }

    void rebuildDoubts()
    {
        using zs::doubt::Spot;
        std::vector<Spot> s;
        const auto u8 = [] (const juce::String& t) { return t.toStdString(); };
        for (const auto& t : review.timeline())
        {
            const bool red = t.kind == tw::Kind::Clipping;
            const bool watch = red || t.mustRedo || t.severity >= (int) tw::Severity::Redo
                            || t.kind == tw::Kind::LowLevel || t.kind == tw::Kind::TooHot || t.kind == tw::Kind::NoiseRise
                            || t.kind == tw::Kind::Hum || t.kind == tw::Kind::DigitalSilence;
            if (watch) s.push_back ({ t.fromSec, juce::jmax (t.fromSec + 0.2, t.toSec), red, u8 (doubtWhy (t)) });
        }
        for (const auto& c : zs::doubt::clipSpots (review.rawAudio(), sr))
            s.push_back ({ c.first, juce::jmax (c.first + 0.2, c.second), true, u8 (PL ("Przester: próbki są ścięte i miks tego nie naprawi. Wytnij albo nagraj poprawkę.")) });
        if (! withMusic)
            for (const auto& p : zs::doubt::longPauses (review.rawAudio(), sr))
                s.push_back ({ p.first, p.second, false, u8 (PL ("Długa cisza (") + plr::plNumber (p.second - p.first) + PL (" s) — może za długa pauza?")) });
        for (const auto t : replacementSeams)
            s.push_back ({ juce::jmax (0.0, t - 0.15), t + 0.15, false, u8 (PL ("Szew poprawki — posłuchaj, czy łączenie brzmi naturalnie.")) });
        for (const auto& m : lampMarks)
        {
            const auto msg = juce::String::fromUTF8 (m.msg.c_str());
            const bool red = m.state >= 3 && msg.containsIgnoreCase ("przester");
            s.push_back ({ m.sec, m.sec + 0.5, red, u8 (PL ("Lampka w trakcie nagrania zmieniła kolor: „") + msg.trim() + PL ("”.")) });
        }
        const double total = review.seconds();
        for (auto& x : s) { x.from = juce::jlimit (0.0, total, x.from); x.to = juce::jlimit (x.from, total, x.to); }
        auto merged = zs::doubt::merge (std::move (s));
        doubts.clear();
        for (auto& d : merged)
        {
            bool kept = false;
            for (const auto k : keptDoubts) if (k >= d.from - 0.3 && k <= d.to + 0.3) kept = true;
            if (! kept) doubts.push_back (std::move (d));
        }
        if (doubtIndex >= (int) doubts.size()) doubtIndex = -1;
        // Karta z przyciskami od razu dla pierwszego miejsca (audyt 29.11:
        // przyciski dopiero po kliknieciu, a w panelu puste miejsce).
        if (doubtIndex < 0 && ! doubts.empty()) { doubtIndex = 0; doubtListened = false; }
        updateDoubtUi();
    }
    /** Zaznaczenie wokol biezacego miejsca, gdy nic nie jest zaznaczone. */
    void ensureDoubtSelection()
    {
        if (hasSelection() || doubtIndex < 0 || doubtIndex >= (int) doubts.size()) return;
        const auto& d = doubts[(size_t) doubtIndex];
        cutFrom = juce::jmax (0.0, d.from - 0.2);
        cutTo = juce::jmin (review.seconds(), juce::jmax (d.to + 0.2, cutFrom + 0.8));
        updateSelection();
    }

    void updateDoubtUi()
    {
        const int n = (int) doubts.size();
        doubtsButton.setButtonText (doubtIndex >= 0 && doubtListened ? PL ("Następne podejrzane miejsce (") + juce::String (doubtIndex + 1) + "/" + juce::String (n) + ")"
                                                    : PL ("Posłuchaj podejrzanych miejsc (") + juce::String (n) + ")");
        zs::Look::setKey (doubtsButton, "N");
        doubtFixButton.setButtonText (PL ("Nagraj poprawkę"));
    }

    int doubtAt (float x) const
    {
        const auto r = stripArea();
        for (int i = 0; i < (int) doubts.size(); ++i)
        {
            const float a = xAt (doubts[(size_t) i].from, r), b = juce::jmax (a + 8.0f, xAt (doubts[(size_t) i].to, r));
            if (x >= a - 4.0f && x <= b + 4.0f) return i;
        }
        return -1;
    }

    /** Miejsce i: zaznaczenie wokol niego i odsluch od 2 s przed do 2 s po. */
    void openDoubt (int i)
    {
        if (i < 0 || i >= (int) doubts.size() || ! canEdit()) return;
        doubtIndex = i; hoverDoubt = i; doubtListened = true;
        const auto& d = doubts[(size_t) i];
        cutFrom = juce::jmax (0.0, d.from - 0.2);
        cutTo = juce::jmin (review.seconds(), juce::jmax (d.to + 0.2, cutFrom + 0.8));
        const auto w = zs::doubt::listenWindow (d, timelineSec());
        updateDoubtUi(); updateSelection(); resized();
        playRange (w.first, w.second);
    }

    void nextDoubt()
    {
        if (doubts.empty() || ! finalMode) return;
        if (doubtIndex >= 0 && ! doubtListened) { openDoubt (doubtIndex); return; }   // biezace, jeszcze nie sluchane
        int i = doubtIndex + 1;
        if (doubtIndex < 0)
        {
            const double now = player.positionSec();
            i = 0;
            for (int k = 0; k < (int) doubts.size(); ++k) if (doubts[(size_t) k].from >= now - 0.1) { i = k; break; }
        }
        openDoubt (i % (int) doubts.size());
    }

    void keepDoubt()
    {
        if (doubtIndex < 0 || doubtIndex >= (int) doubts.size()) return;
        const int i = doubtIndex;
        keptDoubts.push_back (doubts[(size_t) i].from);
        player.pause(); stopAt = -1.0;
        cutFrom = cutTo = -1.0; doubtIndex = -1;
        rebuildDoubts();
        if (doubts.empty()) { note = PL ("Wszystkie podejrzane miejsca sprawdzone."); updateSelection(); resized(); repaint(); return; }
        openDoubt (juce::jmin (i, (int) doubts.size() - 1));
    }

    /** Pasek pod fala (znaczniki). */
    juce::Rectangle<int> stripArea() const
    {
        auto r = waveArea();
        r.removeFromTop (waveHeight());
        return r.removeFromTop (22);
    }

    /** Fala i odsluch w "Posluchaj i popraw": surowe, z podkladem glos z muzyka. */
    const std::vector<float>& finalAudio() const { return rawBedMono.empty() ? review.rawAudio() : rawBedMono; }

    void buildBedView()
    {
        bedMono.assign (bed.left.size(), 0.0f);
        for (size_t i = 0; i < bed.left.size(); ++i) bedMono[i] = 0.5f * (bed.left[i] + (bed.right.empty() ? bed.left[i] : bed.right[i]));
        bedEnv.build (bedMono, sr, 1400);
    }

    /** Zmiany lampki w trakcie nagrania (MainComponent pisze je obok nagrania). */
    static juce::File lampFile (const juce::File& wav) { return wav.getSiblingFile (wav.getFileNameWithoutExtension() + ".lampka.txt"); }

    //==========================================================================
    /* Praca w tle (audyt 14.10). work: tylko na wlasnych danych i odczyt
       review (w tym czasie canEdit()/mixReady() = false, wiec nikt go nie
       zmienia). finish: na watku okna, z timerCallback. Przy zrzutach
       ekranu (waitForIt) wszystko od razu, bo liczy sie pierwsza klatka. */
    void runJob(const juce::String& label, int expectSec, std::function<void()> work,
                std::function<void()> finish, bool now = false) {
        jassert(job == nullptr);
        player.pause(); stopSeam();
        if(now) { work(); if(finish) finish(); return; }
        jobLabel=label; jobExpectSec=expectSec; jobFinish=std::move(finish);
        jobSinceMs=juce::jmax(1u,juce::Time::getMillisecondCounter());
        jobDone.store(false);
        job=std::make_unique<std::thread>([this,w=std::move(work)] { w(); jobDone.store(true); });
        // przyciski zostaja jak byly — zaslona i tak lapie wszystko; w miksie
        // updateMontageButtons wylaczal "Zapisz" na stale (przeglad 19.10)
        jobShield.setBounds (getLocalBounds()); jobShield.setVisible (true); jobShield.toFront (false);
        if (isShowing()) jobShield.grabKeyboardFocus();
        repaint();
    }
    void finishJob() {
        if(job) { job->join(); job.reset(); }
        jobSinceMs=0;
        jobShield.setVisible(false);
        if(isShowing()) grabKeyboardFocus();
        auto f=std::move(jobFinish); jobFinish=nullptr;
        if(f) f();
        repaint();
    }
    /** Nowe nagranie albo zamkniecie: poczekaj na prace, wyniku nie uzywaj. */
    void abandonJob() {
        // przesluchiwanie i odczyt sprawdzaja to co ok. 1 s nagrania — zamkniecie
        // programu nie czeka juz do minuty (przeglad 19.10)
        jobStop.store(true);
        if(job) { job->join(); job.reset(); }
        jobStop.store(false);
        jobFinish=nullptr; jobSinceMs=0;
        jobShield.setVisible(false);
    }
    //==========================================================================
    /** Rosnie z oknem — liczby i uzasadnienie w zs::ui::review (UiRules.h). */
    int waveHeight() const
    {
        if (! cutPanel.empty() && editMode) return 80;
        const int h = juce::jmax (zs::ui::review::waveMin, zs::ui::review::waveHeight (getHeight()) - juce::jmax (0, headH() - 78));
        if (finalMode) return juce::jmax (120, h + (getHeight() < 720 ? 10 : 40));   // dwa wiersze przyciskow pod fala
        return detailsMode ? juce::jmin (h, getHeight() < 720 ? 56 : 64) : getHeight() < 720 ? h - (hasMusic() ? 44 : 24) : h;   // wiersz MUZYKA w malym oknie
    }

    /** Podtytul ekranu: miks, decyzje po R albo "Posluchaj i popraw". */
    juce::String subtitle() const
    {
        if (finalMode)
            return finalHint.isNotEmpty() ? finalHint
                 : withMusic ? PL ("Posłuchaj nagrania do końca, jeszcze przed miksem. Coś niepotrzebnego? Zaznacz na fali i kliknij Wycisz.")
                             : PL ("Posłuchaj nagrania do końca, jeszcze przed miksem. Coś niepotrzebnego? Zaznacz na fali i kliknij Wytnij.");

        if (! editMode && tightDetails()) return {};   // miejsce na kafle w 960x640
        // audyt 29.11: miks ma mowic wprost, ze sciszy halas tla i co z muzyka (Decide.h: AI i odszumianie w Studyjnym i Mocnym)
        if (! editMode) return hasMusic()
            ? PL("Ta sama głośność, porównaj przed i po. Studyjny i Mocny ściszają hałas tła (telewizor, wentylator), gdy go słychać; muzyki z podkładu to nie dotyczy — leci osobno pod głosem.")
            : PL("Ta sama głośność, porównaj przed i po. Studyjny i Mocny ściszają hałas tła (telewizor, wentylator), gdy go słychać; Delikatny zostawia głos jak nagrany.");
        return PL("Surowe nagranie, jeszcze bez miksu. Najpierw zdecyduj o powtórzonych wersach.");
    }
    /** Zaawansowane rozwiniete w niskim oknie: chowamy podtytul i opisy brzmien. */
    bool tightDetails() const { return detailsMode && ! editMode && ! doneMode && getHeight() < 720; }
    int headH() const { return subtitle().isEmpty() ? 18 + 40 + 6 : zs::ScreenFrame::headHeight (getLocalBounds(), subtitle()); }

    juce::Rectangle<int> waveArea() const
    {
        namespace L = zs::ui::review;
        auto r = zs::ScreenFrame::mainArea (getLocalBounds());
        r.removeFromTop (headH());
        return r.removeFromTop (waveHeight() + L::strip);
    }

    //==========================================================================
    /* Watek roboczy: cala praca lancucha.

       Po skonczeniu NIE dotyka interfejsu. Ekran i tak patrzy trzydziesci razy
       na sekunde, wiec wystarczy, ze stan zmieni sie w TakeReview — a kazde
       wolanie repaint() z obcego watku jest bledem, ktory ujawnia sie raz na
       kilkaset uruchomien. */
    void run() override
    {
        // dluzsze nagranie: najpierw probka 15 s do odsluchu, calosc po akceptacji
        review.run (wish, mixTweaks, acceptingFull ? 0.0 : previewSec, acceptingFull);

        if (threadShouldExit()) return;
        if (hasMusic() && review.mixValid()) renderBed();

        ready.store (true);
    }

    static juce::String timeText (double t)
    {
        const int s = (int) t;
        return juce::String (s / 60) + ":" + juce::String (s % 60).paddedLeft ('0', 2);
    }

    /** Probka sie podoba: cala reszta tymi samymi ustawieniami, potem zapis. */
    void acceptPreview()
    {
        if (! mixReady()) return;
        acceptingFull = true;
        note = PL ("Miksuję całość…");
        startMix();
        repaint();
    }

    void adoptResult()
    {
        // po akceptacji probki: miks calosci gotowy -> od razu zapis i podsumowanie
        const bool goSave = std::exchange (acceptingFull, false) && ! review.isPreview();
        thenFinal = false;
        if (styleNote) { note.clear(); styleNote = false; }   // "Miks ... liczy się…" juz nieaktualne
        mixedVersion = takeVersion; mixedStyle = wish.style; mixedTweaks = mixTweaks;
        chainView.setState (review.whatIDecided().params, review.whatIMixedWith(), mixTweaks);
        chainView.setBusy (false); defaultsButton.setEnabled (chainView.canReset());
        afterEnv.build (review.mixedAudio(), sr, 1400);

        const double playbackRate=recorder.currentSampleRate()>0?recorder.currentSampleRate():sr;
        if(std::abs(playbackRate-sr)>0.1) {
            mix::Resampler convert;convert.prepare((int)sr,(int)playbackRate,64);
            std::vector<float> before,after;
            convert.render(review.rawAudio(),before);convert.render(review.mixedAudio(),after);
            player.setMaterial(std::move(before),std::move(after),playbackRate,true);
        } else player.setMaterial (review.rawAudio(), review.mixedAudio(), sr, true);
        if (! bed.left.empty()) { setBedMaterial(); buildBedView(); }
        player.showAfter (true);
        if (review.isPreview()) player.seekSec (review.previewFrom());

        recorder.attachPlayer (&player);

        juce::String all;

        for (const auto& line : review.says())
            all << PL (line.c_str()) << "\n\n";

        words.setText (all.trimEnd(), false);
        // Po prawej skutek prostymi slowami; liczby pod "Szczegoly miksu" (audyt 14.10).
        juce::String summary;
        for (const auto& line : review.plainSays())
            summary << PL ("• ") << PL (line.c_str()) << "\n\n";
        if (! bed.left.empty()) summary << PL ("• ") << bedSummary() << "\n\n";
        else if (musicProblem.isNotEmpty()) summary << PL ("• ") << musicProblem << "\n\n";
        summary << PL ("Liczby i ustawienia: „Zaawansowane ustawienia”.");
        if (review.isPreview())
            summary = PL ("PRÓBKA: zmiksowane tylko ") + juce::String ((int) review.previewSeconds()) + PL (" s od ")
                    + timeText (review.previewFrom()) + PL (". Posłuchaj (Odtwórz zaczyna od próbki). Pasuje? „Akceptuję — miksuj całość”. Inne brzmienie: kliknij kartę obok.\n\n") + summary;
        reviewSummary=summary; assessment.setText (summary, false);
        playButton.setEnabled (true); abButton.setEnabled (true);
        editToggle.setEnabled (true); saveButton.setEnabled (true);

        updateAbText();
        // Wynik dotarl, gdy czlowiek jest w montazu (podglad, powrot z miksu):
        // tam slychac surowe nagranie i widac liste do sprawdzenia, nie miks.
        if (editMode && ! doneMode) { setRawMaterial(); assessment.setText (decideSummary(), false); updateMontageButtons(); }
        // brzmienie klikniete w trakcie liczenia
        if (queuedStyle >= 0 && ! editMode && ! doneMode)
        {
            const auto st = (mix::Decide::Style) std::exchange (queuedStyle, -1);
            juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<ReviewComponent> (this), st]
                                             { if (safe != nullptr) safe->chooseStyle (st); });
        }
        resized();
        repaint();
        if (goSave && ! editMode && ! doneMode && ! finalMode)
            juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<ReviewComponent> (this)]
                                             { if (safe != nullptr && ! safe->finalMode && ! safe->editMode) safe->save(); });
    }

    //==========================================================================
    void togglePlay()
    {
        stopSeam();
        if (! (editMode || finalMode ? canEdit() : mixReady())) return;

        stopAt = -1.0;
        if (player.isPlaying()) player.pause();
        else                    player.play();

        setPlayLabel (player.isPlaying());
    }

    void setPlayLabel (bool playing)
    {
        playButton.setButtonText (playing ? PL ("Pauza") : PL ("Odtwórz"));
        zs::Look::setIcon (playButton, playing ? zs::Look::Icon::Pause : zs::Look::Icon::Play);
    }

    void toggleAb()
    {
        if (editMode || finalMode || ! mixReady()) return;   // w "Posluchaj i popraw" slychac samo nagranie (przed miksem)

        player.toggle();
        ++activity.abToggles;
        updateAbText();
        repaint();
    }

    void updateAbText()
    {
        abButton.setAfter (player.showingAfter());

        // Bez osobnego koloru napisu: zielony "PO" i zolty "PRZED" robily z
        // jednego przycisku trzeci i czwarty rodzaj, a zielen i zolcien
        // znacza u nas "dobrze" i "uwaga". Stan mowi napis.
    }

    //==========================================================================
    /* Zapis.

       Obok nagrania, pod nazwa z koncowka "__miks". Nigdy NA nagraniu: material
       surowy jest jedyna rzecza, ktorej nie da sie odtworzyc, a miks mozna
       zrobic jeszcze raz w kazdej chwili. Nadpisanie oryginalu przez wlasny
       wynik to blad, ktory robi sie raz i pamieta lata.

       Zapisujemy przez wavio, czyli ten sam kod, ktory sprawdza test
       odsluch-test — a nie przez druga droge, ktorej nikt nie sprawdza. */
    void save()
    {
        if (! mixReady()) return;
        if (damagedRecording || !review.mixValid()) {
            note=PL("Nie zapisuję wersji do publikacji: nagranie lub miks wymaga sprawdzenia.");
            repaint();return;
        }

        // Gotowy odcinek nazywa sie jak odcinek, w podfolderze "Gotowe odcinki"
        // (FinishedFiles.h). Nie nadpisujemy starszych plikow bez pytania —
        // kolejne podejscie dostaje numer "(2)".
        const auto doneDir = zs::gotowe::folderFor (file);
        doneDir.createDirectory();
        const auto target = zs::gotowe::freeTarget (doneDir, zs::gotowe::safeName (zs::gotowe::titleFromRecording (file)));

        // Bez kopii miksu (godzina = 0,7 GB), z kontrola kazdego kroku zapisu i
        // podmiana pliku dopiero po poprawnym zamknieciu (Wav.h, audyt 14.10).
        // W tle: godzina miksu to kilka sekund zapisu. W tym czasie miks sie
        // nie zmienia (mixReady() = false, styl ani montaz nie ruszy).
        // Obok WAV-a (archiwum, 24 bity) MP3 do publikacji — ta sama nazwa.
        // MP3 nie blokuje niczego: gdy sie nie uda (np. Windows N bez kodera),
        // WAV jest zapisany, a ekran Gotowe mowi, czemu MP3 nie ma.
        auto err = std::make_shared<std::string>(), mp3Err = std::make_shared<std::string>();
        const auto path = target.getFullPathName().toStdString();
        const auto mp3Target = target.withFileExtension ("mp3");
        const auto mp3Path = mp3Target.getFullPathName().toStdString();
        const int rate = (int) sr;
        const auto tags = mp3Tags();
        runJob (PL ("Zapisuję miks…"), 0,
            [this, err, mp3Err, path, mp3Path, rate, tags]
            {
                // z podkladem: stereo glos + muzyka (MusicBed), inaczej sam glos jako stereo
                // z tym samym sygnalem w obu kanalach: tor -19 LUFS mono = plik -16 LUFS
                if (! bed.left.empty()) mix::MusicBed::measureResult (bed, sr);   // dla ekranu Gotowe
                const auto& mixed = review.mixedAudio();
                const std::vector<const float*> ch = bed.left.empty() ? mix::dualMonoChannels (mixed)
                                                                      : std::vector<const float*> { bed.left.data(), bed.right.data() };
                const size_t frames = bed.left.empty() ? mixed.size() : bed.left.size();
                *err = wavio::writePcm (path, ch, frames, rate, 24);
                if (err->empty())
                {
                    *mp3Err = zs::mp3::write (mp3Path, ch, frames, rate, mp3Kbps);
                    if (mp3Err->empty() && ! tagMp3 (mp3Path, tags))
                        zs::trace ("MP3: nie udalo sie dopisac tagow ID3 (plik gra bez nich)");
                }
            },
            [this, err, mp3Err, target, mp3Target]
            {
                if (! err->empty())
                {
                    note = PL ("Nie udało się zapisać miksu — sprawdź wolne miejsce na dysku i dostęp do folderu. ")
                         + PL ("Nagranie jest bezpieczne, możesz spróbować jeszcze raz.");
                    repaint();
                    return;
                }

                saved = target;
                savedMp3 = mp3Err->empty() ? mp3Target : juce::File();
                mp3Problem = juce::String::fromUTF8 (mp3Err->c_str());
                savedVersion = mixedVersion;     // zapisany miks tej wersji montazu
                note  = PL ("Zapisane: ") + target.getFileName()
                      + (savedMp3 != juce::File() ? PL (" i ") + savedMp3.getFileName() : juce::String());
                player.pause();
                zs::gotowe::remember (file, { saved, savedMp3 });   // ekran startowy: "gotowy plik"
                copyPathButton.setButtonText (PL ("Kopiuj ścieżkę"));
                juce::String pathTip = saved.getFullPathName();
                if (savedMp3 != juce::File()) pathTip << "\n" << savedMp3.getFullPathName();
                else pathTip << "\n" << PL ("MP3 nie powstał: ") << mp3Problem;
                folderButton.setTooltip (pathTip);
                savedName.setText (saved.getFileName(), false);
                profileRemembered = false;       // nowy plik: wzorca z niego jeszcze nie ma
                doneMode = true; detailsMode = false;   // powrot do miksu: zaawansowane zwiniete
                resized();
                repaint();
            },
            previewSave);
    }

    //==========================================================================
    void drawVerdict (juce::Graphics& g, juce::Rectangle<int> r)
    {
        const auto st = review.stage();

        if (st == zs::TakeReview::Stage::Empty)
        {
            g.setColour (Ink::textDim());
            g.setFont (juce::Font (20.0f));
            g.drawFittedText (note.isNotEmpty() ? note : PL ("Nie ma czego oceniać."),
                             r, juce::Justification::topLeft, 4);
            return;
        }

        if (st != zs::TakeReview::Stage::Ready)
        {
            g.setColour (Ink::textNext());
            g.setFont (juce::Font (20.0f));
            g.drawText (st == zs::TakeReview::Stage::Listening
                            ? PL ("Słucham, co nagrałeś…")
                            : PL ("Miksuję…"),
                        r.removeFromTop (30), juce::Justification::centredLeft);

            auto bar = r.removeFromTop (6).withTrimmedRight (r.getWidth() / 3);

            g.setColour (Ink::panel());
            g.fillRect (bar);
            g.setColour (Ink::accent());
            g.fillRect (bar.withWidth ((int) (bar.getWidth() * review.progress())));
            return;
        }

        // Krok "Miks": werdykt o miksie, nie o miejscach do odsluchu — te byly
        // w montazu. Do powtorki (przester, brak sygnalu) wciaz na czerwono.
        int v = 0;
        juce::String line = review.isPreview() ? PL ("Próbka miksu gotowa. Posłuchaj, wybierz brzmienie i zaakceptuj.")
                                               : PL ("Miks gotowy. Posłuchaj przed i po, wybierz brzmienie i przejdź dalej.");
        if (damagedRecording) { v = 2; line = PL ("Podczas zapisu utracono dane. Nagraj od nowa."); }
        else if (! review.mixValid()) { v = 2; line = PL (review.verdictLine().c_str()); }
        else if (review.nearlySilent())
        {
            v = 1;
            line = PL ("Nagranie jest prawie ciche — mikrofon chyba nie dochodził. Sprawdź mikrofon w Ustawieniach i nagraj od nowa.");
        }
        else if (! review.toRedo().empty())
        {
            v = 2;
            line = PL ("Miks gotowy, ale w nagraniu zostały fragmenty do nagrania jeszcze raz (")
                 + juce::String ((int) review.toRedo().size()) + PL (") — miks ich nie naprawi.");
        }

        auto c = v == 2 ? Ink::clip() : v == 1 ? Ink::yellow() : Ink::green();

        auto dot = juce::Rectangle<int> (16, 16).withCentre ({ r.getX() + 8, r.getY() + 16 });

        g.setColour (c.withAlpha (0.25f));
        g.fillEllipse (dot.toFloat().expanded (7.0f));
        g.setColour (c);
        g.fillEllipse (dot.toFloat());

        auto txt = r.withTrimmedLeft (34);

        g.setColour (c);
        g.setFont (juce::Font (17.0f, juce::Font::bold));
        g.drawFittedText (line, txt.removeFromTop (84), juce::Justification::topLeft, 5);
    }

    //==========================================================================
    void drawWave (juce::Graphics& g, juce::Rectangle<int> r)
    {
        g.setColour (Ink::panel());
        g.fillRoundedRectangle (r.toFloat(), 6.0f);
        g.setColour (Ink::edge()); g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 6.0f, 1.0f);

        const bool after = ! finalMode && player.showingAfter() && ! afterEnv.peakDb.empty();
        if ((after ? afterEnv : beforeEnv).peakDb.empty() || review.seconds() <= 0.0)
            return;
        // "Posluchaj i popraw": fala surowego nagrania (z podkladem: glos z
        // muzyka); powiekszona — z probek widoku
        const bool zoomFinal = finalMode && zoomed();
        const auto& env = zoomFinal ? viewEnvelope (juce::jmax (1, r.getWidth() / 3))
                        : finalMode && ! rawBedEnv.peakDb.empty() ? rawBedEnv
                        : (after ? afterEnv : beforeEnv);

        const float mid = (float) r.getCentreY();
        const float half = r.getHeight() * 0.46f;

        // Przebieg rysujemy w decybelach, nie w probkach. Mowa ma szczyty koło
        // -10 dBFS i pauzy koło -60; w skali liniowej pauzy sa niewidoczna
        // kreska, a to wlasnie w nich siedzi szum i oddechy, czyli to, o co
        // czlowiek pyta.
        const int cols = r.getWidth();
        const auto v = view();

        // podklad pod glosem (Adrian 24.10: "muzyka powinna byc na wykresie"):
        // ta sama os czasu, fiolet, za fala glosu
        if (! musicEnv.peakDb.empty() && musicEnv.seconds > 0.0 && ! (finalMode && ! rawBedEnv.peakDb.empty()))
        {
            g.setColour (juce::Colour (0xff8f7cf0).withAlpha (0.30f));
            for (int x = 0; x < cols; x += 3)
            {
                const double t = v.from + (double) x / juce::jmax (1, cols) * v.len;
                const size_t i = (size_t) (t / musicEnv.seconds * musicEnv.peakDb.size());
                if (i >= musicEnv.peakDb.size()) break;
                const float norm = juce::jlimit (0.0f, 1.0f, (musicEnv.peakDb[i] + 66.0f) / 66.0f);
                if (norm > 0.0f) g.fillRect ((float) (r.getX() + x), mid - half * norm, 2.0f, half * norm * 2.0f);
            }
        }

        g.setColour ((after || finalMode ? Ink::accent() : Ink::textNext()).withAlpha (0.75f));

        // obwiednia pokrywa env.seconds od poczatku widoku; os moze byc dluzsza (muzyka)
        const double envFrom = zoomFinal ? v.from : 0.0;
        for (int x = 0; x < cols; x += 3)
        {
            const double t = v.from + (double) x / juce::jmax (1, cols) * v.len - envFrom;
            const size_t i = env.seconds > 0.0 ? (size_t) (t / env.seconds * env.peakDb.size())
                                               : (size_t) ((double) x / juce::jmax (1, cols) * env.peakDb.size());

            if (i >= env.peakDb.size()) break;

            const float db = env.peakDb[i];
            const float norm = juce::jlimit (0.0f, 1.0f, (db + 66.0f) / 66.0f);

            if (norm <= 0.0f) continue;

            g.fillRect ((float) (r.getX() + x), mid - half * norm, 2.0f, half * norm * 2.0f);
        }

        // Sufit i cel: dwie linie, ktore program obiecal
        if (review.stage() == zs::TakeReview::Stage::Ready && after)
        {
            const float ceil = juce::jlimit (0.0f, 1.0f,
                                   (review.whatIDecided().params.ceilingDbTp + 66.0f) / 66.0f);

            g.setColour (Ink::red().withAlpha (0.35f));
            g.fillRect ((float) r.getX(), mid - half * ceil, (float) r.getWidth(), 1.0f);
            g.fillRect ((float) r.getX(), mid + half * ceil, (float) r.getWidth(), 1.0f);
        }

        const auto rf = r.toFloat();
        auto clampX = [&] (float x) { return juce::jlimit (rf.getX(), rf.getRight(), x); };
        if(finalMode && hasSelection()) {   // zaznaczenie: niebieskie, krawedzie pod uchwytami
            const float a=clampX(xAt(cutFrom,r)), b=clampX(xAt(cutTo,r));
            g.setColour(Ink::accent().withAlpha(.20f));g.fillRect(a,float(r.getY()),b-a,float(r.getHeight()));
            g.setColour(Ink::accent());g.fillRect(a,float(r.getY()),1.5f,float(r.getHeight()));g.fillRect(b-1.5f,float(r.getY()),1.5f,float(r.getHeight()));
        }
        if(! editMode && ! finalMode && review.isPreview() && mixReady()) {   // probka miksu na fali
            const float a=clampX(xAt(review.previewFrom(),r)), b=clampX(xAt(review.previewFrom()+review.previewSeconds(),r));
            g.setColour(Ink::accent().withAlpha(.16f));g.fillRect(a,float(r.getY()),b-a,float(r.getHeight()));
            g.setColour(Ink::accent());g.drawRect(a,float(r.getY()),b-a,float(r.getHeight()),1.5f);
            g.setFont(juce::Font(zs::type::small,juce::Font::bold));
            g.drawText(PL("PRÓBKA"),juce::Rectangle<float>(a+4,float(r.getY())+4,juce::jmax(60.0f,b-a),16.0f),juce::Justification::centredLeft);
        }

        // igla
        const float px = xAt (player.positionSec(), r);
        if (px >= rf.getX() && px <= rf.getRight())
        {
            g.setColour (Ink::textNow());
            g.fillRect (px, (float) r.getY(), 1.5f, (float) r.getHeight());
        }

        // licznik w rogu: ciemne okienko jak w odtwarzaczu, zakres widoku obok
        const juce::Font mono (juce::Font::getDefaultMonospacedFontName(), zs::type::small, juce::Font::bold);
        const juce::String clock = plr::clock (player.positionSec()) + " / " + plr::clock (timelineSec());
        auto box = juce::Rectangle<float> (0.0f, 0.0f, (float) mono.getStringWidth (clock) + 16.0f, mono.getHeight() + 6.0f)
                       .withPosition ((float) r.getRight() - 6.0f, (float) r.getY() + 4.0f);
        box.setX (box.getX() - box.getWidth());
        g.setColour (Ink::bg().darker (0.35f).withAlpha (0.9f));
        g.fillRoundedRectangle (box, 5.0f);
        g.setColour (Ink::edge());
        g.drawRoundedRectangle (box.reduced (0.5f), 5.0f, 1.0f);
        g.setColour (Ink::textNow());
        g.setFont (mono);
        g.drawText (clock, box.toNearestInt(), juce::Justification::centred);
        if (zoomed())
        {
            const auto v = view();
            g.setColour (Ink::textDim());
            g.setFont (juce::Font (zs::type::tiny));
            g.drawText (PL ("widać ") + plr::clock (v.from) + PL ("–") + plr::clock (v.from + v.len),
                        box.toNearestInt().withX (r.getX()).withRight ((int) box.getX() - 8), juce::Justification::centredRight);
        }
    }

    //==========================================================================
    /* Pasek pod przebiegiem: gdzie co sie stalo.

       Czerwone = do powtorzenia. Zolte = miks sie zajal, ale warto wiedziec.
       Szare = drobiazgi. Kolor niesie cala wiadomosc, bo na pasek nie ma jak
       napisac czternastu nazw — nazwa pojawia sie w liscie nizej. */
    void drawStrip (juce::Graphics& g, juce::Rectangle<int> r)
    {
        const double total = review.seconds();

        if (total <= 0.0) return;

        auto strip = r.removeFromTop (22);

        g.setColour (juce::Colour (0xff141e2a));      // aneks E, pkt 4
        g.fillRect (strip);

        if (finalMode) { drawDoubts (g, strip, r); return; }

        for (const auto& t : review.timeline())
        {
            float x1 = xAt (t.fromSec, strip), x2 = xAt (t.toSec, strip);
            if (x2 < strip.getX() || x1 > strip.getRight()) continue;
            x1 = juce::jmax ((float) strip.getX(), x1); x2 = juce::jmin ((float) strip.getRight(), x2);

            // Czerwony znaczy "wracaj do mikrofonu" i nic innego. Cisza
            // cyfrowa, ktorej nie liczymy jako powodu do powtorzenia, nie moze
            // wiec byc czerwona — inaczej pasek mowi co innego niz lista pod
            // nim, a czlowiek wierzy temu, co bardziej krzyczy.
            auto c = t.mustRedo ? Ink::clip()
                   : t.severity >= (int) tw::Severity::Redo ? Ink::yellow()
                                                            : Ink::textDim();

            g.setColour (c.withAlpha (t.mustRedo ? 0.95f : 0.65f));
            g.fillRect (x1, (float) strip.getY(), juce::jmax (3.0f, x2 - x1), (float) strip.getHeight());
        }
        for (const auto sec : replacementSeams)
        {
            const float x = xAt (sec, strip);
            if (x >= strip.getX() && x <= strip.getRight())
            { g.setColour (Ink::yellow()); g.fillRect (x - 1.5f, (float) strip.getY(), 3.0f, (float) strip.getHeight()); }
        }

        // Fragmenty do powtorzenia dostaja podpis z czasem — to jedyna rzecz z
        // tego ekranu, ktora czlowiek bedzie przepisywal na kartke.
        g.setFont (juce::Font (zs::type::tiny, juce::Font::bold));
        g.setColour (Ink::clip());

        // Najwyzej trzy czasy wypisane wprost.
        //
        // Dziewiec nie zmiescilo sie w wierszu i ostatni wychodzil poza ekran
        // jako "powtó…", razem z podpowiedzia o klawiszu. Lista, ktora sama
        // sie urywa, jest gorsza niz krotsza: nie wiadomo, czy czegos nie
        // widac, czy czegos nie ma. Reszte podajemy liczba, a przejscie po
        // nich i tak idzie klawiszem.
        const auto& all = review.toRedo();
        const int shown = juce::jmin (3, (int) all.size());

        juce::String redoText;

        for (int i = 0; i < shown; ++i)
        {
            if (redoText.isNotEmpty()) redoText << "    ";
            redoText << PL ("popraw ") << plr::clock (all[(size_t) i].fromSec)
                     << PL ("–") << plr::clock (all[(size_t) i].toSec);
        }

        if (redoText.isNotEmpty())
        {
            if ((int) all.size() > shown)
                redoText << PL ("    i jeszcze ") << juce::String ((int) all.size() - shown);

            g.drawText (redoText + PL ("        N — przejdź do następnego"),
                        r.reduced (0, 2), juce::Justification::centredLeft);
        }
    }

    /** Znaczniki watpliwosci (kolor jak lampka) i dymek z jednym zdaniem. */
    void drawDoubts (juce::Graphics& g, juce::Rectangle<int> strip, juce::Rectangle<int> below)
    {
        for (int i = 0; i < (int) doubts.size(); ++i)
        {
            const auto& d = doubts[(size_t) i];
            float x1 = xAt (d.from, strip), x2 = juce::jmax (x1 + 6.0f, xAt (d.to, strip));
            if (x2 < strip.getX() || x1 > strip.getRight()) continue;
            x1 = juce::jmax ((float) strip.getX(), x1); x2 = juce::jmin ((float) strip.getRight(), x2);
            const auto c = d.red ? Ink::clip() : Ink::yellow();
            const bool on = i == doubtIndex || i == hoverDoubt;
            g.setColour (c.withAlpha (on ? 1.0f : 0.8f));
            g.fillRoundedRectangle (x1, (float) strip.getY() + 3.0f, x2 - x1, (float) strip.getHeight() - 6.0f, 2.0f);
            if (on) { g.setColour (Ink::textNow()); g.drawRoundedRectangle (x1 - 1.5f, (float) strip.getY() + 1.5f, x2 - x1 + 3.0f, (float) strip.getHeight() - 3.0f, 3.0f, 1.2f); }
        }
        const int show = hoverDoubt >= 0 ? hoverDoubt : doubtIndex;
        if (show >= 0 && show < (int) doubts.size())
        {
            // dymek pod paskiem: jedno zdanie, co zauwazono
            const auto& d = doubts[(size_t) show];
            const auto text = plr::clock (d.from) + "  " + juce::String::fromUTF8 (d.why.c_str());
            const juce::Font f (zs::type::small);
            const float w = juce::jmin ((float) below.getWidth(), f.getStringWidthFloat (text) + 24.0f);
            float x = juce::jlimit ((float) below.getX(), (float) below.getRight() - w, xAt (d.from, strip) - 12.0f);
            juce::Rectangle<float> box (x, (float) below.getY(), w, (float) juce::jmin (below.getHeight(), 22));
            g.setColour (Ink::raised()); g.fillRoundedRectangle (box, 4.0f);
            g.setColour (d.red ? Ink::clip() : Ink::yellow()); g.drawRoundedRectangle (box.reduced (0.5f), 4.0f, 1.0f);
            g.setColour (Ink::textNow()); g.setFont (f);
            g.drawFittedText (text, box.toNearestInt().reduced (10, 0), juce::Justification::centredLeft, 1);
        }
        else if (doubts.empty())
        {
            g.setColour (Ink::green()); g.setFont (juce::Font (zs::type::tiny, juce::Font::bold));
            g.drawText (PL ("Bez znaczników — program nie ma wątpliwości."), strip.reduced (8, 0), juce::Justification::centredLeft);
        }
    }

    //==========================================================================
    void timerCallback() override
    {
        if (job != nullptr)
        {
            if (jobDone.load()) finishJob();
            else { repaint(); return; }       // napis "pracuje" i licznik sekund
        }

        if (ready.exchange (false))
            adoptResult();

        cutPanel.setEnabled(canEdit());
        if(seamPlaying && !seamPlayer.isPlaying()) stopSeam();
        folderButton.setEnabled (doneMode ? saved.existsAsFile() : (file.existsAsFile() || saved.existsAsFile()));

        if (finalMode && stopAt >= 0.0 && player.isPlaying() && player.positionSec() >= stopAt)
        { player.pause(); stopAt = -1.0; }

        if ((editMode || finalMode) && ! doneMode)   // decyzje po R albo "Posluchaj i popraw"
        {
            updateMontageButtons();
            const bool playing = player.isPlaying();
            if (playing != wasPlaying) { wasPlaying = playing; setPlayLabel (playing); }
            if (playing) { followPlayback (player.positionSec()); repaint (waveArea()); }
            if (isThreadRunning()) repaint();
            return;
        }

        if (review.stage() != zs::TakeReview::Stage::Ready)
        {
            if (busySinceMs == 0) busySinceMs = juce::jmax (1u, juce::Time::getMillisecondCounter());
            playButton.setEnabled (false); abButton.setEnabled (false);
            cutButton.setEnabled(false);undoButton.setEnabled(false);
            saveButton.setEnabled (false); editToggle.setEnabled (false);
            repaint();   // pasek postepu
            return;
        }

        busySinceMs = 0;
        const bool playingNow = player.isPlaying();

        if (playingNow != wasPlaying)
        {
            wasPlaying = playingNow;
            setPlayLabel (playingNow);
        }

        if (playingNow)
            repaint (waveArea());
    }

    //==========================================================================
    void stopSeam() {
        seamPlayer.pause(); seamPlaying=false; recorder.attachPlayer(&player);
    }
    void listenCut(double from, double to) {
        if(!canEdit()) return;
        player.pause(); seamPlayer.pause();
        const auto& raw=review.rawAudio();
        const double total=raw.size()/sr;
        from=juce::jlimit(0.0,total,from); to=juce::jlimit(from,total,to);
        std::vector<float> fragment;
        // To tylko odsluch: 3 s z obu stron, srodek pominiety. Plik bez zmian.
        auto append=[&](double a,double b) {
            const size_t first=juce::jmin(raw.size(),(size_t)(a*sr));
            const size_t last=juce::jmin(raw.size(),(size_t)(b*sr));
            fragment.insert(fragment.end(),raw.begin()+first,raw.begin()+last);
        };
        append(juce::jmax(0.0,from-3),from); append(to,juce::jmin(total,to+3));
        const double rate=recorder.currentSampleRate()>0?recorder.currentSampleRate():sr;
        if(std::abs(rate-sr)>.1) {
            mix::Resampler convert; convert.prepare((int)sr,(int)rate,64);
            std::vector<float> converted; convert.render(fragment,converted); fragment=std::move(converted);
        }
        seamPlayer.setMaterial(fragment,fragment,rate);
        recorder.attachPlayer(&seamPlayer); seamPlaying=true; seamPlayer.play();
    }
    void applyProposals(const std::vector<tw::CutProposal>& proposals) {
        if(!canEdit() || cutPanel.empty()) return;
        // Plik sesji, kopia do "surowe" i lista — w tle (godzina = 0,7 GB na dysku).
        struct Out { zs::PunchResult result; bool archived=false; };
        auto out=std::make_shared<Out>();
        const auto wav=file;
        runJob(PL("Stosuję cięcia…"), 0,
            [out,wav,proposals] {
                out->result=zs::applyCutList(wav,proposals);
                if(out->result.error.isEmpty() && !out->result.applied && tw::acceptedCuts(proposals).empty()) {
                    // Wszystkie decyzje "zostaw": archiwum decyzji i pelnego nagrania,
                    // aby reczny montaz nie odziedziczyl listy ze starymi czasami.
                    const auto dir=wav.getParentDirectory().getChildFile("surowe");
                    const auto raw=dir.getNonexistentChildFile(wav.getFileNameWithoutExtension(),".wav",false);
                    out->archived=dir.createDirectory() && wav.copyFileTo(raw)
                                  && zs::cutListFile(wav).moveFileTo(zs::cutListFile(raw));
                }
            },
            [this,out,proposals] { afterProposals(out->result,out->archived,proposals); });
    }
    void afterProposals(const zs::PunchResult& result,bool archived,const std::vector<tw::CutProposal>& proposals) {
        if(result.error.isNotEmpty()) { note=PL("Nie udało się zastosować cięć: ")+result.error; repaint(); return; }
        if(!result.applied) {
            if(!tw::acceptedCuts(proposals).empty()) {
                note=PL("Nie udało się zastosować cięć. Sprawdź plik nagrania."); repaint(); return;
            }
            if(!archived) {
                note=PL("Nie udało się zachować pełnego nagrania i listy w folderze surowe (oryginały)."); repaint(); return;
            }
            cutPanel.load(file,review.rawAudio(),sr); resized();
            note=PL("Wycięto 0 fragmentów. Obie wersje pozostają w nagraniu. Pełne nagranie jest w folderze surowe (oryginały).");
            juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::InfoIcon,PL("Powtórzone wersy"),note);
            repaint(); return;
        }
        const int n=result.cuts, d=n%10, dd=n%100;
        const char* frag = n==1 ? " fragment (" : (d>=2 && d<=4 && (dd<12 || dd>14)) ? " fragmenty (" : " fragmentów (";
        juce::String message=PL("Wycięto ")+juce::String(n)+PL(frag)
            +juce::String(result.removedSec,2)+PL(" s). Pełne nagranie jest w folderze surowe (oryginały).");
        if(result.audibleSeams>0) message+=PL(" Przy ")+juce::String(result.audibleSeams)
            +PL(" połączeniach po cięciu tło się zmieniło — posłuchaj tych miejsc.");
        // Archiwizacja TSV jest wykonywana przez applyCutList. Jesli sie nie
        // udala, nie wolno proponowac starych czasow na juz przycietym pliku.
        const bool staleList=zs::cutListFile(file).existsAsFile() && !zs::writeCutList(file,{});
        if(staleList) {
            message+=PL(" Nie udało się usunąć starej listy cięć — sprawdź plik .ciecia.tsv przed ponownym otwarciem.");
        }
        juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::InfoIcon,PL("Powtórzone wersy"),message);
        // nowa wersja pliku: wczytanie i przesluchanie znow w tle
        load(file,{},false,false,[this,staleList,message] {
            if(staleList) { cutPanel.load(juce::File(),{},sr); resized(); }
            note=message; repaint();
        });
    }
    CutReviewPanel cutPanel;
    zs::Audition seamPlayer;
    bool seamPlaying=false;
    Recorder& recorder;

    juce::AudioFormatManager formats;

    zs::TakeReview review;
    mix::Decide::Wish wish = zs::TakeReview::podcastWish();   ///< w tym wynik kreatora — patrz setRoom()
    zs::Audition   player;
    bool damagedRecording=false;
    zs::Envelope   beforeEnv, afterEnv;

    juce::File file, saved;
    bool withMusic = false;   ///< nagrane do podkladu: montaz wycisza zamiast wycinac
    int queuedStyle = -1;     ///< brzmienie klikniete, gdy miks jeszcze sie liczyl
    double musicLufs = std::numeric_limits<double>::quiet_NaN();   ///< glosnosc podkladu (raz, w watku)
    juce::File musicFile;                   ///< podklad z "<nagranie>.podklad.txt"
    zs::BackingTrack music;                 ///< w czestotliwosci nagrania; watek miksu tylko czyta
    juce::String musicProblem;              ///< np. brak pliku muzyki
    zs::Envelope musicEnv;
    mix::MusicBed::Params bedParams, mixBedParams;   ///< mixBedParams: kopia dla watku
    mix::MusicBed::Result bed, bedRaw;      ///< glos po miksie / surowy, z muzyka
    static constexpr float musicLevels[3] = { -16.0f, -11.0f, -6.0f };
    juce::TextButton musicLevel[3];
    juce::ToggleButton duckButton;
    juce::Rectangle<int> musicLabelArea;

    bool hasMusic() const { return ! music.left.empty(); }
    juce::TextButton defaultsButton;
    static constexpr double previewSec = 15.0;   ///< probka miksu (Adrian 25.10)
    bool acceptingFull = false;                  ///< po akceptacji probki: calosc, potem zapis

    void buildMusicEnv()
    {
        musicEnv = {};
        if (! hasMusic()) return;
        std::vector<float> m (music.left);
        if (! music.right.empty())
            for (size_t i = 0; i < m.size() && i < music.right.size(); ++i) m[i] = 0.5f * (m[i] + music.right[i]);
        musicEnv.build (m, sr, 1400);
    }

    /** Glos z muzyka (MusicBed) — po miksie i surowy, do porownania przed/po.
        Watek miksu albo runJob; ekran czyta wynik dopiero po zakonczeniu. */
    void renderBed()
    {
        // 8:40 muzyki skladalo sie 17 s (przeklikanie 25.10). Teraz: glosnosc
        // muzyki raz, "przed" i "po" naraz w dwoch watkach, pomiar szczytu
        // dopiero przy zapisie (save) — zmierzone 12,6 s -> ok. 2,5 s.
        if (std::isnan (musicLufs)) musicLufs = mix::MusicBed::lufsOf (music.left, music.right, sr);
        std::thread raw ([this] { bedRaw = mix::MusicBed::render (review.rawAudio(), music.left, music.right, sr, mixBedParams, false, musicLufs); });
        bed = mix::MusicBed::render (review.mixedAudio(), music.left, music.right, sr, mixBedParams, false, musicLufs);
        raw.join();
    }

    void setBedMaterial()
    {
        const auto mono = [] (const mix::MusicBed::Result& b, size_t len)
        {
            std::vector<float> m (len, 0.0f);
            for (size_t i = 0; i < b.left.size() && i < len; ++i) m[i] = 0.5f * (b.left[i] + b.right[i]);
            return m;
        };
        const size_t len = juce::jmax (bed.left.size(), bedRaw.left.size());
        auto before = mono (bedRaw, len), after = mono (bed, len);
        const double playbackRate = recorder.currentSampleRate() > 0 ? recorder.currentSampleRate() : sr;
        if (std::abs (playbackRate - sr) > 0.1)
        {
            mix::Resampler convert; convert.prepare ((int) sr, (int) playbackRate, 64);
            std::vector<float> b2, a2;
            convert.render (before, b2); convert.render (after, a2);
            player.setMaterial (std::move (b2), std::move (a2), playbackRate, true);
        }
        else player.setMaterial (std::move (before), std::move (after), sr, true);
        recorder.attachPlayer (&player);
    }

    juce::String bedSummary() const
    {
        return PL ("Muzyka ") + juce::String (-mixBedParams.musicDb, 0) + PL (" dB pod głosem")
             + (mixBedParams.duck ? PL (", ściszana pod mową") : juce::String())
             + PL (". Całość stereo; po głosie muzyka gra jeszcze do ") + juce::String (mixBedParams.tailSec, 0)
             + PL (" s i łagodnie cichnie.");
    }

    void updateMusicButtons()
    {
        for (int i = 0; i < 3; ++i) zs::Look::setSelected (musicLevel[i], std::abs (musicLevels[i] - bedParams.musicDb) < 0.1f);
        duckButton.setToggleState (bedParams.duck, juce::dontSendNotification);
    }

    /** Zmiana poziomu muzyki albo sciszania: skladamy od nowa tylko glos z muzyka. */
    void remixBed()
    {
        updateMusicButtons();
        if (! hasMusic() || ! mixReady() || bed.left.empty()) return;
        const bool wasAfter = player.showingAfter();
        mixBedParams = bedParams;
        runJob (PL ("Składam głos z muzyką…"), juce::jmax (2, (int) (music.seconds() / 200.0)), [this] { renderBed(); },
            [this, wasAfter]
            {
                setBedMaterial(); buildBedView();
                player.showAfter (wasAfter);
                juce::String summary;
                for (const auto& line : review.plainSays()) summary << PL ("• ") << PL (line.c_str()) << "\n\n";
                summary << PL ("• ") << bedSummary() << "\n\n" << PL ("Liczby i ustawienia: „Zaawansowane ustawienia”.");
                reviewSummary = summary; assessment.setText (summary, false);
                repaint();
            });
    }
    juce::File savedMp3;                  ///< MP3 obok zapisanego WAV-a (puste, gdy sie nie udalo)
    juce::String mp3Problem;              ///< dlaczego MP3 nie powstal
    static constexpr int mp3Kbps = 192;   ///< zawsze stereo (glos dual-mono albo z muzyka)
    juce::String note;
    double sr = 48000.0;

    std::atomic<bool> ready { false };
    bool wasPlaying = false;

    juce::TextButton playButton, saveButton, settingsButton, helpButton;
    juce::TextButton listenSelButton, doubtsButton, keepButton, doubtCutButton, doubtFixButton, trimUndoButton;
    zs::AssistantToggle assistToggle;
    MixAbSwitch abButton;
    MixStyleCard styleCards[3];
    Activity activity;                      ///< samouczek: liczniki czynnosci
    bool styleNote = false;                 ///< note to "Miks ... liczy się…" z chooseStyle
    int takeVersion = 0, mixedVersion = -1; ///< ktora wersja montazu jest zmiksowana...
    int loadedVersion = 0, savedVersion = -1; ///< ...wczytana z dysku i zapisana jako miks (hasUnsavedEdits)
    mix::Decide::Style mixedStyle = mix::Decide::Style::Studyjny;   ///< ...i jakim brzmieniem
    /** Tor miksu: tweaks — co ustawil czlowiek, mixTweaks — kopia dla watku,
        mixedTweaks — z czym policzono obecny miks. */
    mix::Tweaks tweaks, mixTweaks, mixedTweaks;
    MixChainView chainView;
    juce::Viewport chainPort;
    juce::TextEditor words, assessment;
    zs::StepBar flow;
    juce::TextButton cutButton,undoButton,replaceButton,editToggle,detailsToggle;
    /** editMode: decyzje po R (tylko odzysk po awarii); finalMode: "Posluchaj i popraw";
        doneMode: podsumowanie po zapisie; zaden: Miks. */
    bool editMode=false,detailsMode=false,finalMode=false,doneMode=false,replacementUndoAvailable=false;
    juce::TextButton doneEditButton,retakeButton,newProjectButton;
    juce::TextButton profileButton;           ///< "Zapamietaj to brzmienie" (ekran Gotowe)
    bool profileRemembered = false;           ///< wzorzec wziety z tego miksu

    /** Wzorzec z zapisanego miksu: srednie widmo glosnych fragmentow (pierwsze
        10 minut). W tle, bo przy dlugim nagraniu to kilka sekund FFT. */
    void rememberProfile()
    {
        if (job != nullptr || ! saved.existsAsFile()) return;
        auto out = std::make_shared<mix::VoiceProfile>();
        const auto label = (zs::gotowe::titleFromRecording (file)
                            + ", " + juce::Time::getCurrentTime().formatted ("%d.%m.%Y")).toStdString();
        runJob (PL ("Zapamiętuję brzmienie…"), 0,
            [this, out, label] { *out = mix::VoiceProfile::measure (review.mixedAudio(), review.sampleRate()); out->label = label; },
            [this, out]
            {
                if (! out->valid()) { note = PL ("Nie udało się zmierzyć brzmienia — za mało mowy w nagraniu."); repaint(); return; }
                wish.profile = *out;
                profileRemembered = true;
                if (onRememberProfile) onRememberProfile (juce::String::fromUTF8 (out->toText().c_str()));
                note = PL ("Zapamiętane. Następne odcinki dostaną tę barwę (Studyjny i Mocny).");
                resized(); repaint();
            });
    }
    juce::TextEditor savedPath,savedName;
    TrimHandle startHandle,endHandle;           ///< niebieskie uchwyty krawedzi zaznaczenia
    juce::String reviewSummary;
    std::vector<double> replacementSeams;
    juce::Rectangle<int> summaryArea, feedbackArea;
    juce::Label selection;
    double cutFrom=-1,cutTo=-1;
    std::vector<UndoStep> undoStack;            ///< "Cofnij" po cieciach (najwyzej 5)
    std::vector<zs::DiskEdit> diskEdits;        ///< wyciecia i wyciszenia w kolejnosci — do powtorzenia na kanalach pliku przy zapisie
    std::vector<std::pair<double, double>> editLog;   ///< wyciecia w kolejnosci (czasy po poprzednich) — do przeliczenia wersow przy zapisie na dysk
    std::vector<float> untrimmed;               ///< nagranie sprzed przyciecia ciszy (Cofnij w Miksie)
    double trimHead = 0.0, trimTail = 0.0;      ///< przycieta cisza (s)
    int cutsDone = 0; double cutSecDone = 0.0;  ///< "Wycieto N fragmentow, razem X s"
    std::vector<zs::doubt::Spot> doubts;        ///< znaczniki watpliwosci na fali
    int doubtIndex = -1, hoverDoubt = -1;
    bool doubtListened = false;                 ///< biezace miejsce juz otwarte (odsluch), a nie tylko pokazane       ///< biezace (karta po prawej) i pod mysza
    std::vector<double> keptDoubts;             ///< "Zostaw": poczatki miejsc, ktorych juz nie pokazujemy
    std::vector<zs::doubt::LampMark> lampMarks; ///< zmiany lampki w trakcie nagrania (.lampka.txt)
    juce::Rectangle<int> doubtSummaryArea, doubtCard, doubtTextArea, legendArea;
    juce::String finalHint;                     ///< zdanie nad fala (np. po "Popraw fragment")
    bool replacementInserted = true;
    bool thenFinal = false, replacementReload = false, bedStale = false, previewSync = false;
    double stopAt = -1.0;                       ///< "Posluchaj zaznaczenia"/miejsca: tu stop
    std::vector<float> bedMono;                 ///< glos po miksie z muzyka (mono)
    zs::Envelope bedEnv;
    std::vector<float> rawBedMono;              ///< surowy glos z muzyka (mono) do fali i odsluchu w "Posluchaj i popraw"
    zs::Envelope rawBedEnv;
    int rawBedVersion = -1; float rawBedDb = 0.0f; bool rawBedDuck = false;   ///< z czego zlozono rawBedMono

    juce::TextButton folderButton;
    juce::TextButton copyPathButton;          ///< "Kopiuj ścieżkę" (ekran Gotowe)
    juce::uint32 busySinceMs = 0;   ///< kiedy zaczelo sie sluchanie/miks; 0 = nic nie trwa

    // Praca w tle poza miksem (audyt 14.10): wczytanie, ciecie, poprawki po R,
    // zapis. Godzina nagrania to ~1 min przesluchiwania — na watku okna
    // program wygladal na zawieszony. Patrz runJob().
    std::unique_ptr<std::thread> job;
    std::atomic<bool> jobDone { false };
    std::atomic<bool> jobStop { false };   ///< "przerwij" dla pracy w tle (abandonJob)
    std::function<void()> jobFinish;
    juce::String jobLabel;
    int jobExpectSec = 0;
    bool previewSave = false;       ///< zrzut ekranu: zapis od razu, bez pracy w tle
    juce::uint32 jobSinceMs = 0;
    float dragX0 = -1.0f;           ///< poczatek przeciagniecia w montazu; < 0 = brak
    double viewFrom = 0.0, viewLen = 0.0;   ///< powiekszenie fali; viewLen 0 = cale nagranie
    zs::Envelope viewEnv;
    double viewEnvFrom = -1.0, viewEnvLen = -1.0;
    int viewEnvCols = 0, viewEnvVersion = -1;
    juce::TextButton zoomIn, zoomOut, zoomAllButton;
    JobShield jobShield;
    double followPrev = -1.0;       ///< igla w poprzedniej klatce (widok idzie za odtwarzaniem)

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReviewComponent)
};
