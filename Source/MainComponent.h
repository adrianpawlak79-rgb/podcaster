/*
    MainComponent.h — to, co widac w trakcie mowienia.

    Regula projektowa: w trakcie nagrywania czlowiek patrzy na JEDNA rzecz —
    lampke. Reszta ma byc dostepna, ale nie ma sie domagac uwagi. Dlatego
    lampka jest wielka i kolorowa, a lista zdarzen szara i cicha.
*/

#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "Recorder.h"
#include "WavRepair.h"
#include "LampLogic.h"
#include "PrompterComponent.h"
#include "WizardComponent.h"
#include "ReviewComponent.h"
#include "StartComponent.h"
#include "Backing.h"
#include "Trace.h"
#include "Settings.h"
#include "InputChoice.h"
#include "StepBar.h"
#include "ScreenFrame.h"
#include "HelpComponent.h"
#include "TourOverlay.h"
#include "AssistantToggle.h"
#include "Tutorial.h"

//==============================================================================
namespace pl
{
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
            case tw::Kind::OffAxis:        return PL ("odsunięcie od mikrofonu");
            case tw::Kind::LevelDrift:     return PL ("poziom odjeżdża");
            case tw::Kind::NoiseRise:      return PL ("szum tła rośnie");
            case tw::Kind::Hum:            return PL ("brum z sieci");
            case tw::Kind::FalseStart:     return PL ("zły start");
            case tw::Kind::LowLevel:       return "za cicho";
        }
        return "?";
    }

    /** Staly napis UTF-8 — LampLogic trzyma sam wskaznik, wiec musi przezyc. */
    inline const char* adviceRaw (tw::Kind k)
    {
        switch (k)
        {
            case tw::Kind::DigitalSilence: return "sprawdź kabel i wejście";
            case tw::Kind::Clipping:       return "przykręć wzmocnienie";
            case tw::Kind::TooHot:         return "odsuń się albo przykręć";
            case tw::Kind::Plosive:        return "powtórz — odchyl się od mikrofonu";
            case tw::Kind::MouthClick:     return "powtórz frazę";
            case tw::Kind::Breath:         return "sprawdź po nagraniu";
            case tw::Kind::Sibilance:      return "sprawdź po nagraniu";
            case tw::Kind::OffAxis:        return "wróć na oś mikrofonu";
            case tw::Kind::LevelDrift:     return "poziom spadł — wróć bliżej";
            case tw::Kind::NoiseRise:      return "coś zaczęło szumieć w pokoju";
            case tw::Kind::Hum:            return "brum z sieci — sprawdź kable";
            case tw::Kind::FalseStart:     return "zacznij frazę od nowa";
            case tw::Kind::LowLevel:       return "mów głośniej albo bliżej";
        }
        return "";
    }

    inline juce::String advice (tw::Kind k) { return PL (adviceRaw (k)); }

    /** Zmierzona liczba, ktora wywolala zdarzenie. Bez niej nie da sie odroznic
        prawdziwego alarmu od falszywego — a to jest jedyne ryzyko, ktore moze
        zabic cale narzedzie. */
    inline juce::String value (tw::Kind k, float v)
    {
        switch (k)
        {
            case tw::Kind::NoiseRise:  return "+" + juce::String (v, 1) + PL (" dB nad tłem");
            case tw::Kind::Clipping:
            case tw::Kind::TooHot:
            case tw::Kind::LowLevel:   return juce::String (v, 1) + " dBFS";
            case tw::Kind::Plosive:
            case tw::Kind::MouthClick:
            case tw::Kind::Sibilance:
            case tw::Kind::OffAxis:
            case tw::Kind::Hum:        return "+" + juce::String (v, 1) + " dB";
            case tw::Kind::LevelDrift: return juce::String (v, 1) + " dB";
            case tw::Kind::FalseStart: return juce::String (v, 2) + " s";
            default:                   return juce::String (v, 1);
        }
    }

    /** Czy tego rodzaju wolno wyciszyc przyciskiem "To bylo OK".

        Przester i cisza cyfrowa NIE. To nie sa opinie programu o tym, jak cos
        brzmi — to zniszczone probki i brak sygnalu. Wyciszenie przestera
        zalatwia objaw i zostawia w pliku nagranie, ktorego nie da sie juz
        naprawic zadnym miksem. Reszta rodzajow to ocena i moze byc bledna,
        wiec te wolno uciszyc. */
    inline bool canMute (tw::Kind k)
    {
        return k != tw::Kind::Clipping && k != tw::Kind::DigitalSilence;
    }

    inline juce::String hhmmss (double s)
    {
        const int t = (int) s;
        return juce::String::formatted ("%02d:%02d", t / 60, t % 60);
    }
}

//==============================================================================
class Lamp : public juce::Component
{
public:
    /** @param dim  sygnalu chwilowo nie ma (pauza miedzy frazami). Kolor zostaje
                    zielony — nic zlego sie nie dzieje — ale gasnie, zeby dalo sie
                    jednym spojrzeniem odroznic "mowisz i jest dobrze" od
                    "cisza, czekam". */
    void setRecording(bool value) { recording=value; }
    /** Sygnal jeszcze nieoceniony: szara lampka "SLUCHAM", nie zielone "MOW"
        (audyt 14.10: zielony ma znaczyc "dobrze", a nie "czekam"). */
    void setWaiting(bool value) { if (waiting != value) { waiting = value; repaint(); } }
    void setCompact (bool value) { if (compact != value) { compact = value; repaint(); } }
    /** Pauza nagrania: lampka mowi PAUZA, jak zegar, a nie SLUCHAM. */
    void setPaused (bool value) { if (paused != value) { paused = value; repaint(); } }
    void setState (int severity, const juce::String& msg, bool dimmed = false)
    {
        state = severity;
        message = msg;
        dim = dimmed;
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().reduced (8);

        juce::Colour c;
        juce::String label;

        switch (state)
        {
            case 3:  c = zs::Ink::clip();   label = "STOP";         break;
            case 2:  c = zs::Ink::yellow(); label = "POPRAW";       break;
            case 1:  c = zs::Ink::yellow(); label = PL ("POWTÓRZ"); break;
            default: c = zs::Ink::green();  label = PL ("MÓW");     break;
        }

        if(!recording && state==0) { label=PL("GOTOWY"); c=zs::Ink::textDim(); }
        const bool listening = recording && state==0 && waiting;
        // pierwsze sekundy nagrania: juz sie nagrywa — REC, jak przy zegarze
        // (audyt 29.11: "SŁUCHAM" obok "ZACZNIJ CZYTAĆ" i REC to trzy stany naraz)
        if(listening) { label=PL("REC"); c=zs::Ink::red(); }
        if (recording && paused) { label = PL ("PAUZA"); c = zs::Ink::yellow(); }

        if (dim && state == 0)
            c = c.withMultipliedBrightness (0.72f);

        const bool idle = (! recording && state == 0) || listening || (recording && paused);

        // Niskie miejsce (okno 960x640, muzyka w panelu): zamiast kolka, ktore
        // zapadalo sie do kropki z litera, poziomy "guzik" z calym napisem.
        const bool pill = compact || r.getHeight() < 150;
        if (pill) r = getLocalBounds().reduced (8, 0);
        const juce::Font pillFont (zs::type::body, juce::Font::bold);
        juce::Rectangle<int> shape;
        int messageTop = 0;
        if (pill)
        {
            const int h = juce::jmin (40, juce::jmax (0, r.getHeight() - 10));   // 10: obwodka i poswiata
            const int w = juce::jmin (r.getWidth() - 12, juce::jmax (140, pillFont.getStringWidth (label) + 48));
            const bool withMessage = ! compact && r.getHeight() >= h + 10 + 40;
            const int block = withMessage ? h + 10 + 40 : h;
            const int top = r.getY() + juce::jmax (0, (r.getHeight() - block) / 2);
            shape = juce::Rectangle<int> (w, h).withCentre ({ r.getCentreX(), top + h / 2 });
            messageTop = withMessage ? shape.getBottom() + 10 : -1;
        }
        else
        {
            // specyfikacja E: lampka do 132 px, poswiata tylko, gdy cos mowi
            const int d = juce::jmax (0, juce::jmin (132, r.getWidth() - 40, r.getHeight() - 70));
            // lampka i zdanie pod nia razem, na srodku miejsca (zdanie nie odjezdza na dol)
            const int block = d + 10 + 18 + 48;
            const int top = r.getY() + juce::jmax (0, (r.getHeight() - block) / 2);
            shape = juce::Rectangle<int> (d, d).withCentre ({ r.getCentreX(), top + 5 + d / 2 });
            messageTop = shape.getBottom() + 18;
        }

        const auto cf = shape.toFloat();
        const float radius = cf.getHeight() / 2;
        const auto fillShape = [&] (juce::Rectangle<float> f)
        { if (pill) g.fillRoundedRectangle (f, f.getHeight() / 2); else g.fillEllipse (f); };
        if (! idle) zs::Depth::glow (g, cf, radius, c, 12.0f, dim && state == 0 ? 0.12f : 0.24f);
        // pierscien: ciemna szczelina i obwodka w kolorze stanu (makieta "Wtyczka")
        g.setColour (zs::Ink::bg());
        fillShape (cf.expanded (5.0f));
        g.setColour (recording && paused ? c.withAlpha (0.85f) : idle ? zs::Ink::edge() : c.withAlpha (0.85f));
        const auto ring = cf.expanded (4.0f);
        if (pill) g.drawRoundedRectangle (ring, ring.getHeight() / 2, 2.0f); else g.drawEllipse (ring, 2.0f);
        // dysk: swiatlo z gory po lewej
        const auto lit = idle ? juce::Colour (0xff2a3542) : c;
        g.setGradientFill (juce::ColourGradient (lit.brighter (0.45f), cf.getX() + cf.getWidth() * 0.38f, cf.getY() + cf.getHeight() * 0.3f,
                                                 lit.darker (0.25f), cf.getRight(), cf.getBottom(), true));
        fillShape (cf);

        g.setColour (recording && paused ? c : idle ? zs::Ink::textNext() : juce::Colour (0xff06140c));
        g.setFont (pill ? pillFont : juce::Font (juce::jmax (14.0f, cf.getWidth() * (recording && ! listening ? 0.22f : 0.15f)), juce::Font::bold));
        g.drawText (label, shape, juce::Justification::centred);

        g.setColour (zs::Ink::textNext());
        g.setFont (juce::Font (zs::type::body));
        if (messageTop >= 0 && ! (recording && paused))   // w pauzie stary komunikat wejscia mylil
            g.drawFittedText (message,
                              juce::Rectangle<int> (r.getX(), messageTop, r.getWidth(), 48).reduced (4, 0),
                              juce::Justification::centredTop, 2);
    }

private:
    bool recording=false;
    bool waiting=false;
    bool compact=false;
    bool paused=false;
    int state = 0;
    bool dim = false;
    juce::String message = PL ("Gotowy — kliknij Nagraj.");
};

//==============================================================================
class Meter : public juce::Component
{
public:
    void setLevel (float v) { lvl = v; repaint(); }

    void paint (juce::Graphics& g) override
    {
        // aneks specyfikacji E, pkt 3: tlo #263242, sygnal #32B9FF, znacznik
        // progu pomaranczowy, przester czerwony powyzej progu; bez poswiaty
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        g.setColour (juce::Colour (0xff263242));
        g.fillRoundedRectangle (r, 3.0f);

        const float db = lvl > 1.0e-6f ? juce::Decibels::gainToDecibels (lvl) : -60.0f;
        const float norm = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);

        // znacznik zalecanego szczytu: -12 dBFS
        const float mark = r.getX() + r.getWidth() * ((-12.0f + 60.0f) / 60.0f);
        auto bar = r.withWidth (r.getWidth() * norm);
        g.setColour (zs::Ink::accent());
        g.fillRoundedRectangle (bar.withRight (juce::jmin (bar.getRight(), mark)), 3.0f);
        if (bar.getRight() > mark)
        {
            g.setColour (db > -1.5f ? zs::Ink::clip() : zs::Ink::yellow());
            g.fillRoundedRectangle (bar.withLeft (mark), 3.0f);
        }
        g.setColour (zs::Ink::yellow());
        g.fillRect (mark, r.getY(), 1.0f, r.getHeight());

        g.setColour (zs::Ink::textNext());
        g.setFont (juce::Font (zs::type::tiny));
        g.drawText (db <= -59.0f ? juce::String ("cisza")
                                 : juce::String (db, 1) + " dBFS",
                    getLocalBounds().reduced (5, 0), juce::Justification::centredRight);
    }

private:
    float lvl = 0.0f;
};

//==============================================================================
//==============================================================================
/** Miernik segmentowy (specyfikacja E): segmenty od -60 do 0 dBFS, niebieskie
    nisko, zielone w zakresie mowy, pomaranczowe przy progu, czerwone przy
    przesterze; linia szczytu trzyma 0,9 s i opada 12 dB/s; skala i liczba. */
class SegMeter : public juce::Component
{
public:
    static constexpr int height = 50;

    void setLevel (float lin)
    {
        const float db = lin > 1.0e-6f ? juce::Decibels::gainToDecibels (lin) : -90.0f;
        const auto now = juce::Time::getMillisecondCounter();
        const float dt = lastMs == 0 ? 0.0f : (float) (now - lastMs) / 1000.0f;
        lastMs = now;
        levelDb = db;
        if (db >= peakDb) { peakDb = db; holdUntil = now + 900; }
        else if (now > holdUntil) peakDb = juce::jmax (db, peakDb - 12.0f * dt);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        auto bar = r.removeFromTop (16.0f);
        const int n = 30;
        const float gap = 3.0f, w = (bar.getWidth() - gap * (n - 1)) / n;
        const auto xOf = [&] (float db) { return bar.getX() + bar.getWidth() * juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f); };
        for (int i = 0; i < n; ++i)
        {
            const float db = -60.0f + 60.0f * (i + 0.5f) / n;
            const juce::Colour c (db > -1.5f ? 0xffe64a55 : db > -6.0f ? 0xfff0a33e : db > -24.0f ? 0xff39cf7b : 0xff30b5fc);
            const bool lit = db <= levelDb;
            g.setColour (lit ? c : juce::Colour (0xff303a46).withAlpha (0.58f));
            g.fillRoundedRectangle (bar.getX() + i * (w + gap), bar.getY(), w, bar.getHeight(), 2.0f);
        }
        if (peakDb > -60.0f)
        {
            g.setColour (zs::Ink::textNow());
            g.fillRect (xOf (peakDb) - 0.5f, bar.getY() - 2.0f, 1.5f, bar.getHeight() + 4.0f);
        }
        r.removeFromTop (3.0f);
        auto scale = r.removeFromTop (14.0f);
        g.setColour (juce::Colour (0xff8996a5));
        g.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 10.0f, juce::Font::plain));
        for (float db : { -48.0f, -24.0f, -12.0f, -6.0f, 0.0f })
        {
            const float x = xOf (db);
            const juce::String t = juce::String ((int) db);
            const float tw = 30.0f;
            g.drawText (t, juce::Rectangle<float> (juce::jlimit (scale.getX(), scale.getRight() - tw, x - tw / 2), scale.getY(), tw, scale.getHeight()),
                        db >= 0.0f ? juce::Justification::centredRight : juce::Justification::centred);
        }
        g.setColour (zs::Ink::textNext());
        g.setFont (juce::Font (zs::type::small));
        g.drawText (peakDb > -60.0f ? PL ("szczyt ") + juce::String (peakDb, 1) + " dBFS" : PL ("cisza"),
                    r.toNearestInt(), juce::Justification::centredLeft);
    }

private:
    float levelDb = -90.0f, peakDb = -90.0f;
    juce::uint32 holdUntil = 0, lastMs = 0;
};

class MainComponent : public juce::Component,
                      private juce::Timer,
                      private juce::ChangeListener
{
public:
    /** @param openForReview  nagranie do oceny od razu po starcie, zamiast
                              ekranu nagrywania. Z linii polecen: --ocena plik.wav.

        Po co to jest, poza wygoda: ekran po nagraniu dotad nie dal sie
        uruchomic inaczej niz przez prawdziwy mikrofon, czyli nie dal sie
        sprawdzic przy budowaniu. Teraz da sie — a czlowiek zyskuje mozliwosc
        obejrzenia wczorajszego nagrania bez nagrywania nowego. */
    explicit MainComponent (const juce::File& openForReview = {}, bool reviewNow = false, bool previewMode = false)
    {
        noDevice = previewMode;
        autoAssistAllowed = ! previewMode;
        if (!previewMode) {
            // Karta i wejscie z poprzedniego uruchomienia; gdy jej nie ma —
            // domyslna systemu (initialise sam wraca do domyslnej).
            const auto saved = juce::parseXML (settings.audioState());
            deviceManager.initialise (2, 2, saved.get(), true);
            deviceManager.addAudioCallback (&recorder);
            deviceManager.addChangeListener (this);
        }

        deviceBox.onChange = [this] { chooseDevice(); };
        inputBox.onChange  = [this] { chooseInput(); };
        heardLabel.setFont (juce::Font (zs::type::small));
        heardLabel.setColour (juce::Label::textColourId, zs::Ink::accent());
        heardLabel.setJustificationType (juce::Justification::centredRight);
        for (auto* c : { (juce::Component*) &deviceBox, (juce::Component*) &inputBox, (juce::Component*) &heardLabel })
            addChildComponent (*c);
        refreshInputBoxes();

        selector = std::make_unique<juce::AudioDeviceSelectorComponent> (
                       deviceManager, 1, 2, 0, 2, false, false, true, false);
        selector->setItemHeight (34);                  // jak pola i przyciski programu (JUCE: 24)
        addAndMakeVisible (*selector);

        addAndMakeVisible (lamp);

        prompterButton.onClick = [this] { if (preparation) openScript(); else openLastOrChoose(); };
        addAndMakeVisible (prompterButton);

        otherTextButton.setButtonText (PL ("Zmień tekst"));
        otherTextButton.onClick = [this] { openScript(); };
        addAndMakeVisible (otherTextButton);

        musicButton.setButtonText (PL ("Dodaj muzykę"));
        musicButton.onClick = [this] { chooseBacking(); };
        addChildComponent (musicButton);
        editScriptButton.setButtonText (PL ("Wpisz lub wklej tekst"));
        editScriptButton.onClick = [this] {
            scriptEditorOpen = ! scriptEditorOpen;
            editScriptButton.setButtonText (scriptEditorOpen ? PL ("Ukryj edytor") : PL ("Wpisz lub wklej tekst"));
            refreshHomeVisibility(); resized(); repaint();
        };
        addChildComponent (editScriptButton);

        forgetProfileButton.setButtonText (PL ("Usuń wzorzec"));
        forgetProfileButton.setTooltip (PL ("Kolejne miksy bez dociągania barwy do wzorca"));
        forgetProfileButton.onClick = [this] { settings.setVoiceProfile ({}); forgetProfileButton.setVisible (false); repaint(); };
        addChildComponent (forgetProfileButton);
        checkButton.setButtonText (PL ("Sprawdź sprzęt"));
        checkButton.onClick = [this] { enterWizard(); };
        addAndMakeVisible (checkButton);

        settingsButton.setButtonText (PL("Ustawienia"));
        settingsButton.onClick = [this] {
            if (settingsOpen)
            {
                settingsOpen = false;
                const bool returnToReview = settingsReturnToReview;
                const bool returnToPrompter = settingsReturnToPrompter;
                settingsReturnToReview = settingsReturnToPrompter = false;
                refreshHomeVisibility(); resized(); repaint();
                if (returnToReview) showReview (true);
                else if (returnToPrompter) showPrompter (true);
                return;
            }
            if (inPrompter)
            {
                settingsReturnToPrompter = true;
                showPrompter (false);
            }
            settingsOpen = true; refreshHomeVisibility(); resized(); repaint();
        };
        addAndMakeVisible(settingsButton);
        helpButton.setButtonText (PL("Pomoc"));
        helpButton.onClick = [this] { openHelp(); };
        addAndMakeVisible(helpButton);
        assistToggle.setOn (settings.assistantOn());
        assistToggle.onClick = [this] { setAssistant (assistToggle.getToggleState()); };
        addAndMakeVisible (assistToggle);
        assistOption.setButtonText (PL ("Asystent: sam pokazuje wskazówki"));
        assistOption.setToggleState (settings.assistantOn(), juce::dontSendNotification);
        assistOption.setTooltip (PL ("To samo, co przełącznik „Asystent” obok „Pomoc”. Pomoc → „Pokaż mi na ekranie” działa zawsze."));
        assistOption.setWantsKeyboardFocus (false);
        assistOption.onClick = [this] { setAssistant (assistOption.getToggleState()); };
        addChildComponent (assistOption);
        detailsButton.setButtonText (PL("Pokaż uwagi"));
        detailsButton.onClick = [this] {
            detailsOpen = !detailsOpen; refreshHomeVisibility(); resized(); repaint();
        };
        addAndMakeVisible(detailsButton);
        // Otwieranie nagran mieszka teraz na ekranie startowym (lista ostatnich).
        openButton.setButtonText (PL("Ekran startowy"));
        openButton.onClick = [this] { showStart (true); };
        addAndMakeVisible(openButton);
        zs::Look::setKind (recButton, zs::ui::ButtonKind::Record);
        updatePrompterButton();
        addAndMakeVisible (meter);
        addChildComponent (segMeter);

        recButton.setButtonText ("Nagraj");
        recButton.onClick = [this] { toggleRecord(); };
        // Bez fokusu: inaczej po kliknieciu spacja nie trafia do promptera
        // (pauza), tylko tu — i konczy nagranie (przeglad 14.10, nr 7).
        recButton.setWantsKeyboardFocus (false);
        addAndMakeVisible (recButton);

        // "Powtorz wers" istnieje tylko w trakcie nagrywania z tekstem — bez
        // tekstu nie ma wersu, do ktorego mozna by wrocic.
        repeatButton.setButtonText (PL ("Powtórz wers"));
        zs::Look::setKey (repeatButton, "R");
        repeatButton.onClick = [this] { repeatLine(); };
        repeatButton.setWantsKeyboardFocus (false);
        addChildComponent (repeatButton);

        hints.setColour (juce::Label::textColourId, zs::Ink::textNext());
        hints.setFont (juce::Font (zs::type::small));
        hints.setJustificationType (juce::Justification::centredLeft);
        hints.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (hints);

        flow.setSteps ({ PL ("Ekran startowy"), PL ("Przygotowanie"), PL ("Nagranie"),
                         PL ("Posłuchaj i popraw"), PL ("Miks") });
        flow.setTileMode();
        flow.canClickStep = [this] (int step)
        { return (step == 0 || step == 1) && ! recorder.isRecording() && ! inWizard && ! inReview; };
        flow.onStepClick = [this] (int step)
        {
            if (step == 0) showStart (true);
            else if (step == 1 && preparationButton.isVisible()) preparationButton.onClick();
        };
        addAndMakeVisible (flow);

        setWantsKeyboardFocus (true);

        folderButton.setButtonText (PL ("Folder nagrań…"));
        folderButton.onClick = [this] { chooseFolder(); };
        addAndMakeVisible (folderButton);

        // Jedno klikniecie po falszywym alarmie. Bez suwakow, bez ustawien,
        // bez grzebania w progach — ten rodzaj przestaje przerywac w tej sesji,
        // ale nadal trafia na liste.
        okButton.setButtonText (PL ("Wycisz ten typ uwagi"));
        okButton.setEnabled (false);
        okButton.onClick = [this]
        {
            if (! pl::canMute (lastFlagged))
            {
                append (PL ("--- ") + pl::kind (lastFlagged)
                        + PL (" zostaje — tego nie da się naprawić po nagraniu"));
                okButton.setEnabled (false);
                return;
            }

            mutedKinds.add ((int) lastFlagged);
            append (PL ("--- wyciszone w tym nagraniu: ") + pl::kind (lastFlagged));
            okButton.setEnabled (false);
        };
        addAndMakeVisible (okButton);

        events.setMultiLine (true);
        events.setReadOnly (true);
        events.setScrollbarsShown (true);
        events.setCaretVisible (false);
        events.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 13.0f, juce::Font::plain));
        events.setColour (juce::TextEditor::backgroundColourId, zs::Ink::panel());
        events.setColour (juce::TextEditor::textColourId,       zs::Ink::textNext());
        events.setColour (juce::TextEditor::outlineColourId,    zs::Ink::edge());
        addAndMakeVisible (events);

        status.setJustificationType (juce::Justification::centredLeft);
        status.setColour (juce::Label::textColourId, zs::Ink::textNext());
        addAndMakeVisible (status);

        nameInput.setFont (juce::Font (zs::type::body));   // przed setText: font dotyczy tylko nowego tekstu
        nameInput.setText (PL("Nowy odcinek"));
        nameInput.setIndents (10, 10);                 // tekst na srodku pola 40 px, nie przy gornej krawedzi
        nameInput.onTextChange = [this] { repaint(); };
        scriptInput.setMultiLine (true);
        scriptInput.setFont (juce::Font (zs::type::body));
        scriptInput.setReturnKeyStartsNewLine (true);
        scriptInput.setTextToShowWhenEmpty (PL("Tu możesz wpisać tekst lub otworzyć plik TXT."), zs::Ink::textDim());
        scriptInput.onTextChange = [this] { repaint(); };
        if (settings.lastScript().existsAsFile()) scriptInput.setText (settings.lastScript().loadFileAsString());
        for (auto* input : { &nameInput, &scriptInput }) {
            input->setColour (juce::TextEditor::backgroundColourId, zs::Ink::panel());
            input->setColour (juce::TextEditor::textColourId, zs::Ink::textNow());
            input->setColour (juce::TextEditor::outlineColourId, zs::Ink::edge());
            addAndMakeVisible (*input);
        }
        // autor odcinkow: trafia do tagu ID3 w MP3 (ReviewComponent::mp3Tags)
        authorInput.setFont (juce::Font (zs::type::body));
        authorInput.setText (settings.author(), juce::dontSendNotification);
        authorInput.setIndents (10, 8);
        authorInput.setTextToShowWhenEmpty (PL("np. Anna Kowalska"), zs::Ink::textDim());
        authorInput.setInputRestrictions (120);
        authorInput.setTooltip (PL("Imię lub nazwa autora zapisywana w pliku MP3 (tag ID3). Zostaw puste, jeśli nie chcesz."));
        authorInput.onTextChange = [this] { settings.setAuthor (authorInput.getText()); };
        authorInput.setColour (juce::TextEditor::backgroundColourId, zs::Ink::panel());
        authorInput.setColour (juce::TextEditor::textColourId, zs::Ink::textNow());
        authorInput.setColour (juce::TextEditor::outlineColourId, zs::Ink::edge());
        addChildComponent (authorInput);
        prepareButton.setButtonText (PL("Przejdź do nagrania →"));
        zs::Look::setKind (prepareButton, zs::ui::ButtonKind::Primary);
        prepareButton.onClick = [this] {
            if (startWithMusic && ! backingFile.existsAsFile())
            {
                juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::InfoIcon, PL ("Dodaj podkład"),
                    PL ("Wybrano nagrywanie z podkładem. Dodaj plik muzyczny, aby przejść dalej."));
                return;
            }
            preparation = false; settingsOpen = false; detailsOpen = false;
            ensurePrompter();
            prompter->load (startWithPrompter ? scriptInput.getText().trim() : juce::String());
            showPrompter (true);
        };
        addAndMakeVisible (prepareButton);
        preparationButton.setButtonText (PL("← Przygotowanie"));
        preparationButton.onClick = [this] {
            preparation = true; settingsOpen = false; if (inPrompter) showPrompter (false); resized(); repaint();
        };
        addAndMakeVisible (preparationButton);
        sessionFolder = settings.sessionFolder();
        if (! previewMode) recoverInterrupted();   // nie w zrzutach ekranu

        // ---- kreator idzie pierwszy, ale tylko raz --------------------------
        //
        // Program zaczyna od sprawdzenia sprzetu, nie od przycisku "nagrywaj".
        // Rzeczy, ktore kreator znajduje, to dokladnie te, ktorych po nagraniu
        // nie da sie naprawic — a czlowiek, ktory jeszcze nie mowi, ma uwage
        // na czytanie.
        //
        // Ale PRZY DRUGIM uruchomieniu ten sam kreator jest juz tylko bramka
        // miedzy czlowiekiem a nagrywaniem. Sprzet sie nie zmienil, pokoj tez
        // nie, a szesc krokow do przejscia zanim wolno powiedziec pierwsze
        // slowo konczy sie tym, ze ktos klika "pomin" — i wtedy program nie ma
        // ani pomiarow, ani zaufania. Wiec: raz przejdziesz, potem program
        // pamieta i tylko przypomina, kiedy to bylo.
        if (previewMode || settings.hardwareChecked())
        {
            showRecordingUi (true);
            lamp.setState (0, PL ("Gotowy — kliknij Nagraj."), true);
            if (! previewMode) showStart (true);

            const int d = settings.daysSinceCheck();

            append (PL ("sprzęt sprawdzony ")
                    + (d <= 0 ? juce::String (PL ("dzisiaj"))
                              : juce::String (d) + PL (d == 1 ? " dzień temu" : " dni temu"))
                    + (settings.hardwareSummary().isNotEmpty()
                           ? PL (": ") + settings.hardwareSummary() : juce::String())
                    + PL ("."));

            // Po miesiacu mikrofon mogl zostac przestawiony, a pokoj
            // umeblowany. Program nie blokuje nagrywania — przypomina.
            if (d >= 30)
                append (PL ("--- minął miesiąc. Jeśli coś zmieniło się w pokoju "
                            "albo w ustawieniu mikrofonu, kliknij „Sprawdź sprzęt”."));
        }
        else
        {
            showRecordingUi (true);
            if (! previewMode) showStart (true);
        }

        // Nagranie z linii polecen przeskakuje wszystko, takze kreator: nie
        // oceniamy sprzetu, tylko gotowy plik, wiec pytanie o tlo pokoju jest
        // tu bez sensu.
        if (openForReview.existsAsFile())
        {
            if (wizard != nullptr)
            {
                wizard = nullptr;
                wizardStarted = false;
                inWizard = false;
                showRecordingUi (true);
            }
            preparationAfterWizard = false;
            showStart (false);
            openReview (openForReview, reviewNow, true);
        }

        setSize (1280, 800);
        startTimerHz (30);

        // Pierwsze uruchomienie: krotkie powitanie nad ekranem startowym.
        if (! previewMode && ! openForReview.existsAsFile() && ! settings.welcomeShown())
            juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<MainComponent> (this)]
                                             { if (safe != nullptr && safe->inStart) safe->showWelcome(); });
        // Samouczek przerwany zamknieciem programu: propozycja dokonczenia.
        // (gdy czeka odzyskane nagranie, pytamy o samouczek dopiero po tamtym oknie — offerRecovered)
        else if (! previewMode && ! openForReview.existsAsFile() && settings.tutorialRunning() && recovered == juce::File())
            juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<MainComponent> (this)]
                                             { if (safe != nullptr && safe->inStart) safe->offerTutorialResume(); });
    }

    ~MainComponent() override
    {
        deviceManager.removeChangeListener (this);
        saveAudioState();
        deviceManager.removeAudioCallback (&recorder);
    }

    /** Zamkniecie okna (X, Alt+F4, wylogowanie). Nic nie ginie po cichu:
        w trakcie nagrywania — "Zakoncz i zamknij" konczy nagranie tak samo
        jak Esc (plik zamkniety, R do montazu), niezapisany montaz — pytanie.
        quitNow wolane dopiero, gdy wolno. */
    void requestClose (std::function<void()> quitNow)
    {
        if (closeAsked) return;                       // okno z pytaniem juz jest
        const auto ask = zs::ui::closing::ask (recorder.isRecording(),
                                               review != nullptr && review->hasUnsavedEdits());
        if (ask == zs::ui::closing::Ask::None) { quitNow(); return; }

        closeAsked = true;
        const bool rec = ask == zs::ui::closing::Ask::Recording;
        juce::AlertWindow::showOkCancelBox (juce::AlertWindow::QuestionIcon,
            rec ? PL ("Trwa nagrywanie") : PL ("Niezapisane zmiany"),
            rec ? PL ("Zakończyć nagrywanie i zamknąć program?\n\nNagranie zostanie zapisane, a powtórzone wersy zaczekają na decyzję po wczytaniu nagrania.")
                : PL ("Cięcia (i przycięcie ciszy) nie trafiły do zapisanego odcinka i znikną po zamknięciu.\n\n")
                  + PL ("Oryginalne nagranie zostaje na dysku bez zmian."),
            rec ? PL ("Zakończ i zamknij") : PL ("Zamknij bez zapisu"),
            rec ? PL ("Nagrywaj dalej") : PL ("Wróć"), this,
            juce::ModalCallbackFunction::create ([safe = juce::Component::SafePointer<MainComponent> (this), rec, quitNow] (int result)
            {
                if (safe == nullptr) return;
                safe->closeAsked = false;
                if (result != 1) return;
                if (rec && safe->recorder.isRecording()) safe->toggleRecord();   // jak Esc: zapis i R
                quitNow();
            }));
    }

    /** Dla okna, ktore chce zapamietac swoje polozenie. */
    Settings& userSettings() noexcept { return settings; }
    void previewSettings() { settingsOpen=true;resized();repaint(); }
    void previewPreparation (bool music = false, bool withPrompter = true)
    {
        inStart = false; preparation = true; settingsOpen = false;
        startWithMusic = music; startWithPrompter = withPrompter;
        backingFile = juce::File();
        refreshHomeVisibility(); resized(); repaint();
    }
    //==========================================================================
    // ---- pomoc, przewodniki i komunikat powitalny --------------------------------
    //
    // Okno "Jak to dziala" (HelpComponent.h) i przewodnik z dymkami
    // (TourOverlay.h) to nakladki na caly ekran. Sa tworzone przy pierwszym
    // uzyciu i siedza nad reszta; klawisze i klikniecia zatrzymuja na sobie.

    /** Id ekranu dla przewodnika (puste = ten ekran nie ma przewodnika).
        flowStep: 3/4/5 z ReviewComponent, gdy jestesmy w ocenie. */
    juce::String screenId (int flowStep = -1) const
    {
        if (inReview) return flowStep == 4 ? "posluchaj" : flowStep == 5 ? "gotowe" : "miks";
        if (inWizard || settingsOpen) return {};
        if (inStart) return "start";
        if (preparation) return "przygotowanie";
        return "nagranie";
    }

    /** Ktory z czterech krokow pomocy odpowiada ekranowi (0 Przygotowanie, 1 Nagranie,
        2 Posluchaj i popraw, 3 Miks i zapis). */
    static int helpStepFor (const juce::String& id)
    {
        return id == "nagranie" ? 1 : id == "posluchaj" ? 2 : (id == "miks" || id == "gotowe") ? 3 : 0;
    }

    std::vector<zs::TourStep> tourStepsFor (const juce::String& id)
    {
        namespace T = zs::tour;
        if (id == "start" && startScreen != nullptr) return startScreen->tourSteps();
        if ((id == "posluchaj" || id == "miks" || id == "gotowe") && review != nullptr) return review->tourSteps();

        std::vector<zs::TourStep> s;
        if (id == "przygotowanie")
        {
            s.push_back (T::both (prompterButton, editScriptButton,
                         T::T ("Tekst do promptera: wczytaj plik TXT albo wpisz lub wklej własny. Program przewinie go, gdy będziesz czytać.")));
            s.push_back (T::of (musicButton, T::T ("Podkład muzyczny zagra w Twoich słuchawkach. W nagraniu zostanie sam głos.")));
            s.push_back (T::of (meter, T::T ("Tu widać sygnał z mikrofonu. Powiedz coś — pasek powinien się ruszać.")));
            s.push_back (T::of (checkButton, T::T ("„Sprawdź sprzęt” w minutę sprawdzi mikrofon i słuchawki.")));
            s.push_back (T::of (prepareButton, T::T ("Gdy wszystko gotowe: „Przejdź do nagrania →”.")));
        }
        else if (id == "nagranie")
        {
            const auto rec = T::T ("„Nagraj” — albo spacja. Zacznij czytać, gdy będziesz gotowy; zielona lampka mówi, że wszystko gra.");
            s.push_back (T::of (recButton, rec));
            if (prompter != nullptr)
            {
                auto* p = prompter.get();
                s.push_back (T::of (p->tRecord, rec));
                s.push_back (T::rectIn (*p, [p] { return p->textCard(); },
                             T::T ("Tu jest Twój tekst. Po pauzie kliknij wers albo falę — przycisk zmieni się na „Nagraj od linii” i wznowisz od tego miejsca.")));
                s.push_back (T::of (p->tPause, T::T ("„Pauza” (spacja): nagranie czeka, aż je wznowisz.")));
                s.push_back (T::of (p->tRepeat, T::T ("„Powtórz wers” (R): pomyłka? Nagranie staje; wróć na początek wersu i kliknij „Nagraj od linii”.")));
                s.push_back (T::of (p->tEnd, T::T ("„Zakończ nagranie” (Esc) kończy nagranie i od razu przenosi do „Posłuchaj i popraw”.")));
            }
            s.push_back (T::of (lamp, T::T ("Lampka pokazuje, czy nagranie się nadaje. Gdy zmieni kolor, program podpowie, co poprawić.")));
        }
        return s;
    }

    bool hasTourSteps (const juce::String& id)
    {
        if (id.isEmpty() || tourLayer == nullptr) return false;
        for (auto& s : tourStepsFor (id))
            if (s.area && ! s.area (*tourLayer).isEmpty()) return true;
        return false;
    }

    void ensureOverlays()
    {
        if (helpPanel == nullptr)
        {
            helpPanel = std::make_unique<zs::HelpComponent>();
            helpPanel->onClose = [this] { restoreFocus(); };
            helpPanel->onShowTour = [this] { startTour (helpScreen); };
            helpPanel->onWelcomeStart = [this] { autoTourDone.addIfNotAlreadyThere ("start"); helpPanel->close(); };   // "Zaczynam": asystent zostaje wlaczony, ale start pomijamy
            helpPanel->onWelcomeTour = [this] { helpPanel->setVisible (false); startTutorialFlow(); };
            helpPanel->onTutorial = [this] { helpPanel->setVisible (false); startTutorialFlow(); };
            addChildComponent (*helpPanel);
        }
        if (tourLayer == nullptr)
        {
            tourLayer = std::make_unique<zs::TourOverlay>();
            tourLayer->onDisableAssistant = [this] { setAssistant (false); tourLayer->dismiss(); };
            tourLayer->onGuidedNext = [this] { tutorialNext(); };
            tourLayer->onGuidedSkip = [this] { tutorialSkip(); };
            tourLayer->onGuidedEnd  = [this] { endTutorial (false); };
            tourLayer->onFinish = [this] (bool completed)
            {
                if (completed && tourId.isNotEmpty()) settings.setTourSeen (tourId);
                restoreFocus();
            };
            addChildComponent (*tourLayer);
        }
        helpPanel->setBounds (getLocalBounds());
        tourLayer->setBounds (getLocalBounds());
    }

    bool overlayOpen() const
    {
        // dymek samouczka nie jest "otwarta nakladka": nie blokuje ekranu ani Pomocy
        return (helpPanel != nullptr && helpPanel->isVisible())
            || (tourLayer != nullptr && tourLayer->isVisible() && ! tourLayer->isGuided());
    }

    //---- asystent: wl./wyl. i samoczynny przewodnik ---------------------------
    /** Wlacza/wylacza asystenta: zapamietuje i ustawia wszystkie przelaczniki. */
    void setAssistant (bool on)
    {
        settings.setAssistantOn (on);
        assistToggle.setOn (on);
        assistOption.setToggleState (on, juce::dontSendNotification);
        if (review != nullptr) review->setAssistantOn (on);
        if (! overlayOpen()) restoreFocus();
    }

    /** Nowy projekt = przewodniki po ekranach (poza startowym) znowu moga sie pokazac. */
    void resetAutoTours()
    {
        const bool start = autoTourDone.contains ("start");
        autoTourDone.clear();
        if (start) autoTourDone.add ("start");
    }

    /** Wolane z timera: przy pierwszym wejsciu na ekran pokazuje jego trase dymkow,
        ale nigdy w trakcie nagrywania ani liczenia (czeka, az ekran bedzie gotowy). */
    void maybeAutoTour()
    {
        if (! autoAssistAllowed || ! settings.assistantOn() || tutorial.active()) return;
        if (recorder.isRecording() || recorder.cueRunning() || correctionMode || correctionWaitingStart) return;
        if (inWizard || settingsOpen || overlayOpen() || ! settings.welcomeShown()) return;
        if (juce::ModalComponentManager::getInstance()->getNumModalComponents() > 0) return;
        if (inReview && (review == nullptr || ! review->tourReady())) return;

        const auto id = screenId (inReview && review != nullptr ? review->flowStepNow() : -1);
        if (id.isEmpty() || autoTourDone.contains (id)) return;
        startTour (id);   // zapisuje id jako pokazane takze wtedy, gdy ekran nie ma czego wskazac
    }

    void restoreFocus()
    {
        if (inReview && review != nullptr) review->grabKeyboardFocus();
        else if (inStart && startScreen != nullptr) startScreen->focusName();
        else if (inPrompter && prompter != nullptr) prompter->grabKeyboardFocus();
        else grabKeyboardFocus();
    }

    /** Okno "Jak to dziala"; flowStep tylko z oceny (3/4/5). */
    void openHelp (int flowStep = -1)
    {
        if (recorder.isRecording() || overlayOpen()) return;
        ensureOverlays();
        helpScreen = screenId (flowStep);
        helpPanel->showHelp (helpStepFor (helpScreen), hasTourSteps (helpScreen),
                             helpScreen.isNotEmpty() && settings.tourSeen (helpScreen));
    }

    void startTour (const juce::String& id, int firstStep = 0)
    {
        ensureOverlays();
        tourId = id;
        autoTourDone.addIfNotAlreadyThere (id);
        tourLayer->setAssistantLink (settings.assistantOn());
        helpPanel->setVisible (false);
        if (! tourLayer->begin (tourStepsFor (id), firstStep)) restoreFocus();
    }

    /** Komunikat powitalny: raz, przy pierwszym uruchomieniu. remember = false w podgladach. */
    void showWelcome (bool remember = true)
    {
        ensureOverlays();
        if (remember) settings.setWelcomeShown();
        helpPanel->showWelcome();
    }

    void previewHelp (int tab)
    {
        previewPreparation();
        openHelp();
        helpPanel->selectTab (tab, tab == 0);
    }

    void previewWelcome (const juce::File& folder)
    {
        previewStart (folder);
        showWelcome (false);
    }

    void previewTour (const juce::String& id, int firstStep, const juce::File& fixture)
    {
        const auto folder = fixture.getParentDirectory();
        if (id == "posluchaj") previewReview (fixture, true);
        else if (id == "miks") previewReview (fixture);
        else if (id == "gotowe") previewReview (fixture, false, true);
        else if (id == "start") previewStart (folder);
        else if (id == "nagranie") previewPrompter();
        else if (id == "przygotowanie") previewPreparation();
        startTour (id, firstStep);
    }

    //==========================================================================
    // ---- samouczek (Tutorial.h) ---------------------------------------------------
    //
    // Prowadzi przez caly program na krotkim nagraniu proby. Logika krokow jest
    // w zs::tut::Tutorial (test: Tests/samouczek-test.cpp); tutaj: projekt proby,
    // obserwacja ekranu co klatke zegara i dymek (TourOverlay w trybie Guided).
    // Nagrania proby ida do podfolderu "Samouczek" folderu nagran — lista
    // "Ostatnie nagrania" (StartComponent) czyta tylko folder glowny, wiec ich
    // nie pokazuje.

    using TutStep = zs::tut::Step;

    /** "Samouczek" z powitania, Pomocy albo ekranu startowego. Gdy jest zapisany
        krok — pytanie: wznowic czy od nowa. */
    void startTutorialFlow()
    {
        if (recorder.isRecording() || correctionMode || inWizard) return;
        if (tutorial.active()) { showTutorialStep(); return; }

        TutStep step; bool show = false;
        const auto file = settings.tutorialFile();
        if (zs::tut::Tutorial::load (settings.tutorialStep().toStdString(), file.existsAsFile(), step, show)
            && step != TutStep::Welcome)
        {
            juce::AlertWindow::showYesNoCancelBox (juce::AlertWindow::QuestionIcon, PL ("Samouczek"),
                PL ("Samouczek był przerwany na kroku: „") + tutorialStepLabel (step)
                  + PL ("”.\n\nWznowić od tego miejsca czy zacząć od nowa?"),
                PL ("Wznów"), PL ("Od nowa"), PL ("Anuluj"), this,
                juce::ModalCallbackFunction::create ([safe = juce::Component::SafePointer<MainComponent> (this), step] (int r)
                {
                    if (safe == nullptr) return;
                    if (r == 1) safe->beginTutorial (step);
                    else if (r == 2) safe->beginTutorial (TutStep::Welcome);
                }));
            return;
        }
        beginTutorial (TutStep::Welcome);
    }

    /** Przy starcie: samouczek byl w toku, gdy program sie zamknal. */
    void offerTutorialResume()
    {
        TutStep step; bool show = false;
        if (! zs::tut::Tutorial::load (settings.tutorialStep().toStdString(), settings.tutorialFile().existsAsFile(), step, show))
        { settings.setTutorialStep ({}, false); return; }
        juce::AlertWindow::showYesNoCancelBox (juce::AlertWindow::QuestionIcon, PL ("Dokończyć samouczek?"),
            PL ("Ostatnio program zamknął się w trakcie samouczka (krok: „") + tutorialStepLabel (step)
              + PL ("”).\n\nDokończyć teraz? Możesz też wrócić do niego później: Pomoc → Samouczek."),
            PL ("Dokończ"), PL ("Od nowa"), PL ("Nie teraz"), this,
            juce::ModalCallbackFunction::create ([safe = juce::Component::SafePointer<MainComponent> (this), step] (int r)
            {
                if (safe == nullptr) return;
                if (r == 1) safe->beginTutorial (step);
                else if (r == 2) safe->beginTutorial (TutStep::Welcome);
                else safe->settings.setTutorialStep (safe->settings.tutorialStep(), false);   // nie pytamy przy kazdym starcie
            }));
    }

    /** Projekt proby i pierwszy dymek. from: krok (po wznowieniu z resumePoint). */
    void beginTutorial (TutStep from, bool preview = false)
    {
        const bool showOnly = ! preview && ! haveMicrophone();
        ensureOverlays();
        helpPanel->setVisible (false);
        if (tourLayer->isVisible() && ! tourLayer->isGuided()) tourLayer->dismiss();

        // projekt proby: nazwa, gotowy tekst, sam glos z prompterem
        if (! tutorialRestore.saved)
            tutorialRestore = { true, nameInput.getText(), scriptInput.getText(),
                                startWithPrompter, startWithMusic, scriptEditorOpen, backingFile };
        nameInput.setText (PL ("Mój pierwszy odcinek (próba)"), juce::dontSendNotification);
        scriptInput.setText (tutorialScript(), juce::dontSendNotification);
        startWithPrompter = true; startWithMusic = false; backingFile = juce::File();
        scriptEditorOpen = false;
        resetAutoTours();

        const auto file = settings.tutorialFile();
        const bool toReview = ! preview && file.existsAsFile()
                              && (zs::tut::screenOf (from) == zs::tut::Screen::Final || zs::tut::screenOf (from) == zs::tut::Screen::Mix
                                  || zs::tut::screenOf (from) == zs::tut::Screen::Done);
        if (! preview)
        {
            if (inStart) showStart (false);
            if (inReview) closeReview();
            if (inPrompter) showPrompter (false);
            if (toReview) openReview (file, false, true);   // miks: od tego samego pliku
            else afterStartChoice();
        }

        tutorial.begin (showOnly, from);
        tutorialSeen = {};
        if (! preview) settings.setTutorialStep (tutorial.save(), true);
        showTutorialStep();

        if (showOnly)
            juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::InfoIcon, PL ("Samouczek bez mikrofonu"),
                PL ("Nie widzę mikrofonu, więc nagrania próby nie będzie. Samouczek pokaże, co gdzie jest — ")
                + PL ("każdy krok ma przycisk „Dalej”, a miks i odsłuch całości zobaczysz na krótkim przykładzie.\n\n")
                + PL ("Mikrofon podłączysz i wybierzesz w „Sprawdź sprzęt” albo w Ustawieniach."));
    }

    /** Konczy samouczek. completed: przeszedl do konca. */
    void endTutorial (bool completed)
    {
        if (tourLayer != nullptr) tourLayer->endGuided();
        const auto saved = tutorial.save();
        tutorial.stop();
        if (tutorialRestore.saved)
        {
            scriptInput.setText (tutorialRestore.script, juce::dontSendNotification);
            nameInput.setText (tutorialRestore.name, juce::dontSendNotification);
            // wybory sprzed proby (QA W3): podklad, prompter, muzyka
            startWithPrompter = tutorialRestore.prompter; startWithMusic = tutorialRestore.music;
            scriptEditorOpen = tutorialRestore.editorOpen; backingFile = tutorialRestore.backing;
            tutorialRestore = {};
        }
        if (completed)
        {
            settings.setTutorialDone();
            setAssistant (true);
            cleanTutorialFolder();
            // przewodniki po ekranach: juz obejrzane, asystent ich zaraz nie powtorzy
            for (auto id : { "start", "przygotowanie", "nagranie", "miks", "posluchaj", "gotowe" })
            {
                settings.setTourSeen (id);
                autoTourDone.addIfNotAlreadyThere (id);
            }
        }
        else settings.setTutorialStep (saved, false);   // krok zostaje: "Samouczek" zaproponuje wznowienie
        restoreFocus();
        repaint();
    }

    void previewTutorial (const juce::String& mode, const juce::File& fixture)
    {
        auto go = [this] (TutStep s) { beginTutorial (s, true); tutorialSeen = {}; showTutorialStep(); };
        const bool reviewMode = mode == "posluchaj" || mode == "dalej" || mode == "miks"
 || mode == "gotowe" || mode == "koniec";
        if (! reviewMode && inReview) showReview (false);   // podglad z nagraniem otwiera ocene w konstruktorze
        if (mode == "start")         { previewPreparation(); nameInput.setText (PL ("Mój pierwszy odcinek (próba)")); scriptInput.setText (tutorialScript()); go (TutStep::Welcome); }
        else if (mode == "sprzet")   { previewPreparation(); scriptInput.setText (tutorialScript()); go (TutStep::Hardware); }
        else if (mode == "nagraj")   { previewPrompter(); prompter->load (tutorialScript()); go (TutStep::Record); }
        else if (mode == "nagranie") { previewRecording (true); prompter->load (tutorialScript()); prompter->updateTransport(); go (TutStep::Pause); }
        else if (mode == "posluchaj") { previewReview (fixture, true); go (TutStep::Cut); }
        else if (mode == "dalej")    { previewReview (fixture, true); go (TutStep::ToMix); }

        else if (mode == "miks")     { previewReview (fixture); go (TutStep::Style); }
        else if (mode == "gotowe")   { previewReview (fixture, false, true); go (TutStep::Done); }
        else if (mode == "koniec")   { previewReview (fixture, false, true); go (TutStep::Finish); }
        else if (mode == "powitanie") { previewWelcome (fixture.getParentDirectory()); }
    }

    /** --preview-ui witaj: ekran startowy z nagraniami z folderu przykladu. */
    void previewStart (const juce::File& folder)
    {
        showStart (true);
        if (startScreen != nullptr) startScreen->setFolder (folder);
    }
    void previewPrompter() {
        preparation = false;
        recorder.prepareDevice(48000,512,1);
        prompter=std::make_unique<PrompterComponent>(recorder,settings);
        prompter->onClose=[this]{showPrompter(false);};
        prompter->setSpeech(&speech);
        prompter->onStopRequest=[this]{ stopRequested(); };
        prompter->onStartStop=[this]{ startStop(); };
        prompter->onRetake=[this]{ logic.afterCut(); };
        addAndMakeVisible(*prompter);
        prompter->load(PL("Dziś porozmawiamy o tym, co naprawdę warto usłyszeć.\nZatrzymaj się na chwilę. Weź spokojny oddech.\nTo jest Twoje miejsce i Twój głos.\nNie musisz się spieszyć. Dobra opowieść potrzebuje czasu."));
        showPrompter(true);
    }



    void paint (juce::Graphics& g) override
    {
        using I = zs::Ink;
        g.fillAll (I::bg());
        if (inWizard || inReview || inStart) return;
        const bool rec = recorder.isRecording();
        const auto name = recordingName();
        zs::ScreenFrame::paint (g, getLocalBounds(), inPrompter ? juce::String() : name,
            inPrompter ? (correctionMode ? correctionHint() : PL ("Spacja — nagraj / pauza  ·  R — powtórz wers  ·  Esc — zakończ nagranie"))
            : rec ? PL ("Spacja albo Esc — zakończ i oceń") : preparation ? PL("Wybierz mikrofon i przygotuj tekst") : PL ("Nagraj, a potem odsłuchaj nagranie"),
            inPrompter);
        auto side = zs::ScreenFrame::sidebar (getLocalBounds());
        zs::ScreenFrame::paintPanel (g, side);
        if (settingsOpen) { paintHardwareSettings (g); return; }
        if (preparation) { paintPreparation (g); return; }
        if (inPrompter) { paintPrompterSide (g); return; }
        auto main = zs::ScreenFrame::mainArea (getLocalBounds());
        g.setFont (juce::Font (zs::type::tiny, juce::Font::bold)); g.setColour (I::textDim());
        g.drawText (PL ("02 / NAGRANIE"), main.removeFromTop (18), juce::Justification::centredLeft);
        g.setFont (juce::Font (zs::type::title, juce::Font::bold)); g.setColour (I::textNow());
        g.drawText (inPrompter ? PL ("Nagranie z prompterem") : PL ("Nagranie bez promptera"),
                    main.removeFromTop (38), juce::Justification::centredLeft);
        g.setFont (juce::Font (zs::type::body)); g.setColour (I::textNext());
        g.drawText (inPrompter ? PL ("Czytaj spokojnie. Tekst podąża za Twoim głosem.")
                              : PL ("Mów swobodnie. Lampka czuwa nad nagraniem."),
                    main.removeFromTop (24), juce::Justification::centredLeft);
        auto card = homeCard();
        g.setColour (I::panel()); g.fillRoundedRectangle (card.toFloat(), 6.0f);
        g.setColour (I::edge()); g.drawRoundedRectangle (card.toFloat(), 6.0f, 1.0f);
        paintRecording (g, side.reduced (zs::ui::frame::sidePadding, 24));
        if (! rec && ! inPrompter && ! detailsOpen)
        {
            g.setColour (I::textNext()); g.setFont (juce::Font (zs::type::body));
            g.drawText (PL ("Gotowy — kliknij Nagraj."),
                        card.withY (card.getBottom() - 74).withHeight (24), juce::Justification::centred);
        }
    }

    void resized() override
    {
        if (helpPanel != nullptr) helpPanel->setBounds (getLocalBounds());
        if (tourLayer != nullptr) tourLayer->setBounds (getLocalBounds());
        // Pomoc stoi na lewo od Ustawien; tam, gdzie Ustawien nie ma (ekran startowy), przy prawej krawedzi
        helpButton.setBounds (getWidth() - (inStart ? 118 : 296), 14, 96, 36);
        assistToggle.setBounds (helpButton.getX() - 8 - zs::AssistantToggle::width, 14, zs::AssistantToggle::width, zs::AssistantToggle::height);
        // miernik segmentowy tylko na ekranie nagrania z prompterem. Ustawiany na
        // koncu resized(), ale uklady Przygotowania i Ustawien wracaja wczesniej —
        // zostawal z dawnymi granicami i zaslanial "Ekran startowy" / "Sprawdz
        // sprzet" (przeklikanie 25.10, zrzut Adriana)
        segMeter.setVisible (inPrompter && prompter != nullptr && ! inReview && ! inWizard && ! settingsOpen && ! inStart);
        if (wizard) wizard->setBounds (getLocalBounds());
        if (inWizard)
        {
            const bool deviceStep = wizard != nullptr && wizard->isDeviceStep();
            auto area = deviceStep ? wizard->deviceControlsArea().translated (wizard->getX(), wizard->getY()) : juce::Rectangle<int>();
            auto deviceRow = area.removeFromTop (30);
            const int half = juce::jmax (0, (deviceRow.getWidth() - 8) / 2);
            deviceBox.setBounds (deviceRow.removeFromLeft (half)); deviceRow.removeFromLeft (8);
            inputBox.setBounds (deviceRow.removeFromLeft (half));
            auto level = area.removeFromBottom (20);
            meter.setBounds (level.removeFromLeft (juce::jmax (0, level.getWidth() - 82)));
            heardLabel.setBounds (level.removeFromRight (82));
            for (auto* c : { (juce::Component*) &deviceBox, (juce::Component*) &inputBox, (juce::Component*) &meter, (juce::Component*) &heardLabel })
            {
                c->setVisible (deviceStep);
                if (deviceStep) c->toFront (false);
            }
            return;
        }
        if (inReview && review) { review->setBounds (getLocalBounds()); return; }
        if (startScreen != nullptr) startScreen->setBounds (getLocalBounds());
        if (inStart) return;
        const bool rec = recorder.isRecording();
        refreshHomeVisibility();
        settingsButton.setBounds (getWidth() - 196, 14, 174, 36);
        // zakladki krokow w naglowku: miejsce do przyciskow po prawej (1 albo 2)
        flow.setBounds (zs::ScreenFrame::stepsArea (getLocalBounds()));
        if (settingsOpen) { layoutHardwareSettings(); return; }
        if (preparation) { layoutPreparation(); return; }
        // na lewo od "Asystenta" (stal pod nim: zrzut samouczek-nagraj-small)
        preparationButton.setBounds (assistToggle.getX() - 8 - 174, 14, 174, 36);
        auto card = homeCard();
        auto side = zs::ScreenFrame::sidebar (getLocalBounds()).reduced (22, 24);
        side.removeFromTop (114);
        if (inPrompter && prompter)
        {
            prompter->setBounds (card);
            lamp.setBounds (side.removeFromTop (juce::jmin (190, side.getHeight() - (rec ? 178 : 196))));
        }
        else
        {
            prompterButton.setBounds (side.removeFromTop (40)); side.removeFromTop (10);
            otherTextButton.setBounds (side.removeFromTop (32)); side.removeFromTop (22);
            const int d = juce::jlimit (150, 220, card.getHeight() - 110);
            if (rec) lamp.setBounds (card.withSizeKeepingCentre (juce::jmin (card.getWidth() - 40, 340), d + 64));
            else if (! detailsOpen) recButton.setBounds (card.withSizeKeepingCentre (d, d).translated (0, -20));
        }
        auto actions = side.removeFromBottom (inPrompter ? 0 : rec ? 42 : detailsOpen ? 126 : 82);
        if (rec || inPrompter)
        {
            recButton.setBounds (actions.removeFromBottom (rec ? 42 : 104));
            actions.removeFromBottom (8);
            repeatButton.setBounds (actions.removeFromBottom (40));
        }
        else
        {
            openButton.setBounds (actions.removeFromBottom (36)); actions.removeFromBottom (8);
            detailsButton.setBounds (actions.removeFromBottom (36));
            if (detailsOpen) recButton.setBounds (actions.removeFromTop (34));
        }
        side.removeFromTop (inPrompter ? 20 : 28);
        meter.setBounds (side.removeFromTop (20)); side.removeFromTop (12);
        status.setBounds (side.removeFromTop (juce::jmin (78, side.getHeight())));
        hints.setBounds (card.withY (card.getBottom() + 8).withHeight (28)); fitHintsLabel();
        if (detailsOpen)
        {
            auto area = card.reduced (18);
            okButton.setBounds (area.removeFromBottom (34).removeFromRight (206));
            area.removeFromBottom (8); events.setBounds (area);
        }
        segMeter.setVisible (inPrompter && prompter != nullptr);
        if (inPrompter && prompter)
        {
            // jeden zegar, lampka, miernik — przyciski sa w transporcie promptera
            const auto P = prompterSide();
            lamp.setCompact (! P.musicCap.isEmpty() && P.lamp.getHeight() < 200);   // mala lampka tylko, gdy muzyka zabrala miejsce
            lamp.setBounds (P.lamp);
            segMeter.setBounds (P.meter);
            for (auto* c : std::initializer_list<juce::Component*> { &recButton, &repeatButton, &meter, &status, &hints })
                c->setVisible (false);
            for (auto* c : std::initializer_list<juce::Component*> { &lamp, &segMeter, &flow, &settingsButton, &helpButton, &assistToggle })
                c->toFront (false);
        }
    }

    /** Esc na ekranie nagrywania (bez promptera). Prompter ma swoje klawisze
        i wola te same funkcje. */
    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k.getKeyCode() == juce::KeyPress::F1Key) { openHelp (inReview && review != nullptr ? review->flowStepNow() : -1); return true; }
        if (inStart) return false;          // ekran startowy: spacja i Esc nic tu nie nagrywaja
        const auto a = zs::ui::keyAction (k.getKeyCode() == juce::KeyPress::escapeKey,
                                          (char32_t) k.getTextCharacter(),
                                          recorder.isRecording(), inPrompter && prompter != nullptr && prompter->hasText());

        if (a == zs::ui::KeyAction::StopAndReview) { toggleRecord(); return true; }
        // W prompterze spacja w trakcie nagrania to pauza, nie koniec — nawet
        // gdy klawisz trafil tu, a nie do promptera.
        if (a == zs::ui::KeyAction::StartStop && inPrompter && prompter != nullptr && recorder.isRecording())
        { prompter->spacePressed(); return true; }
        if (a == zs::ui::KeyAction::StartStop && startStop()) return true;
        if (a == zs::ui::KeyAction::RepeatLine) { repeatLine(); return true; }
        return false;
    }

    void previewWizard()
    {
        enterWizard();
        recorder.prepareDevice (48000, 512, 1);
        wizard->begin (48000.0);
        wizardStarted = true;
    }

    /** Zrzut ekranu nagrywania przy budowaniu: nagrywa naprawde, ale do
        katalogu tymczasowego i bez urzadzenia — plik jest pusty i znika. */
    void previewRecording (bool withPrompter)
    {
        preparation = false;
        recorder.prepareDevice (48000, 512, 1);

        if (withPrompter) previewPrompter();

        previewFolder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                            .getChildFile ("zs-podglad-nagrania");
        toggleRecord();
        lamp.setRecording (true);
        lamp.setState (0, PL ("Nagrywasz. Mów spokojnie."), false);
        timerCallback();
        // przyciski promptera jak po jego pierwszym tyknieciu (inaczej zrzut
        // pokazywal „Nagraj” w trakcie nagrania)
        if (prompter != nullptr) prompter->updateTransport();
        resized();
    }
    /** --preview-ui prompter-rec: jak po 2 s nagrania — zegar idzie, REC,
        lampka "Nagrywam — zacznij czytać" (bez karty dzwiekowej zegar stal na 00:00). */
    void previewRecordingRunning()
    {
        previewRecording (true);
        if (prompter != nullptr) prompter->previewClock (2.0);
        repaint();
    }
    /** --preview-ui przed-nagraniem / przed-nagraniem-tlo: karta "Przed nagraniem"
        po sprawdzeniu ciszy (zielone albo pomaranczowe). */
    void previewBeforeRecording (bool noisy)
    {
        previewPrompter();
        if (prompter != nullptr) prompter->previewBeforeCard (noisy);
        lamp.setState (0, lampMessage ("Zatrzymane."), true);
    }

    void previewBacking (bool pause)
    {
        previewBackingEnabled = true;
        previewBackingName = PL ("Nocne_swiatla_demo");
        previewBackingDuration = 220.0;
        previewBackingPosition = 72.0;
        if (prompter != nullptr)
        {
            std::vector<float> envelope (22000);
            for (size_t i = 0; i < envelope.size(); ++i)
            {
                const float pulse = 0.18f + 0.52f * std::abs (std::sin ((float) i * 0.071f));
                const float phrase = (i % 4300 < 900 || i % 4300 > 3900) ? 0.28f : 1.0f;
                envelope[i] = pulse * phrase;
            }
            prompter->setBackingEnvelope (std::move (envelope), previewBackingPosition);
        }
        if (pause && prompter != nullptr) prompter->spacePressed();
        lamp.setPaused (prompter != nullptr && prompter->isPausedView());
        resized();
        repaint();
    }

    /** --preview-ui ... prompter-znaczki: znaczki przy wersach i odliczanie po R. */
    void previewMarks() { if (prompter != nullptr) prompter->previewMarks(); }
    void previewAim()   { if (prompter != nullptr) { prompter->previewAimScreen(); lamp.setPaused (prompter->isPausedView()); } }
    void previewLive()  { if (prompter != nullptr) prompter->previewLiveScreen(); }
    /** --preview-ui replace-recording / poprawka-linia (linia przesunieta przed
        poczatek zaznaczenia, jak po kliknieciu fali przed startem poprawki). */
    void previewReplacementRecording (bool moved = false)
    {
        previewPrompter();
        std::vector<float> audio ((size_t) (18.0 * 48000.0));
        uint32_t seed = 0x51a7u;
        for (size_t i = 0; i < audio.size(); ++i)
        {
            seed = seed * 1664525u + 1013904223u;
            const float noise = (float) ((int) (seed >> 9) - (1 << 22)) / (float) (1 << 22);
            const double phase = std::fmod ((double) i / 48000.0, 2.7);
            const float env = (phase < 1.7 ? 0.16f : 0.025f) * (0.55f + 0.45f * (float) std::sin ((double) i * 0.00017));
            audio[i] = noise * env;
        }
        // jak beginReplacement(): tryb poprawki tez w MainComponent (stopka, Esc,
        // bez "← Przygotowanie") — wczesniej zrzut mial stopke zwyklego nagrania
        correctionMode = true; correctionWaitingStart = false;
        prompter->configureReplacement (std::move (audio), 48000.0, 8.0, 11.0, 4);
        if (moved) prompter->previewReplacementLine (5.45);
        lamp.setState (0, lampMessage ("Zatrzymane."), true);
        resized(); repaint();
    }

    void previewReplacementSelection (const juce::File& wav)
    {
        if (! wav.existsAsFile()) return;
        openReview (wav, true, true);
        if (review != nullptr) review->previewReplacementSelection();
    }
    void previewReplacementAfter (const juce::File& wav)
    {
        if (! wav.existsAsFile()) return;
        openReview (wav, true, true);
        if (review != nullptr)
        { review->previewReplacementSelection(); review->showReplacementSeams (8.0, 11.0); }
    }

    void previewCuts(const juce::File& wav) {
        if(!wav.existsAsFile()) return;
        // Wylacznie kopia podgladu; nie dopisujemy przykladow do pliku czlowieka.
        auto dir=juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("zs-preview-ciecia");
        dir.createDirectory(); auto copy=dir.getChildFile("przyklad.wav"); wav.copyFileTo(copy);
        std::vector<tw::CutProposal> list(3);
        list[0].from=1; list[0].to=2; list[0].sure=true; list[0].state=tw::CutProposal::State::Accepted;
        list[1].from=3; list[1].to=4; list[1].sure=true; list[1].state=tw::CutProposal::State::Accepted;
        list[2].from=5; list[2].to=6; list[2].why="Nie rozpoznano początku powtórzonego wersu.";
        zs::writeCutList(copy,list); previewReview(copy, true);
    }
    void previewChain (const juce::File& wav)
    {
        if (wav.existsAsFile()) { openReview (wav, true, true); if (review) review->previewChain(); }
    }
    /** final: "Posluchaj calosci" (miks calosci od razu); done: po zapisie. */
    void previewReview (const juce::File& wav, bool final = false, bool done = false)
    {
        if (wav.existsAsFile()) { openReview (wav, true, true); if (review) { if (done) review->previewDone(); else if (final) review->previewFinal(); else review->previewMix(); } }

    }
    /** --preview-ui posluchaj-znaczniki / posluchaj-po-cieciu. */
    void previewFinalExtra (const juce::File& wav, bool doubts)
    {
        if (! wav.existsAsFile()) return;
        openReview (wav, true, true);
        if (review != nullptr) { if (doubts) review->previewDoubts(); else review->previewAfterCut(); }
    }

private:
    juce::String recordingName() const
    {
        return nameInput.getText().trim().isEmpty() ? PL("Nowy odcinek") : nameInput.getText().trim();
    }

    juce::Rectangle<int> homeCard() const
    {
        auto r = zs::ScreenFrame::mainArea (getLocalBounds());
        // z prompterem tytul i wiersz podpowiedzi zabieraly ~130 px tekstowi
        // (przeglad ekranu nagrania 24.10) — klawisze stoja w stopce
        if (inPrompter) return r;
        r.removeFromTop (98);
        r.removeFromBottom (36);
        return r;
    }

    juce::Rectangle<int> settingsBox() const
    {
        return zs::ScreenFrame::sidebar (getLocalBounds());
    }

    /** Prawy panel w nagraniu z prompterem (przeglad 24.10): jeden zegar w
        okienku ze stanem, lampka, miernik segmentowy, postep w tekscie. */
    struct PrompterSide { juce::Rectangle<int> nameCap, name, clockCap, clock, limit,
        musicCap, musicName, musicPosition, musicBar, lamp, meterCap, meter, textCap, text, bar; };
    PrompterSide prompterSide() const
    {
        PrompterSide L;
        auto s = zs::ScreenFrame::sidebar (getLocalBounds()).reduced (22, 22);
        // niski panel (okno 960x640): ciasniej, zeby lampka nie zapadla sie do kropki
        const bool tight = s.getHeight() < 480;
        const int gapS = tight ? 6 : 12;
        L.nameCap = s.removeFromTop (18);
        L.name = s.removeFromTop (26);     s.removeFromTop (gapS);
        L.clockCap = s.removeFromTop (18); s.removeFromTop (6);
        L.clock = s.removeFromTop (tight ? 48 : 64); s.removeFromTop (4);
        L.limit = s.removeFromTop (18);    s.removeFromTop (4);
        if (previewBackingEnabled || recorder.hasBacking())
        {
            L.musicCap = s.removeFromTop (16); s.removeFromTop (3);
            L.musicName = s.removeFromTop (20); s.removeFromTop (2);
            L.musicPosition = s.removeFromTop (18); s.removeFromTop (4);
            L.musicBar = s.removeFromTop (4); s.removeFromTop (tight ? 6 : 10);
        }
        L.bar = s.removeFromBottom (6);    s.removeFromBottom (6);
        L.text = s.removeFromBottom (20);
        L.textCap = s.removeFromBottom (18); s.removeFromBottom (tight ? 8 : 18);
        L.meter = s.removeFromBottom (SegMeter::height); s.removeFromBottom (6);
        L.meterCap = s.removeFromBottom (18); s.removeFromBottom (gapS);
        L.lamp = s;
        return L;
    }

    void paintPrompterSide (juce::Graphics& g)
    {
        using I = zs::Ink;
        const auto L = prompterSide();
        const auto caption = [&] (const juce::String& t, juce::Rectangle<int> r)
        {
            g.setColour (I::textDim()); g.setFont (juce::Font (zs::type::tiny, juce::Font::bold));
            g.drawText (t, r, juce::Justification::centredLeft);
        };
        const bool rec = recorder.isRecording();
        const bool paused = rec && prompter != nullptr && prompter->isPausedView();
        const bool cue = paused && prompter->isResuming();
        const double t = rec && prompter != nullptr ? prompter->clockSeconds() : 0.0;
        const bool nearLimit = rec && zs::ui::session::phase (t) != zs::ui::session::Phase::Ok;

        // nazwa nagrania w panelu, nie w stopce (Adrian 25.10)
        caption (PL ("NAGRANIE"), L.nameCap);
        g.setColour (I::textNow()); g.setFont (juce::Font (zs::type::heading, juce::Font::bold));
        g.drawText (recordingName(), L.name, juce::Justification::centredLeft, true);

        caption (PL ("CZAS NAGRANIA"), L.clockCap);
        // okienko z liczba (spec. E); na pauzie pomaranczowe (aneks pkt 7)
        const auto box = L.clock.toFloat();
        if (paused)
        {
            g.setColour (juce::Colour (0xff21190f)); g.fillRoundedRectangle (box, 6.0f);
            g.setColour (juce::Colour (0xff95691e)); g.drawRoundedRectangle (box.reduced (0.5f), 6.0f, 1.0f);
        }
        else zs::Depth::well (g, box, 6.0f);
        auto in = L.clock.reduced (16, 0);
        const juce::String tag = cue ? PL ("ROZBIEG") : paused ? PL ("PAUZA") : rec ? PL ("REC") : PL ("GOTOWY");
        const juce::Font tagFont (zs::type::tiny, juce::Font::bold);
        const auto tagArea = in.removeFromRight (tagFont.getStringWidth (tag) + 4);
        if (rec && ! paused)
        {
            g.setColour (I::red());
            g.fillEllipse (tagArea.toFloat().withSizeKeepingCentre (8.0f, 8.0f).translated (-12.0f - tagFont.getStringWidth (tag) / 2.0f, 0.0f));
        }
        g.setColour (paused ? I::yellow() : rec ? I::red() : I::textDim());
        g.setFont (tagFont);
        g.drawText (tag, tagArea, juce::Justification::centredRight);
        g.setColour (paused || nearLimit ? I::yellow() : rec ? I::textNow() : I::textNext());
        g.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 32.0f, juce::Font::bold));
        g.drawText (pl::hhmmss (t), in, juce::Justification::centredLeft);
        if (nearLimit)
        {
            g.setColour (I::yellow()); g.setFont (juce::Font (zs::type::small));
            g.drawText (PL ("Zostało ") + juce::String (zs::ui::session::minutesLeft (t)) + PL (" min do końca nagrania"),
                        L.limit, juce::Justification::centredLeft, true);
        }

        if (! L.musicCap.isEmpty())
        {
            caption (PL ("MUZYKA"), L.musicCap);
            const auto title = previewBackingEnabled ? previewBackingName : backingFile.getFileNameWithoutExtension();
            g.setColour (I::textNow()); g.setFont (juce::Font (zs::type::small, juce::Font::bold));
            g.drawFittedText (title, L.musicName, juce::Justification::centredLeft, 1);
            const double duration = previewBackingEnabled ? previewBackingDuration : recorder.backingSeconds();
            const double rate = recorder.currentSampleRate();
            const double samplePosition = previewBackingEnabled ? previewBackingPosition
                : rate > 0.0 ? (double) recorder.backingIndexNow() / rate : 0.0;
            const double position = juce::jlimit (0.0, duration, samplePosition);
            const bool ended = duration > 0.0 && samplePosition >= duration;
            const juce::String value = ended ? PL ("muzyka się skończyła")
                : pl::hhmmss (position) + PL (" / ") + pl::hhmmss (duration);
            g.setColour (paused ? I::yellow() : I::textNext());
            g.setFont (juce::Font (zs::type::small));
            g.drawFittedText (value, L.musicPosition, juce::Justification::centredLeft, 1);
            g.setColour (I::edge()); g.fillRoundedRectangle (L.musicBar.toFloat(), 2.0f);
            g.setColour (paused ? I::yellow() : I::accent());
            g.fillRoundedRectangle (L.musicBar.toFloat().withWidth (L.musicBar.getWidth() * (float) (duration > 0.0 ? position / duration : 0.0)), 2.0f);
        }

        caption (PL ("POZIOM"), L.meterCap);

        caption (PL ("TEKST"), L.textCap);
        const int n = prompter != nullptr ? prompter->lineTotal() : 0;
        const int k = prompter != nullptr ? prompter->lineNow() + 1 : 0;
        g.setColour (I::textNext()); g.setFont (juce::Font (zs::type::small));
        g.drawText (n > 0 ? PL ("wers ") + juce::String (k) + PL (" z ") + juce::String (n) : PL ("bez tekstu"),
                    L.text, juce::Justification::centredLeft);
        g.setColour (juce::Colour (0xff263242));
        g.fillRoundedRectangle (L.bar.toFloat(), 3.0f);
        if (n > 0)
        {
            g.setColour (I::accent());
            g.fillRoundedRectangle (L.bar.toFloat().withWidth (L.bar.getWidth() * (float) k / (float) n), 3.0f);
        }
    }

    void paintRecording (juce::Graphics& g, juce::Rectangle<int> side)
    {
        using I = zs::Ink;
        g.setColour (I::textDim()); g.setFont (juce::Font (zs::type::tiny, juce::Font::bold));
        g.drawText (PL ("CZAS NAGRANIA"), side.removeFromTop (18), juce::Justification::centredLeft);
        const double t = recorder.isRecording() ? recorder.recordedSeconds() : 0.0;
        const bool nearLimit = recorder.isRecording()
                            && zs::ui::session::phase (t) != zs::ui::session::Phase::Ok;
        g.setColour (nearLimit ? I::yellow() : I::textNow()); g.setFont (juce::Font (46.0f, juce::Font::bold));
        g.drawText (pl::hhmmss (t), side.removeFromTop (60), juce::Justification::centredLeft);
        g.setColour (nearLimit ? I::yellow() : I::textNext()); g.setFont (juce::Font (zs::type::small));
        g.drawFittedText (nearLimit ? PL ("Zostało ") + juce::String (zs::ui::session::minutesLeft (t))
                                        + PL (" min — w 60. minucie nagrywanie zatrzyma się samo.")
                        : recorder.isRecording() ? PL ("Nagrywanie trwa. Patrz na lampkę.") : PL ("Twoje miejsce i Twój głos."),
                          side.removeFromTop (24), juce::Justification::centredLeft, 1, 0.8f);
        if (! inPrompter)
        {
            if (recorder.isRecording())
            {
                g.drawFittedText (PL ("Mów w swoim tempie.\nPo zatrzymaniu program oceni\nnagranie i dobierze miks."),
                                  side.withHeight (110).reduced (0, 18), juce::Justification::topLeft, 3);
            }
            side.removeFromTop (116);
            g.setColour (I::edge()); g.drawHorizontalLine (side.getY(), (float) side.getX(), (float) side.getRight());
            side.removeFromTop (8);
            g.setColour (I::textNext());
            g.drawText (PL ("SYGNAŁ MIKROFONU"), side.removeFromTop (20), juce::Justification::centredLeft);
        }
    }

    void refreshHomeVisibility() {
        const bool rec=recorder.isRecording();
        const bool home=!inWizard && !inReview && !inPrompter;
        const bool idleHome=home && !rec;
        helpButton.setVisible(!inWizard && !inReview);
        assistToggle.setVisible(!inWizard && !inReview);
        assistOption.setVisible(idleHome && settingsOpen);
        helpButton.setEnabled(!rec);
        helpButton.setTooltip (rec ? PL("Pomoc będzie dostępna po zakończeniu nagrania") : PL("Jak to działa, skróty klawiszy i co robić, gdy coś nie działa (F1)"));
        settingsButton.setVisible(!inWizard && !inReview && !inStart);
        settingsButton.setEnabled(!inWizard && !inStart && !rec);
        detailsButton.setVisible(idleHome && !settingsOpen);openButton.setVisible(idleHome && !settingsOpen);
        settingsButton.setButtonText(settingsOpen?PL("Zamknij ustawienia"):PL("Ustawienia"));
        settingsButton.setTooltip (rec ? PL("Ustawienia będą dostępne po zakończeniu nagrania") : juce::String());
        detailsButton.setButtonText(detailsOpen?PL("Ukryj uwagi"):PL("Pokaż uwagi"));
        selector->setVisible(idleHome && settingsOpen);
        folderButton.setVisible(idleHome && settingsOpen);checkButton.setVisible(idleHome && settingsOpen);
        authorInput.setVisible(idleHome && settingsOpen);
        events.setVisible(idleHome && detailsOpen && !settingsOpen);okButton.setVisible(idleHome && detailsOpen && !settingsOpen);
        prompterButton.setVisible(idleHome && !preparation && !settingsOpen);
        otherTextButton.setVisible(idleHome && !settingsOpen && settings.lastScript().existsAsFile());
        flow.setVisible(!inWizard && !inReview);
        flow.setCurrent (inStart ? 0 : preparation || settingsOpen ? 1 : 2);
        const bool prepare = idleHome && preparation;
        nameInput.setVisible(false);
        scriptInput.setVisible(prepare && startWithPrompter && scriptEditorOpen && !settingsOpen);
        musicButton.setVisible(prepare && startWithMusic && !settingsOpen);
        editScriptButton.setVisible(prepare && startWithPrompter && !settingsOpen);
        prepareButton.setVisible(prepare && !settingsOpen);
        // w poprawce jedno wyjscie: "Anuluj poprawkę" w prompterze (audyt 29.11)
        preparationButton.setVisible(!preparation && !rec && !inWizard && !inReview && !correctionMode);
        for (auto* c : { (juce::Component*) &deviceBox, (juce::Component*) &inputBox, (juce::Component*) &heardLabel })
            c->setVisible(false);
        if (prepare) {
            prompterButton.setVisible(false); otherTextButton.setVisible(false);
            checkButton.setVisible(!settingsOpen); folderButton.setVisible(settingsOpen);
            authorInput.setVisible(settingsOpen);
            detailsButton.setVisible(false); openButton.setVisible(false);
        }
        lamp.setVisible(!inWizard && !inReview && (rec || inPrompter));
        // w Przygotowaniu miernika nie ma (wybor wejscia jest w kreatorze); zostawal
        // z granicami z kreatora i zaslanial "Ekran startowy" (przeklikanie 25.10)
        meter.setVisible(!inWizard && !inReview && !settingsOpen && !prepare);
        status.setVisible(!inWizard && !inReview && !settingsOpen);
        zs::Look::setKind(recButton, rec || detailsOpen ? zs::ui::ButtonKind::Primary : zs::ui::ButtonKind::Record);

        const bool hasScript = inPrompter && prompter != nullptr && prompter->hasText();
        if (!preparation) updatePrompterButton();
        if (prompter != nullptr) prompter->refreshControls();
        // W prompterze jeden zestaw sterowania: transport pod tekstem (Nagraj,
        // Pauza, Odtworz, Zakoncz) i klawisze. Boczne Nagraj / Powtorz wers /
        // Zatrzymaj i ocen dublowaly go i zacieraly stan (audyt 14.10).
        recButton.setVisible(!inWizard && !inReview && !preparation && !settingsOpen && !inPrompter);
        repeatButton.setVisible(false);
        hints.setVisible((inPrompter || rec) && !inWizard && !inReview);
        // Poprawka fragmentu ma wlasne klawisze (QA W1): spacja konczy, a z
        // podkladem poprawka konczy sie sama po dlugosci fragmentu.
        hintsFull = correctionMode ? correctionHint() : PL(zs::ui::hintLine(rec, hasScript).c_str());
        fitHintsLabel();
        hints.setJustificationType(inPrompter ? juce::Justification::centred : juce::Justification::centredLeft);
    }

    void layoutHardwareSettings()
    {
        // JUCE oddaje tylko 60% szerokosci listom i rezerwuje miejsce na Test.
        // W panelu 260 px nie zostawalo miejsca nawet na "Brak urzadzenia".
        auto main = zs::ScreenFrame::mainArea (getLocalBounds());
        main.removeFromTop (zs::ScreenFrame::headHeight (getLocalBounds(), hardwareSubtitle()) + 8);
        assistOption.setBounds (main.removeFromBottom (30).removeFromLeft (420));   // pod listami urzadzen
        main.removeFromBottom (8);
        // podpowiedz pod listami: co znaczy pasek przy mikrofonie (audyt 29.11, Marta: "szary pasek bez opisu")
        settingsHintArea = main.removeFromBottom (juce::jmin (getHeight() < 720 ? 96 : 120, main.getHeight() / 3)).reduced (0, 4);
        selector->setBounds (main);
        auto side = settingsBox().reduced (22, 24);
        folderButton.setBounds (side.removeFromBottom (36)); side.removeFromBottom (8);
        checkButton.setBounds (side.removeFromBottom (38));
        // pod mikrofonem i sluchawkami (2 x 108 px): wzorzec brzmienia (24 + 48)
        side = settingsBox().reduced (22, 24);
        side.removeFromTop (2 * settingsDeviceRow() + 24 + 48 + 4);
        forgetProfileButton.setBounds (side.removeFromTop (34).removeFromLeft (180));
        // autor odcinkow (tag ID3): pod wzorcem brzmienia, etykieta 24 px + pole
        side.removeFromTop (settingsAuthorGap());
        side.removeFromTop (24);
        authorInput.setBounds (side.removeFromTop (34));
    }
    int settingsAuthorGap() const { return 10; }
    juce::Rectangle<int> settingsHintArea;   ///< podpowiedz o pasku poziomu (Ustawienia)
    static juce::String settingsHint()
    {
        return PL("Pasek obok mikrofonu pokazuje poziom dźwięku. Powiedz coś: pasek powinien się ruszać, a przy zwykłym mówieniu "
                  "sięgać mniej więcej połowy. Stoi w miejscu? Wybierz inny mikrofon albo kliknij „Sprawdź sprzęt”.\n"
                  "„Test” przy słuchawkach zagra krótki dźwięk. Zmiany zapisują się od razu.");
    }
    /** Wiersz urzadzenia w panelu Ustawien: w niskim oknie (960x640) nazwa w 2 liniach, zeby zmiescilo sie pole autora. */
    int settingsDeviceRow() const { return getHeight() < 720 ? 80 : 108; }

    void paintHardwareSettings (juce::Graphics& g)
    {
        zs::ScreenFrame::paintHead (g, getLocalBounds(), PL("01 / PRZYGOTOWANIE"), PL("Ustawienia"), hardwareSubtitle());
        auto side = settingsBox().reduced (22, 24);
        juce::AudioDeviceManager::AudioDeviceSetup setup;
        deviceManager.getAudioDeviceSetup (setup);
        auto device = [&] (const juce::String& label, const juce::String& name) {
            g.setColour (zs::Ink::textDim()); g.setFont (juce::Font (zs::type::small));
            g.drawText (label, side.removeFromTop (24), juce::Justification::centredLeft);
            g.setColour (zs::Ink::textNow()); g.setFont (juce::Font (zs::type::body));
            const bool tight = getHeight() < 720;
            g.drawFittedText (name.isEmpty() ? PL("Brak urządzenia") : name, side.removeFromTop (tight ? 44 : 72), juce::Justification::topLeft, tight ? 2 : 3);
            side.removeFromTop (12);
        };
        device (PL("MIKROFON"), setup.inputDeviceName);
        device (PL("SŁUCHAWKI"), setup.outputDeviceName);

        // wzorzec brzmienia (ReviewComponent: "Zapamietaj to brzmienie")
        const auto profile = mix::VoiceProfile::fromText (settings.voiceProfile().toStdString());
        g.setColour (zs::Ink::textDim()); g.setFont (juce::Font (zs::type::small));
        g.drawText (PL("WZORZEC BRZMIENIA"), side.removeFromTop (24), juce::Justification::centredLeft);
        zs::ScreenFrame::wrapped (g, profile.valid() ? juce::String::fromUTF8 (profile.label.c_str())
                                                     : PL("Brak. Ustawisz go po zapisaniu miksu, na ekranie Gotowe."),
                                  side.removeFromTop (48), juce::Font (profile.valid() ? zs::type::body : zs::type::small),
                                  profile.valid() ? zs::Ink::textNow() : zs::Ink::textNext());
        // pole autora siedzi pod przyciskiem "Usun wzorzec" (layoutHardwareSettings)
        side.removeFromTop (34 + settingsAuthorGap());
        g.setColour (zs::Ink::textDim()); g.setFont (juce::Font (zs::type::small));
        g.drawText (PL("AUTOR ODCINKÓW (TAG MP3)"), side.removeFromTop (24), juce::Justification::centredLeft);
        if (! settingsHintArea.isEmpty())
        {
            g.setColour (zs::Ink::panel()); g.fillRoundedRectangle (settingsHintArea.toFloat(), 8.0f);
            zs::ScreenFrame::wrapped (g, settingsHint(), settingsHintArea.reduced (16, 12), juce::Font (zs::type::small), zs::Ink::textNext());
        }
    }

    static juce::String hardwareSubtitle() { return PL("Urządzenia, słuchawki, wzorzec brzmienia i folder nagrań."); }
    juce::String preparationSubtitle() const
    {
        if (startWithMusic && startWithPrompter)
            return PL ("Dodaj podkład i tekst do promptera. Nazwa odcinka jest już ustawiona.");
        if (startWithMusic)
            return PL ("Dodaj podkład muzyczny. Nazwa odcinka jest już ustawiona.");
        if (startWithPrompter)
            return PL ("Dodaj tekst do promptera lub wklej go samodzielnie.");
        return PL ("Wszystko gotowe. Możesz jeszcze sprawdzić mikrofon przed nagraniem.");
    }

    void paintPreparation (juce::Graphics& g)
    {
        using I = zs::Ink;
        auto main = zs::ScreenFrame::paintHead (g, getLocalBounds(), PL("01 / PRZYGOTOWANIE"),
                                               PL("Przygotowanie nagrania"), preparationSubtitle());
        main.removeFromTop (12);
        auto card = [] (juce::Graphics& gg, juce::Rectangle<int> r) {
            gg.setColour (I::panel()); gg.fillRoundedRectangle (r.toFloat(), 8.0f);
            gg.setColour (I::edge()); gg.drawRoundedRectangle (r.toFloat().reduced (0.5f), 8.0f, 1.0f);
        };
        auto label = [&g] (const juce::String& s, juce::Rectangle<int> r) {
            g.setColour (I::textDim()); g.setFont (juce::Font (zs::type::tiny, juce::Font::bold));
            g.drawText (s, r, juce::Justification::centredLeft);
        };
        auto body = [&g] (const juce::String& s, juce::Rectangle<int> r, bool strong = false) {
            g.setColour (strong ? I::textNow() : I::textNext()); g.setFont (juce::Font (strong ? zs::type::heading : zs::type::body));
            g.drawFittedText (s, r, juce::Justification::centredLeft, 2);
        };

        auto summary = main.removeFromTop (62);
        card (g, summary);
        auto si = summary.reduced (16, 8);
        label (PL ("ODCINEK"), si.removeFromTop (16));
        body (recordingName(), si, true);
        main.removeFromTop (10);

        if (startWithMusic)
        {
            auto row = main.removeFromTop (84);
            card (g, row);
            auto ri = row.reduced (16, 10);
            label (PL ("PODKŁAD MUZYCZNY"), ri.removeFromTop (16));
            auto fileText = backingFile.existsAsFile() ? backingFile.getFileName()
                                                       : PL ("Nie dodano pliku. Obsługiwane: MP3, WAV, FLAC, AIFF, OGG.");
            ri.removeFromRight (musicButton.getWidth() + 12);
            body (fileText, ri, backingFile.existsAsFile());
            main.removeFromTop (10);
        }

        if (startWithPrompter)
        {
            auto row = main.removeFromTop (88);
            card (g, row);
            auto ri = row.reduced (16, 10);
            label (PL ("TEKST DO PROMPTERA"), ri.removeFromTop (16));
            auto content = scriptInput.getText().trim();
            const auto scriptState = content.isEmpty() ? PL ("Nie dodano tekstu — możesz czytać swobodnie.")
                : PL ("Tekst gotowy · ") + juce::String (content.length()) + PL (" znaków");
            ri.removeFromRight (332);
            body (scriptState, ri.removeFromBottom (26));
            main.removeFromTop (10);
        }
        else
        {
            auto row = main.removeFromTop (56);
            card (g, row);
            body (PL ("Nagrywanie bez promptera — tekst nie jest potrzebny."), row.reduced (16, 8));
            main.removeFromTop (10);
        }

        if (scriptEditorOpen && startWithPrompter)
        {
            auto edit = main.reduced (0, 0);
            card (g, edit);
        }

        if (! settingsOpen)
        {
            auto side = settingsBox().reduced (22, 24);
            label (PL ("PRZED NAGRANIEM"), side.removeFromTop (22));
            side.removeFromTop (8);
            auto* device = deviceManager.getCurrentAudioDevice();
            const auto name = device != nullptr ? inputDeviceName() : PL ("Mikrofon nie wybrany");
            body (name, side.removeFromTop (48), true);
            const auto freshness = hardwareCheckedThisSession ? PL ("Sprawdzone dziś")
                : settings.hardwareChecked() ? PL ("Sprawdzone wcześniej") : PL ("Test jeszcze nie wykonany");
            body (freshness, side.removeFromTop (42));
            side.removeFromTop (12);
            g.setColour (I::edge()); g.drawHorizontalLine (side.getY(), (float) side.getX(), (float) side.getRight());
            side.removeFromTop (12);
            body (startWithMusic ? PL ("Podkład: do słuchawek") : PL ("Tryb: sam głos"), side.removeFromTop (42));
        }
    }

    void layoutPreparation()
    {
        auto main = zs::ScreenFrame::mainArea (getLocalBounds());
        main.removeFromTop (zs::ScreenFrame::headHeight (getLocalBounds(), preparationSubtitle()) + 8 + 12);
        main.removeFromTop (62); main.removeFromTop (10);
        if (startWithMusic)
        {
            auto row = main.removeFromTop (84);
            musicButton.setButtonText (backingFile.existsAsFile() ? PL ("Zmień muzykę") : PL ("Dodaj muzykę"));
            musicButton.setBounds (row.removeFromRight (156).withSizeKeepingCentre (140, 36));
            main.removeFromTop (10);
        }
        if (startWithPrompter)
        {
            auto row = main.removeFromTop (88);
            auto actions = row.reduced (16, 10).removeFromBottom (32);
            editScriptButton.setBounds (actions.removeFromRight (168)); actions.removeFromRight (8);
            prompterButton.setButtonText (PL ("Wczytaj plik TXT"));
            prompterButton.setBounds (actions.removeFromRight (156));
            main.removeFromTop (10);
        }
        else { main.removeFromTop (56); main.removeFromTop (10); }
        if (scriptEditorOpen && startWithPrompter)
        {
            auto editor = main.reduced (0, 0).reduced (12, 12);
            scriptInput.setBounds (editor);
        }
        else scriptInput.setBounds ({ });

        auto side = settingsBox().reduced(22,24);
        auto bottom = side.removeFromBottom (92);
        prepareButton.setBounds(bottom.removeFromBottom(42)); bottom.removeFromBottom(8);
        checkButton.setBounds (bottom.removeFromBottom (38));
        zs::Look::setKind (prepareButton, zs::ui::ButtonKind::Primary);
        zs::Look::setKind (checkButton, zs::ui::ButtonKind::Secondary);
        checkButton.setButtonText (PL ("Sprawdź sprzęt"));
        prompterButton.setVisible (startWithPrompter && ! settingsOpen);
        editScriptButton.setVisible (startWithPrompter && ! settingsOpen);
        scriptInput.setVisible (startWithPrompter && scriptEditorOpen && ! settingsOpen);
        musicButton.setVisible (startWithMusic && ! settingsOpen);
        folderButton.setVisible(false);
        status.setVisible(false);
    }

    //==========================================================================
    // ---- karta i wejscie z mikrofonem (zasady: InputChoice.h) ------------------

    /** Zmiana karty — z naszych list albo z okna "Mikrofon i sprzet". */
    void changeListenerCallback (juce::ChangeBroadcaster*) override
    {
        refreshInputBoxes();
        saveAudioState();
        if (settingsOpen) repaint();
    }

    void saveAudioState()
    {
        if (noDevice) return;
        if (auto x = deviceManager.createStateXml())
            settings.setAudioState (x->toString());
    }

    /** Listy odtwarzane z tego, co karta ma teraz wlaczone. Bez onChange:
        samo odswiezenie listy nie moze przestawiac karty. */
    void refreshInputBoxes()
    {
        deviceBox.clear (juce::dontSendNotification);
        inputBox.clear (juce::dontSendNotification);
        deviceBox.setTextWhenNothingSelected (PL ("Brak urządzenia"));
        inputBox.setTextWhenNothingSelected (PL ("Brak wejść"));

        auto* type = noDevice ? nullptr : deviceManager.getCurrentDeviceTypeObject();
        auto* device = noDevice ? nullptr : deviceManager.getCurrentAudioDevice();
        deviceBox.setEnabled (type != nullptr);
        inputBox.setEnabled (device != nullptr);
        if (type == nullptr) return;

        const auto names = type->getDeviceNames (true);
        deviceBox.addItemList (names, 1);
        deviceBox.setTextWhenNothingSelected (PL ("Wybierz kartę"));
        deviceBox.setSelectedItemIndex (names.indexOf (deviceManager.getAudioDeviceSetup().inputDeviceName),
                                        juce::dontSendNotification);
        if (device == nullptr) return;

        std::vector<std::string> driver;
        for (const auto& n : device->getInputChannelNames()) driver.push_back (n.toStdString());

        const auto items = zs::input::labels (driver);
        for (size_t i = 0; i < items.size(); ++i)
            inputBox.addItem (juce::String::fromUTF8 (items[i].c_str()), (int) i + 1);

        const auto mask = (uint64_t) device->getActiveInputChannels().toInt64();
        inputBox.setSelectedId (zs::input::choiceFromMask (mask) + 1, juce::dontSendNotification);
        inputBox.setEnabled (driver.size() > 1);
    }

    void chooseDevice()
    {
        auto setup = deviceManager.getAudioDeviceSetup();
        setup.inputDeviceName = deviceBox.getText();
        setup.useDefaultInputChannels = true;       // inna karta: znow automatycznie
        applySetup (setup);
    }

    void chooseInput()
    {
        auto* device = deviceManager.getCurrentAudioDevice();
        if (device == nullptr) return;

        const int n = device->getInputChannelNames().size();
        const auto mask = zs::input::channelMask (inputBox.getSelectedId() - 1, n);

        auto setup = deviceManager.getAudioDeviceSetup();
        setup.useDefaultInputChannels = false;
        setup.inputChannels.clear();
        for (int b = 0; b < n && b < zs::input::maxChannels; ++b)
            if (mask & (uint64_t (1) << b)) setup.inputChannels.setBit (b);

        applySetup (setup);
    }

    void applySetup (const juce::AudioDeviceManager::AudioDeviceSetup& setup)
    {
        // W trakcie nagrania karta sie nie zmienia — plik mialby dwa zrodla.
        if (noDevice || recorder.isRecording()) { refreshInputBoxes(); return; }

        const auto err = deviceManager.setAudioDeviceSetup (setup, true);
        if (err.isNotEmpty())
            append (PL ("Nie mogę przełączyć karty: ") + err);

        refreshInputBoxes();
        saveAudioState();
    }

    /** "slysze wejscie 2" — zeby bylo widac, gdzie jest mikrofon, zanim
        czlowiek wybierze wejscie recznie. Prog ok. -50 dBFS: cos wiecej niz
        szum wejscia. */
    void updateHeard (float level)
    {
        juce::String s;
        auto colour = zs::Ink::accent();
        const auto now = juce::Time::getMillisecondCounter();

        if (auto* d = deviceManager.getCurrentAudioDevice())
        {
            if (level > 0.003f)
            {
                quietSinceMs = 0;
                const auto mask = (uint64_t) d->getActiveInputChannels().toInt64();
                const int n = zs::input::physicalInput (mask, recorder.analysisCh());
                if (n > 0) s = PL ("słyszę wejście ") + juce::String (n);
            }
            // 24.10: SSL2 z pokretlem GAIN na zerze dawal same szumy (-84 dBFS),
            // a nagrania wychodzily ciche. Po kilku sekundach ciszy podpowiedz.
            else
            {
                if (quietSinceMs == 0) quietSinceMs = now;
                if (now - quietSinceMs > quietHintMs) { s = PL ("cisza — podkręć GAIN?"); colour = zs::Ink::yellow(); }
            }
        }

        if (heardLabel.getText() != s) heardLabel.setText (s, juce::dontSendNotification);
        heardLabel.setColour (juce::Label::textColourId, colour);
    }

    void repeatLine()
    {
        if (prompter != nullptr && inPrompter && recorder.isRecording())
            prompter->repeatLine();
    }

    /** Spacja: start i stop — tylko tam, gdzie widac przycisk Nagraj (ekran
        nagrywania), zeby spacja w polu tekstu czy w ustawieniach nie startowala
        nagrania. */
    bool startStop()
    {
        // start tylko z ekranu nagrywania: przycisk Nagraj albo prompter (tam
        // Nagraj jest w transporcie pod tekstem)
        const bool onRecordScreen = recButton.isShowing() || (inPrompter && ! inReview && ! inWizard && ! preparation && ! settingsOpen);
        if (! recorder.isRecording() && ! onRecordScreen) return false;
        if (! recorder.isRecording() && ! correctionMode && ! recButton.isEnabled()) return false;
        toggleRecord();
        return true;
    }

    void toggleRecord()
    {
        if (correctionMode)
        {
            // z podkladem poprawka ma stala dlugosc i konczy sie sama
            // (timerCallback); spacja jej nie urywa — podpowiedz mowi to samo
            if (recorder.isRecording()) { if (! correctionFixedLength) finishReplacement(); }
            else startReplacement();
            return;
        }
        if (recorder.isRecording())
        {
            const auto justRecorded = recorder.currentFile();
            recorder.stop();
            finishStoppedTake (justRecorded);
            return;
        }

        preparation = false;
        startRecording();
    }

    /** Zdanie pod lampka. Przed startem LampLogic mowi "Zatrzymane." — przy
        00:00, gdy nic sie jeszcze nie nagralo, to falszywy stan (audyt 29.11).
        W pierwszych sekundach nagrania: "Nagrywam", a nie "Sprawdzam wejście",
        zgodnie z REC przy zegarze i plakietka "ZACZNIJ CZYTAĆ". */
    juce::String lampMessage (const char* raw) const
    {
        const juce::String m (raw);
        if (! recorder.isRecording())
            return correctionMode ? PL ("Gotowy — kliknij „Nagraj poprawkę”.") : PL ("Gotowy — kliknij Nagraj.");
        if (m.startsWith ("Sprawdzam wej"))
            return inPrompter && prompter != nullptr && prompter->hasText() && ! correctionMode
                 ? PL ("Nagrywam — zacznij czytać.") : PL ("Nagrywam — zacznij mówić.");
        return PL (raw);
    }

    /** Podpowiedz klawiszy w trybie poprawki — ta sama w dolnym pasku i pod
        prompterem (QA W1: spacja konczy poprawke, nie pauzuje). */
    juce::String correctionHint() const
    {
        if (recorder.isRecording())
            return correctionFixedLength ? PL ("Poprawka skończy się sama po długości fragmentu  ·  Esc — przerwij poprawkę")
                                         : PL ("Spacja albo Esc — zakończ poprawkę");
        return PL ("Spacja — nagraj poprawkę  ·  Esc — anuluj poprawkę");
    }

    /** Esc albo "Zakoncz" w prompterze. */
    void stopRequested()
    {
        if (correctionMode && correctionFixedLength && recorder.isRecording()) { cancelReplacement(); return; }
        if (recorder.isRecording()) toggleRecord();
        else if (correctionMode) cancelReplacement();
    }

    void beginReplacement (double from, double to, const std::vector<float>& audio, double rate)
    {
        if (review == nullptr || to <= from || rate <= 0.0) return;
        ensurePrompter();
        if (review->hasUnsavedEdits())
        {
            juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon, PL ("Zapisz zmiany"),
                PL ("Najpierw zapisz obecne zmiany (cięcia). Potem zaznacz fragment i nagraj poprawkę."));
            return;
        }
        correctionSource = review->sourceFile();
        correctionFrom = from; correctionTo = to;
        correctionFixedLength = zs::BackingTrack::musicFor (correctionSource).existsAsFile();
        if (correctionSource == juce::File() || ! correctionSource.existsAsFile()) return;

        const auto scriptFile = correctionSource.getSiblingFile (correctionSource.getFileNameWithoutExtension() + ".tekst.txt");
        auto script = scriptFile.existsAsFile() ? scriptFile.loadFileAsString()
                                                : (reviewCameFromPrompter ? prompter->sourceTextUtf8() : juce::String());
        // Bez tekstu (tryb bez promptera, QA B2): poprawka i tak dziala — ekran
        // nagrania pokazuje fale z zaznaczonym miejscem, rozbieg i nagranie.
        if (script.trim().isEmpty()) script = {};
        int firstWord = 0;
        std::vector<tw::LineMark> marks;
        const auto marksFile = correctionSource.getSiblingFile (correctionSource.getFileNameWithoutExtension() + ".wersy.txt");
        if (marksFile.existsAsFile())
        {
            marks = tw::LineLog::parse (marksFile.loadFileAsString().toStdString());
            // zdanie, w ktorym zaczyna sie zaznaczenie: ostatni wers przed jego
            // poczatkiem (dawniej najblizszy — bywal nastepny wers)
            double best = -1.0;
            for (const auto& mark : marks)
                if (mark.sec <= from + 0.05 && mark.sec > best) { best = mark.sec; firstWord = mark.firstWord; }
            if (best < 0.0 && ! marks.empty()) firstWord = marks.front().firstWord;
        }
        correctionMode = true; correctionWaitingStart = false;
        prompter->load (script);
        showReview (false); showPrompter (true);
        // Proponowana linia: zdanie z poczatku zaznaczenia; przed startem
        // czlowiek moze ja przesunac (klik w wers albo fale), jak na pauzie.
        prompter->configureReplacement (audio, rate, from, to, firstWord, std::move (marks));
        append (PL ("--- poprawka fragmentu ") + juce::String (from, 2) + PL ("–") + juce::String (to, 2) + PL (" s"));
    }

    void startReplacement()
    {
        if (! correctionMode || correctionWaitingStart || recorder.isRecording() || prompter == nullptr) return;
        // czerwona linia z ekranu poprawki: od niej do konca zaznaczenia
        // (z podkladem tyle samo trwa nagranie poprawki — stala dlugosc)
        correctionFrom = juce::jlimit (0.0, correctionTo - 0.05, prompter->replacementStart());

        if (! noDevice)
        {
            auto* dev = deviceManager.getCurrentAudioDevice();
            if (dev == nullptr || dev->getActiveInputChannels().isZero())
            { juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon, PL ("Nie ma mikrofonu"), PL ("Podłącz mikrofon, a potem spróbuj ponownie.")); return; }
        }
        if (correctionFixedLength)
        {
            backingFile = zs::BackingTrack::musicFor (correctionSource);
            // Muzyka dekoduje sie w tle (#146), nie na watku okna: poprawka
            // rusza z onBackingLoaded, gdy praca skonczy.
            preloadBacking();
            if (backingLoading())
            {
                replacementAfterBacking = true;
                zs::trace ("Poprawka: czekam na podklad (w tle)");
                refreshBackingUi();
                return;
            }
            if (! prepareBacking() || ! recorder.hasBacking())
            { juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon, PL ("Nie mogę odtworzyć podkładu"), PL ("Poprawka nie została rozpoczęta. Oryginalne nagranie pozostaje bez zmian.")); return; }
        }
        if (correctionFixedLength)
        {
            const auto err = recorder.start (recordFolder(), recordingName() + PL (" poprawka"));
            if (err.isNotEmpty()) { append (PL ("--- nie udało się rozpocząć poprawki: ") + err); return; }
            prompter->startReplacementMusicCue();
            correctionLead = -1;
            correctionWaitingStart = false;
        }
        else
        {
            if (recorder.hasBacking()) recorder.setBacking ({}, {});
            prompter->startReplacementPreRoll();
            correctionWaitingStart = true;
        }
        repaint();
    }

    void finishReplacement()
    {
        if (! correctionMode || ! recorder.isRecording()) return;
        pendingReplacement = recorder.currentFile();
        pendingLead = correctionFixedLength ? juce::jmax ((juce::int64) 0, replacementLead()) : 0;
        recorder.stop(); correctionWaitingStart = false;
        if (prompter != nullptr)
        {
            tw::LineLog log; log.begin();
            for (const auto& mark : prompter->replacementMarks()) log.restart (mark, mark.source);
            const auto text = juce::String::fromUTF8 (log.toText().c_str());
            pendingReplacement.getSiblingFile (pendingReplacement.getFileNameWithoutExtension() + ".wersy.txt")
                .replaceWithText (text, false, false, "\n");
            recorder.playPreRoll ({});
        }
        correctionMode = false;
        juce::AlertWindow::showOkCancelBox (juce::AlertWindow::QuestionIcon,
            PL ("Czy wstawić poprawkę?"),
            PL ("Poprawka jest gotowa. Wstawić ją w zaznaczone miejsce? Oryginał zostanie zachowany w folderze surowe (oryginały)."),
            PL ("Wstaw poprawkę"), PL ("Zostaw oryginał"), this,
            juce::ModalCallbackFunction::create ([safe = juce::Component::SafePointer<MainComponent> (this)] (int result)
            {
                if (safe == nullptr) return;
                if (result == 1) safe->applyReplacement();
                else safe->discardPendingReplacement();
            }));
    }

    void applyReplacement()
    {
        if (! pendingReplacement.existsAsFile()) return;
        const auto result = zs::replaceRecordedRange (correctionSource, pendingReplacement,
                                                       correctionFrom, correctionTo, correctionFixedLength,
                                                       (size_t) pendingLead);
        if (! result.applied)
        {
            // nieudana poprawka nie zostaje na liscie nagran (QA W1): do "surowe"
            archiveFailedReplacement();
            if (prompter != nullptr) prompter->clearReplacement();
            reopenAfterReplacement();
            juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon, PL ("Nie podmieniono fragmentu"),
                result.error + PL (". Oryginalne nagranie pozostało bez zmian."));
            return;
        }
        pendingReplacement = juce::File();
        correctionUndo = result.rawCopy;
        append (PL ("--- wstawiono poprawkę; poprzednia wersja w folderze surowe (oryginały)")
                + (result.staleMixes > 0 ? PL ("; stary miks też tam (był sprzed poprawki)") : juce::String()));
        if (prompter != nullptr) prompter->clearReplacement();
        reopenAfterReplacement (true);
        if (review != nullptr)
        {
            review->setReplacementUndoAvailable (true);
            const double newLength = correctionTo - correctionFrom - result.removedSec;
            review->showReplacementSeams (correctionFrom, correctionFrom + newLength);
        }
    }

    /** Plik poprawki, ktorej nie udalo sie wstawic, i jego pliki pomocnicze:
        do "surowe" obok oryginalu (nic nie ginie, lista nagran czysta). */
    void archiveFailedReplacement()
    {
        if (! pendingReplacement.existsAsFile()) { pendingReplacement = juce::File(); return; }
        const auto rawDir = pendingReplacement.getParentDirectory().getChildFile ("surowe");
        rawDir.createDirectory();
        const auto target = rawDir.getNonexistentChildFile (pendingReplacement.getFileNameWithoutExtension(), ".wav", false);
        for (const auto* suffix : { ".wersy.txt", ".ciecia.tsv", ".podklad.txt", ".tekst.txt", ".dziennik.txt" })
        {
            const auto side = pendingReplacement.getSiblingFile (pendingReplacement.getFileNameWithoutExtension() + suffix);
            if (side.existsAsFile()) side.moveFileTo (target.getSiblingFile (target.getFileNameWithoutExtension() + suffix));
        }
        const auto problem = pendingReplacement.getSiblingFile (pendingReplacement.getFileName() + ".problem.txt");
        if (problem.existsAsFile()) problem.moveFileTo (target.getSiblingFile (target.getFileName() + ".problem.txt"));
        if (! pendingReplacement.moveFileTo (target)) pendingReplacement.deleteFile();
        pendingReplacement = juce::File();
    }

    void discardPendingReplacement()
    {
        for (const auto* suffix : { ".wersy.txt", ".ciecia.tsv", ".podklad.txt", ".tekst.txt" })
            pendingReplacement.getSiblingFile (pendingReplacement.getFileNameWithoutExtension() + suffix).deleteFile();
        pendingReplacement.deleteFile();
        pendingReplacement = juce::File();
        if (prompter != nullptr) prompter->clearReplacement();
        append (PL ("--- poprawka odrzucona; oryginalne nagranie pozostało bez zmian"));
        reopenAfterReplacement();
    }

    /** Po poprawce (wstawionej, odrzuconej, przerwanej): ten sam plik w tle,
        miks calosci z ta sama decyzja, potem "Posluchaj calosci". */
    void reopenAfterReplacement (bool inserted = false)
    {
        showPrompter (false);
        if (review != nullptr) review->expectReplacementReload (inserted);
        openReview (correctionSource, false, true);
    }

    void cancelReplacement()
    {
        if (recorder.isRecording())
        {
            const auto partial = recorder.currentFile();
            recorder.stop(); recorder.playPreRoll ({});
            // niedokonczona poprawka nie zostaje w folderze nagran (QA D3)
            for (const auto* suffix : { ".wersy.txt", ".dziennik.txt" })
                partial.getSiblingFile (partial.getFileNameWithoutExtension() + suffix).deleteFile();
            partial.getSiblingFile (partial.getFileName() + ".problem.txt").deleteFile();
            partial.deleteFile();
        }
        correctionWaitingStart = false; correctionMode = false; replacementAfterBacking = false;
        if (prompter != nullptr) prompter->clearReplacement();
        reopenAfterReplacement();
    }

    void undoReplacement()
    {
        if (correctionUndo == juce::File() || ! correctionUndo.existsAsFile() || ! correctionSource.existsAsFile()) return;
        const auto temp = correctionSource.getSiblingFile (correctionSource.getFileNameWithoutExtension() + ".cofnij.tmp.wav");
        temp.deleteFile();
        if (! correctionUndo.copyFileTo (temp))
        { temp.deleteFile(); juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon, PL ("Nie udało się cofnąć"), PL ("Kopia poprzedniego nagrania nadal jest w folderze surowe (oryginały).")); return; }
        correctionSource.deleteFile();
        if (! temp.moveFileTo (correctionSource))
        { correctionUndo.copyFileTo (correctionSource); temp.deleteFile(); juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon, PL ("Nie udało się cofnąć"), PL ("Kopia poprzedniego nagrania nadal jest w folderze surowe (oryginały).")); return; }
        for (const auto* suffix : { ".wersy.txt", ".ciecia.tsv", ".podklad.txt", ".tekst.txt" })
        {
            const auto archived = correctionUndo.getSiblingFile (correctionUndo.getFileNameWithoutExtension() + suffix);
            const auto target = correctionSource.getSiblingFile (correctionSource.getFileNameWithoutExtension() + suffix);
            if (archived.existsAsFile()) archived.copyFileTo (target); else target.deleteFile();
        }
        correctionUndo = juce::File(); reopenAfterReplacement();
    }

    /** Po zatrzymaniu — przez czlowieka albo przez urzadzenie: wyciecie po R,
        lampka, ocena. */
    void finishStoppedTake (const juce::File& justRecorded)
    {
        std::vector<tw::Removal> lampPlan;   // wyciete po R: czasy lampki na czas czystego pliku
        {
            recButton.setButtonText ("Nagraj");
            zs::Look::setKey (recButton, {});
            append ("--- zatrzymane: " + justRecorded.getFileName());

            // Punch and roll: pomylki po R wycinamy teraz, zanim ocena
            // przeczyta plik (PunchFile.h). Surowe nagranie idzie do "surowe".
            if (prompter != nullptr)
            {
                if (prompter->hasText())
                    justRecorded.getSiblingFile (justRecorded.getFileNameWithoutExtension() + ".tekst.txt")
                        .replaceWithText (prompter->sourceTextUtf8(), false, false, "\n");
                const auto punched = prompter->finishTake (justRecorded);
                if (punched.applied) lampPlan = punched.plan;
                if (punched.applied)
                {
                    // ocena czyta czysty plik — zdarzenia na jego czas, bez wycietych
                    takeEvents = tw::Punch().remapEvents (takeEvents, punched.plan);
                    append (PL ("--- wycięte pomyłki (R): ") + juce::String (punched.cuts) + ", "
                            + juce::String (punched.removedSec, 1) + PL (" s; pełne nagranie w folderze „surowe” (oryginały)")
                            + (punched.audibleSeams > 0
                                 ? PL ("; uwaga: przy ") + juce::String (punched.audibleSeams)
                                   + PL (" połączeniu po cięciu tło się zmieniło (np. wentylator) — posłuchaj tych miejsc")
                                 : juce::String()));
                }
                if (! punched.applied && ! punched.plan.empty())
                {
                    juce::String where;
                    for (const auto& c : punched.plan)
                        where << (where.isEmpty() ? "" : ", ") << pl::hhmmss (c.from) << PL ("–") << pl::hhmmss (c.to);
                    append (PL ("--- R: pomyłki do decyzji po nagraniu: ") + where
                            + PL (" (nagranie zostaje w całości — program sam nie tnie)"));
                }
                for (const auto& s : punched.skipped)
                    append (PL ("--- Nie wycięłem pomyłki ") + juce::String (s.cut.from, 1) + "–" + juce::String (s.cut.to, 1)
                            + PL (" s: ") + PL (s.why.c_str()) + PL (". Wytnij ją na ekranie „Posłuchaj i popraw”."));
                if (punched.error.isNotEmpty())
                    append (PL ("--- nie wycięłem pomyłek: ") + punched.error + PL (" (nagranie zostaje w całości)"));
            }
            saveLampMarks (justRecorded, lampPlan);
            logic.reset();
            lamp.setState (0, "Zatrzymane.", true);

            // Ocena idzie SAMA, bez pytania.
            //
            // Czlowiek, ktory wlasnie skonczyl mowic, ma jedno pytanie: czy to
            // sie nadaje. Kazanie mu szukac przycisku, zeby je zadac, znaczy
            // tylko tyle, ze przez pierwsze tygodnie go nie znajdzie, a potem
            // zapomni, ze istnieje — i program zostanie dyktafonem z lampka.
            openReview (justRecorded);
        }
    }

    /** Podklad do Recordera, w czestotliwosci karty (Backing.h). Wczytuje raz
        na plik i czestotliwosc; bez podkladu — zdejmuje stary. false: blad, nie
        nagrywamy (lepiej powiedziec niz nagrac wiersz bez muzyki). */
    bool prepareBacking()
    {
        if (backingFile == juce::File())
        {
            if (recorder.hasBacking()) recorder.setBacking ({}, {});
            loadedBackingKey.clear();
            if (prompter != nullptr) prompter->setBackingEnvelope ({});
            return true;
        }
        const double rate = recorder.currentSampleRate();
        const auto key = backingFile.getFullPathName() + "@" + juce::String (rate);
        if (key == loadedBackingKey && recorder.hasBacking())
        {
            if (prompter != nullptr) prompter->setBackingEnvelope (backingEnvelope);
            return true;
        }
        zs::BackingTrack t;
        juce::String err;
        if (backingPreload != nullptr && backingPreload->key == key)
        {
            // wczytywane w tle od Startu (preloadBacking). Watek okna NIE czeka:
            // startRecording nie dochodzi tu, dopoki praca nie skonczy (onBackingLoaded).
            if (! backingPreload->done.load()) return false;
            t = std::move (backingPreload->track);
            err = backingPreload->error;
            backingPreload.reset();
        }
        else err = t.load (backingFile, rate);
        if (err.isNotEmpty())
        {
            juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon, PL ("Podkład"), err);
            return false;
        }
        backingEnvelope.clear();
        backingEnvelope.reserve ((t.left.size() + (size_t) juce::jmax (1.0, rate / 100.0) - 1)
                                 / (size_t) juce::jmax (1.0, rate / 100.0));
        const size_t hop = (size_t) juce::jmax (1.0, rate / 100.0);
        for (size_t start = 0; start < t.left.size(); start += hop)
        {
            const size_t end = juce::jmin (t.left.size(), start + hop);
            float peak = 0.0f;
            for (size_t i = start; i < end; ++i) peak = juce::jmax (peak, std::abs (t.left[i]));
            backingEnvelope.push_back (peak);
        }
        if (prompter != nullptr) prompter->setBackingEnvelope (backingEnvelope);
        recorder.setBacking (std::move (t.left), std::move (t.right));
        loadedBackingKey = key;
        return true;
    }

    void startRecording()
    {
        // Bez wejscia nie zaczynamy: zamiast "Brak urzadzenia" na lampce mowimy,
        // co zrobic (audyt 14.10).
        if (! noDevice)
        {
            auto* dev = deviceManager.getCurrentAudioDevice();
            if (dev == nullptr || dev->getActiveInputChannels().isZero())
            {
                juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon, PL ("Nie ma mikrofonu"),
                    PL ("Program nie widzi żadnego wejścia dźwięku. Podłącz mikrofon albo interfejs, a potem kliknij „Sprawdź sprzęt”."));
                return;
            }
        }
        // Podklad jeszcze sie dekoduje: nie czekamy na watku okna (dlugi MP3
        // zamrazal okno), tylko startujemy z onBackingLoaded, gdy praca skonczy.
        preloadBacking();
        if (backingLoading())
        {
            startAfterBacking = true;
            zs::trace ("Nagraj: czekam na podklad (w tle)");
            refreshBackingUi();
            return;
        }
        if (! prepareBacking()) return;
        const auto err = recorder.start (previewFolder != juce::File() ? previewFolder : recordFolder(), recordingName());

        if (err.isNotEmpty())
        {
            append ("BLAD: " + err);
            lamp.setState (3, err);
            return;
        }
        if (recorder.hasBacking())
        {
            zs::BackingTrack::writeNote (recorder.currentFile(), backingFile);
            append (PL ("--- podkład: ") + backingFile.getFileName());
        }

        // Po starcie okragly Nagraj ustepuje przyciskowi Zatrzymaj i ocen.
        // Nagranie ocenia lampka, dlatego przycisk nie zmienia sie na czerwony.
        settingsOpen=false;
        recButton.setButtonText (PL("Zatrzymaj i oceń"));
        zs::Look::setKey (recButton, "Esc");
        resized();repaint();
        if (! inPrompter && isShowing()) grabKeyboardFocus();
        peakHold = 0.0f;
        logic.reset();
        lastTime = -100.0;
        repeatCount = 0;
        mutedKinds.clear();
        takeEvents.clear();
        lampLive.clear(); lampLiveState = 0;
        okButton.setEnabled (false);
        ++recordingsStarted;   // samouczek: "Kliknij Nagraj" wykonane
        append ("--- nagrywam do " + recorder.currentFile().getFileName());
        lamp.setState (0, PL ("Uczę się Twojego głosu…"), true);
    }

    void chooseFolder()
    {
        chooser = std::make_unique<juce::FileChooser> (PL ("Gdzie zapisywać nagrania?"), sessionFolder);

        chooser->launchAsync (juce::FileBrowserComponent::openMode
                            | juce::FileBrowserComponent::canSelectDirectories,
            [this] (const juce::FileChooser& fc)
            {
                const auto f = fc.getResult();
                if (f != juce::File())
                {
                    sessionFolder = f;
                    settings.setSessionFolder (f);
                    append ("folder nagrań: " + f.getFullPathName());
                }
            });
    }

    void append (const juce::String& line)
    {
        events.moveCaretToEnd();
        events.insertTextAtCaret (line + "\n");
    }

    /** Podmienia ostatnio dopisana linie — do scalania powtorek. */
    void rewriteLastLine (const juce::String& line)
    {
        const auto all = events.getText();

        if (lastLineStart < 0 || lastLineStart > all.length())
        {
            append (line);
            return;
        }

        events.setText (all.substring (0, lastLineStart) + line + "\n", false);
        events.moveCaretToEnd();
    }

    void timerCallback() override
    {
        tickTutorial();
        maybeAutoTour();
        if (correctionMode && recorder.takeStoppedByDevice())
        {
            recorder.stop(); correctionMode = false; correctionWaitingStart = false;
            if (prompter != nullptr) prompter->clearReplacement();
            reopenAfterReplacement();
            juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon, PL ("Poprawka przerwana"), PL ("Urządzenie dźwiękowe przestało działać. Poprzednie nagranie pozostało bez zmian."));
            return;
        }
        if (correctionMode && correctionWaitingStart && prompter != nullptr && prompter->replacementCountdownElapsed())
        {
            correctionWaitingStart = false; recorder.playPreRoll ({});
            const auto err = recorder.start (recordFolder(), recordingName() + PL (" poprawka"));
            if (err.isNotEmpty())
            {
                append (PL ("--- nie udało się rozpocząć poprawki: ") + err);
                cancelReplacement(); return;
            }
        }
        if (correctionMode && correctionFixedLength && recorder.isRecording() && ! recorder.isPaused()
            && ! recorder.cueRunning()
            && recorder.recordedSeconds() * recorder.currentSampleRate()
                   >= (correctionTo - correctionFrom) * recorder.currentSampleRate() + (double) replacementLead())
        { finishReplacement(); return; }

        // "Usun wzorzec" chodzi razem z ekranem Mikrofon i sprzet (jak "Folder
        // sesji"), ale tylko gdy wzorzec jest
        {
            const bool want = folderButton.isVisible() && settingsOpen && settings.voiceProfile().isNotEmpty();
            if (forgetProfileButton.isVisible() != want) forgetProfileButton.setVisible (want);
        }
        // Mikrofon albo karta przestaly dzialac w trakcie nagrania (audyt 14.10):
        // to, co nagrane, jest zamkniete i zapisane — mowimy wprost i idziemy dalej.
        if (recorder.takeStoppedByDevice())
        {
            const auto justRecorded = recorder.currentFile();
            append (PL ("--- nagrywanie przerwane: urządzenie dźwiękowe przestało działać"));
            juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon, PL ("Nagrywanie przerwane"),
                PL ("Mikrofon albo karta dźwiękowa przestała działać (odłączony kabel, Bluetooth, zmiana w ustawieniach Windows).\n\n")
                + PL ("Wszystko, co nagrałeś do tej chwili, jest zapisane — za chwilę możesz to odsłuchać. Resztę nagrasz po ponownym podłączeniu."));
            finishStoppedTake (justRecorded);
            return;
        }
        // Limit sesji (UiRules.h, zs::ui::session): w 60. minucie stop i ocena,
        // jak przy odlaczonej karcie — wszystko zapisane.
        if (recorder.isRecording()
            && zs::ui::session::phase (recorder.recordedSeconds()) == zs::ui::session::Phase::Stop)
        {
            const auto justRecorded = recorder.currentFile();
            recorder.stop();
            append (PL ("--- nagrywanie zatrzymane: nagranie ma 60 minut"));
            juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::InfoIcon, PL ("Nagranie ma 60 minut"),
                PL ("Tyle program sprawdził w jednym nagraniu, więc nagrywanie zatrzymało się samo. ")
                + PL ("Wszystko jest zapisane — za chwilę możesz to odsłuchać.\n\n")
                + PL ("Dalszą część nagraj jako nowe nagranie („Nagraj od nowa” po zapisie odcinka)."));
            finishStoppedTake (justRecorded);
            return;
        }
        if (recovered != juce::File() && ! inWizard && ! inReview && ! recorder.isRecording())
            offerRecovered();

        lamp.setRecording(recorder.isRecording());
        // karta "Przed nagraniem" nie gryzie sie z samouczkiem (krok "Kliknij Nagraj")
        if (prompter != nullptr) prompter->setBeforeCardAllowed (! tutorial.active());
        lamp.setPaused (recorder.isRecording() && inPrompter && prompter != nullptr && prompter->isPausedView());
        // Kreator potrzebuje czestotliwosci probkowania, a ta jest znana dopiero
        // wtedy, gdy urzadzenie ruszy — stad start z opoznieniem, a nie w
        // konstruktorze.
        if (inWizard)
        {
            const float lvNow = recorder.inputLevel();
            meter.setLevel (lvNow);
            updateHeard (lvNow);
            // Kreator rusza dopiero przy otwartej karcie Z WEJSCIEM; do tego
            // czasu mowi, czego mu brakuje (a nie pusty panel).
            auto* dev = deviceManager.getCurrentAudioDevice();
            const bool haveInput = recorder.currentSampleRate() > 0.0 && dev != nullptr
                                && ! dev->getActiveInputChannels().isZero();
            if (! wizardStarted) wizard->setWaitingForDevice (! haveInput);
            if (! wizardStarted && haveInput)
            {
                wizard->setWaitingForDevice (false);
                wizard->begin (recorder.currentSampleRate());
                wizardStarted = true;
            }

            return;
        }

        // Ekran po nagraniu ma swoj wlasny zegar i nic z tego, co nizej, nie
        // jest wtedy widoczne. Odswiezanie ukrytej lampki to nie blad, ale
        // trzydziesci razy na sekunde przez cala ocene nagrania juz tak.
        if (inReview)
            return;

        const float lvNow = recorder.inputLevel();
        meter.setLevel (lvNow);
        if (segMeter.isVisible()) segMeter.setLevel (lvNow);
        if (preparation && heardLabel.isVisible()) updateHeard (lvNow);

        if (recorder.isRecording())
            repaint();        // zegar i nazwa nagrania we wspolnym szkielecie
        if (recorder.isRecording() && lvNow > peakHold) peakHold = lvNow;

        // ---- zdarzenia z rdzenia -------------------------------------------
        tw::Event e;

        while (recorder.nextEvent (e))
        {
            const int sev = (int) e.severity;

            // Zdarzenia sa zbierane, a nie tylko wypisywane.
            //
            // Dotad wpadaly na liste tekstowa i tam konczyly zycie. Ekran po
            // nagraniu potrzebuje ich wszystkich naraz, zeby powiedziec, KTORY
            // fragment trzeba powtorzyc — a liczenie ich drugi raz z pliku
            // dawaloby dwie odpowiedzi na to samo pytanie, ktore kiedys by sie
            // rozjechaly.
            //
            // Wyciszone przyciskiem "To bylo OK" tez zapisujemy: wyciszenie
            // dotyczy przerywania w trakcie mowienia, nie tego, czy zdarzenie
            // bylo. Przester wyciszony nadal niszczy probki.
            if (recorder.isRecording())
            {
                takeEvents.push_back (e);
                if (prompter != nullptr) prompter->noteEvent (e);   // znaczki przy wersach
            }

            // ---- scalanie -----------------------------------------------------
            // Minuta prawdziwego mowienia dala jedenascie wpisow, w tym cztery
            // razy to samo w ciagu dwoch sekund. Lista zalewajaca czlowieka
            // powtorzeniami przestaje byc czytana — a to jest ta sama choroba,
            // przez ktora ludzie wylaczaja takie narzedzia.
            const juce::String line = pl::hhmmss (e.timeSec) + "  " + pl::kind (e.kind)
                                    + "  " + pl::value (e.kind, e.value)
                                    + PL ("  \xe2\x80\x94 ") + pl::advice (e.kind);

            if (e.kind == lastKind && e.timeSec - lastTime < 4.0)
            {
                ++repeatCount;
                rewriteLastLine (pl::hhmmss (lastTime) + "  " + pl::kind (e.kind)
                                 + PL ("  \xc3\x97") + juce::String (repeatCount + 1)
                                 + "  " + pl::value (e.kind, e.value)
                                 + PL ("  \xe2\x80\x94 ") + pl::advice (e.kind));
            }
            else
            {
                repeatCount = 0;
                lastKind = e.kind;
                lastTime = e.timeSec;
                lastLineStart = events.getText().length();
                append (line);
            }

            const bool muted = mutedKinds.contains ((int) e.kind) && pl::canMute (e.kind);

            if (sev >= 1 && ! muted)
            {
                logic.event (e.kind, sev, pl::adviceRaw (e.kind));
                lastFlagged = e.kind;
                okButton.setEnabled (pl::canMute (e.kind));
            }
        }

        // ---- lampka ----------------------------------------------------------
        // Cala decyzja siedzi w LampLogic — tym samym kodzie, ktory przechodzi
        // przez wygenerowane sygnaly w Tests/lamp-test.cpp. Trzy poprzednie
        // bledy lampki wyszly dopiero na zywym mikrofonie; teraz wychodza przy
        // budowaniu.
        const auto v = logic.tick (1.0 / 30.0, recorder.isRecording(),
                                   recorder.recordedSeconds(), lvNow,
                                   recorder.profileReady(), recorder.profileProgress());

        if (juce::String (v.msg) == "learning")
            lamp.setState (0, PL ("Ucz\xc4\x99 si\xc4\x99 Twojego g\xc5\x82osu: ")
                              + juce::String (logic.learnPercent())
                              + PL ("%  \xe2\x80\x94 m\xc3\xb3w normalnie"), false);
        else
            lamp.setState (v.state, lampMessage (v.msg), v.dim);
        // zmiana koloru lampki w trakcie nagrania: do pliku obok nagrania
        // (Recorder jej nie zapisuje) — znacznik watpliwosci w "Posluchaj calosci"
        if (recorder.isRecording() && ! recorder.isPaused() && ! correctionMode && v.state != lampLiveState)
        {
            if (v.state >= 1 && juce::String (v.msg) != "learning")
                lampLive.push_back ({ recorder.recordedSeconds(), v.state, std::string (v.msg) });
            lampLiveState = v.state;
        }
        {   // zmiana pliku/projektu w trakcie wczytywania odblokowuje Nagraj od razu
            const bool loading = ! recorder.isRecording() && backingLoading();
            if (recButton.isEnabled() == loading) recButton.setEnabled (! loading);
            if (loading) lamp.setState (0, PL ("Wczytuję muzykę…"), true);
        }
        {
            const juce::String m (v.msg);
            lamp.setWaiting (m.startsWith ("Sprawdzam wej") || m.startsWith ("Nic nie s"));
        }



        if(recorder.isRecording() && recorder.recordingDamaged()) {
            lamp.setState(3,PL("Utracono dane. Zatrzymaj nagrywanie i sprawdź dysk."),false);

        }
        // ---- pasek stanu ----------------------------------------------------
        juce::String s;

        if (recorder.isRecording())
        {
            if (peakHold <= 1.0e-6f) s << PL ("Czekam na sygnał mikrofonu.");

            // szczyt z podtrzymaniem: wskaznik opada, zanim czlowiek zdazy na
            // niego spojrzec, wiec ustawienie wzmocnienia bylo zgadywaniem
            if (peakHold > 1.0e-6f)
            {
                const float ph = juce::Decibels::gainToDecibels (peakHold);
                s << PL ("Szczyt: ") << juce::String (ph, 1) << " dBFS";

                // Szczyt 0,0 dBFS znaczy, ze probki dotknely sufitu i czesc
                // przebiegu zostala scieta. Pasek stanu ma o tym mowic do konca
                // sesji, a nie tylko przez trzy sekundy zapalonej lampki —
                // inaczej czlowiek dowiaduje sie o tym dopiero przy miksie.
                if (ph > -0.2f)
                    s << PL ("  (przester — nagranie ścięte)");
            }

            if (! recorder.profileReady())
                s << PL ("\nPoznaję Twój głos: ") << (int) (recorder.profileProgress() * 100.0f) << "%";
        }
        else
        {
            s << PL ("Sprawdź mikrofon, zanim zaczniesz.");
        }

        status.setText (s, juce::dontSendNotification);
    }

    juce::AudioDeviceManager deviceManager;
    juce::File recovered;                 ///< odzyskane po awarii, do zaproponowania
    double recoveredSeconds = 0.0;
    juce::String recoveredLine;           ///< ostatni czytany wers (dziennik nagrania)
    int recoveredProposals = 0;           ///< miejsca po R czekajace w montazu
    Recorder recorder;
    bool correctionMode = false, correctionWaitingStart = false, correctionFixedLength = false;
    juce::int64 correctionLead = -1, pendingLead = 0;      ///< poprawka z podkladem: probki w pliku przed probka muzyki "from" (QA W6)

    /** QA W6: recorder.start() nagrywa od razu, a pauze pod rozbieg robi
        dopiero startReplacementMusicCue(). Blok audio z tej chwili trafia na
        poczatek pliku poprawki i przesuwa ja wzgledem muzyki. Po rozbiegu
        Recorder ustawia: muzyka = probki - przesuniecie, a w probce "from"
        poprawki muzyka jest w replacementFrom — stad ile probek jest za duzo.
        Liczone bez zmian w Recorder.h. */
    juce::int64 replacementLead()
    {
        if (correctionLead >= 0) return correctionLead;
        if (! recorder.isRecording() || recorder.isPaused() || recorder.cueRunning()) return 0;
        const double rate = recorder.currentSampleRate();
        const auto cueTo = (juce::int64) std::llround (correctionFrom * rate);
        for (int attempt = 0; attempt < 4; ++attempt)
        {
            const auto music = recorder.backingIndexNow();
            const auto written = (juce::int64) std::llround (recorder.recordedSeconds() * rate);
            if (music == recorder.backingIndexNow())   // ten sam blok audio
            {
                correctionLead = juce::jmax ((juce::int64) 0, written - (music - cueTo));
                if (correctionLead > 0) zs::trace ("Poprawka: " + juce::String (correctionLead) + " probek przed rozbiegiem (pomijam)");
                return correctionLead;
            }
        }
        return 0;
    }
    double correctionFrom = 0.0, correctionTo = 0.0;
    juce::File correctionSource, correctionUndo, pendingReplacement;

    /* Rozpoznawanie mowy dla promptera. Model wczytuje sie w tle od startu
       programu (1-2 s), zeby nie czekac na niego przy pierwszym nagraniu.
       Stoi przed prompterem, bo prompter trzyma do niego wskaznik i musi
       zniknac pierwszy. */
    VoskEngine speech;
    Settings settings;

    std::unique_ptr<juce::AudioDeviceSelectorComponent> selector;
    std::unique_ptr<juce::FileChooser> chooser;

    Lamp lamp;
    Meter meter;
    SegMeter segMeter;                    ///< miernik segmentowy w nagraniu z prompterem
    juce::TextButton recButton, repeatButton, folderButton, okButton, settingsButton, detailsButton, openButton;
    juce::TextButton helpButton;
    zs::AssistantToggle assistToggle;                 ///< "Asystent" obok Pomocy
    juce::ToggleButton assistOption;                  ///< to samo w Ustawieniach
    juce::StringArray autoTourDone;                   ///< ekrany, na ktorych asystent juz sam pokazal trase (w tym projekcie/uruchomieniu)
    bool autoAssistAllowed = true;                    ///< false w podgladach (--preview-ui)
    std::unique_ptr<zs::HelpComponent> helpPanel;     ///< okno "Jak to dziala" i powitanie
    std::unique_ptr<zs::TourOverlay> tourLayer;       ///< przewodnik z dymkami
    juce::String helpScreen, tourId;                  ///< ekran, z ktorego otwarto pomoc; przewodnik w toku
    juce::Label hints;
    juce::String hintsFull;               ///< pelna podpowiedz; w waskim oknie bez ostatnich pozycji
    void fitHintsLabel() { hints.setText (zs::ScreenFrame::fitHints (hintsFull, hints.getFont(), hints.getWidth() - 8), juce::dontSendNotification); }
    juce::TextEditor nameInput, scriptInput, authorInput;
    juce::ComboBox deviceBox, inputBox;   ///< karta i wejscie z mikrofonem
    bool noDevice = false;                ///< --preview-ui: karty nie otwieramy
    juce::TooltipWindow tooltips { this, 700 };   ///< podpowiedzi po najechaniu (bez tego setTooltip nic nie pokazuje)
    juce::Label heardLabel;               ///< "slysze wejscie 2" albo podpowiedz o ciszy
    juce::uint32 quietSinceMs = 0;        ///< od kiedy wejscie milczy (0 = slychac)
    static constexpr juce::uint32 quietHintMs = 6000;
    juce::TextButton prepareButton, preparationButton, musicButton, editScriptButton;
    bool preparation = true;
    bool scriptEditorOpen = false;
    zs::StepBar flow;
    juce::File previewFolder;   ///< tylko --preview-ui: nagrywanie do katalogu tymczasowego
    bool settingsOpen=false, detailsOpen=false;
    bool settingsReturnToReview=false, settingsReturnToPrompter=false;
    juce::SortedSet<int> mutedKinds;
    tw::Kind lastFlagged = tw::Kind::Clipping;
    juce::TextEditor events;
    juce::Label status;

    /** Przelacza miedzy trybem kreatora a trybem nagrywania. Program wyglada
        w nich inaczej, bo czlowiek ma w nich zupelnie inna zdolnosc czytania. */
    void showRecordingUi (bool on)
    {
        inWizard = ! on;

        lamp.setVisible (on);
        meter.setVisible (on);
        recButton.setVisible (on);
        folderButton.setVisible (on);
        okButton.setVisible (on);
        events.setVisible (on);
        status.setVisible (on);
        prompterButton.setVisible (on);
        checkButton.setVisible (on);
        otherTextButton.setVisible (on && settings.lastScript().existsAsFile());

        if (selector != nullptr)
            selector->setVisible (on);

        if (wizard != nullptr)
            wizard->setVisible (! on);

        refreshHomeVisibility();
        resized();
        repaint();
    }

    /** Ekran startowy: wybór rodzaju sesji, nazwy albo odsłuch ostatniego pliku. */
    void showStart (bool on)
    {
        if (on && (recorder.isRecording() || inWizard)) return;
        if (on && startScreen == nullptr)
        {
            startScreen = std::make_unique<StartComponent>();
            startScreen->onCheckEquipment = [this]
            {
                wizardReturnToStart = true;
                showStart (false);
                enterWizard();
            };
            startScreen->onStart = [this] (const juce::String& name)
            {
                if (tutorial.active()) endTutorial (false);   // prawdziwy projekt konczy probe (krok zostaje do wznowienia)
                resetAutoTours();
                startWithMusic = startScreen->musicChosen();
                startWithPrompter = startScreen->prompterChosen();
                backingFile = juce::File();
                scriptEditorOpen = false;
                nameInput.setText (name.isEmpty() ? PL ("Nowy odcinek") : name, juce::dontSendNotification);
                showStart (false);
                if (! settings.hardwareChecked())
                {
                    preparationAfterWizard = true;
                    enterWizard();
                }
                else { afterStartChoice(); resized(); repaint(); }
            };
            startScreen->onOpen = [this] (const juce::File& f) { resetAutoTours(); showStart (false); openReview (f, false, true); };
            startScreen->onTutorial = [this] { startTutorialFlow(); };
            startScreen->onOpenOther = [this]
            {
                chooser = std::make_unique<juce::FileChooser> (PL ("Wybierz nagranie"), sessionFolder, "*.wav;*.flac;*.aiff");
                chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                    [safe = juce::Component::SafePointer<MainComponent> (this)] (const juce::FileChooser& fc)
                    {
                        if (safe && fc.getResult().existsAsFile()) { safe->resetAutoTours(); safe->showStart (false); safe->openReview (fc.getResult(), false, true); }
                    });
            };
            addChildComponent (*startScreen);
        }
        if (on && inPrompter) showPrompter (false);
        if (on && inReview) showReview (false);
        inStart = on;
        if (startScreen != nullptr)
        {
            if (on)
            {
                startScreen->setFolder (sessionFolder);
                startScreen->setRecordingName (juce::String());
                auto* dev = deviceManager.getCurrentAudioDevice();
                const int d = settings.daysSinceCheck();
                const bool checked = settings.hardwareChecked();
                startScreen->setEquipment (PL ("Mikrofon: ") + (dev != nullptr ? inputDeviceName() : PL ("nie wybrany"))
                    + (checked ? PL ("  ·  sprzęt sprawdzony ") + (d <= 0 ? juce::String (PL ("dzisiaj"))
                                                                      : juce::String (d) + PL (d == 1 ? " dzień temu" : " dni temu"))
                               : PL ("  ·  sprzęt niesprawdzony")),
                    checked && dev != nullptr);
                startScreen->setBounds (getLocalBounds());
            }
            startScreen->setVisible (on);
            if (on) { startScreen->toFront (true); helpButton.toFront (false); assistToggle.toFront (false); startScreen->focusName(); }
        }
        refreshHomeVisibility();
        resized();
        repaint();
    }

    void enterWizard()
    {
        if (inPrompter)
            showPrompter (false);

        wizard = std::make_unique<WizardComponent> (recorder);
        wizard->onFinished = [this] { leaveWizard(); };
        addAndMakeVisible (*wizard);

        wizardStarted = false;
        showRecordingUi (false);
    }

    void leaveWizard()
    {
        // Pominiecie nie liczy sie jako sprawdzenie — patrz WizardComponent::completed().
        if (wizard != nullptr && wizard->completed())
        {
            hardwareCheckedThisSession = true;
            settings.setHardwareChecked (true, wizard->summaryLine());
            settings.setRoomCheck (wizard->roomCheck());
            append (PL ("sprzęt sprawdzony: ") + wizard->summaryLine() + ".");
        }
        else
        {
            append (PL ("--- sprawdzanie pominięte. Program nagrywa tak czy inaczej, "
                        "ale nie zna tła pokoju ani Twoich szczytów, więc jego oceny "
                        "są zgadywaniem. Kliknij „Sprawdź sprzęt”, kiedy będzie czas."));
        }

        showRecordingUi (true);
        lamp.setState (0, PL ("Gotowy — kliknij Nagraj."), true);
        if (std::exchange (wizardReturnToStart, false)) showStart (true);
        else if (std::exchange (preparationAfterWizard, false)) afterStartChoice();

        // Kreator sluchal mikrofonu przez caly swoj czas. Zostawiony przy zyciu
        // slucha go dalej — takze w trakcie nagrywania, ktorego juz nie dotyczy.
        // Usuwamy go, ale nie z wnetrza jego wlasnego przycisku, bo to wlasnie
        // ten przycisk nas tu wywolal.
        juce::Component::SafePointer<MainComponent> safe (this);

        juce::MessageManager::callAsync ([safe]() mutable
        {
            if (safe == nullptr) return;     // okno zamknieto, zanim to doszlo

            safe->wizard = nullptr;
            safe->wizardStarted = false;
            safe->resized();
        });
    }

    //---- samouczek: stan i dymek ----------------------------------------------
    zs::tut::Tutorial tutorial;
    int recordingsStarted = 0;            ///< samouczek: ile razy ruszylo nagrywanie
    struct TutorialRestore
    {
        bool saved = false; juce::String name, script;
        bool prompter = true, music = false, editorOpen = false; juce::File backing;
    } tutorialRestore;   ///< projekt i wybory sprzed proby   ///< projekt sprzed proby
    /** Co pokazuje dymek (krok, tryb maly) — zmiana = pokaz od nowa. */
    struct TutorialSeen { int step = -1; bool compact = false, wizard = false; } tutorialSeen;

    static juce::String tutorialScript()
    {
        return PL ("Cześć, to moje pierwsze nagranie w Zielonym świetle.\n"
                   "To tylko próba, więc nic nie musi wyjść idealnie.\n"
                   "Czytam spokojnie, a tekst sam przesuwa się za moim głosem.\n"
                   "Jeśli się pomylę, zrobię pauzę i przeczytam to jeszcze raz.\n"
                   "Potem posłucham nagrania i wytnę to, co zbędne.\n"
                   "Na koniec program zrobi z tego gotowy plik. Dziękuję za uwagę!");
    }

    /** Po ukonczonym samouczku w podfolderze "Samouczek" zostaje tylko
        ostatnie nagranie proby (z plikami obok) — bez starszych prob, kopii
        w "surowe" i plikow tymczasowych. */
    void cleanTutorialFolder()
    {
        const auto dir = sessionFolder.getChildFile ("Samouczek");
        if (! dir.isDirectory()) return;
        const auto keep = settings.tutorialFile();
        const auto stem = keep.getParentDirectory() == dir ? keep.getFileNameWithoutExtension() : juce::String();
        for (const auto& f : dir.findChildFiles (juce::File::findFilesAndDirectories, false))
        {
            const auto n = f.getFileName();
            const bool ours = stem.isNotEmpty() && (f == keep || n.startsWith (stem + ".") || n.startsWith (stem + "__"));
            if (ours && ! n.contains (".tmp")) continue;
            if (f.isDirectory()) f.deleteRecursively(); else f.deleteFile();
        }
    }

    /** Nagrania proby: osobny podfolder, zeby nie mieszaly sie z odcinkami. */
    juce::File recordFolder() const
    {
        if (! tutorial.active()) return sessionFolder;
        auto f = sessionFolder.getChildFile ("Samouczek");
        f.createDirectory();
        return f;
    }

    bool haveMicrophone()
    {
        auto* dev = deviceManager.getCurrentAudioDevice();
        return dev != nullptr && ! dev->getActiveInputChannels().isZero();
    }

    static juce::String tutorialStepLabel (zs::tut::Step s)
    {
        using S = zs::tut::Step;
        switch (s)
        {
            case S::Welcome:      return PL ("początek");
            case S::Hardware:     return PL ("sprawdzenie sprzętu");
            case S::Prepare:      return PL ("przygotowanie");
            case S::Record: case S::Pause: case S::LineResume: case S::Repeat: case S::EndRecording:
                                  return PL ("nagranie");
            case S::Listen:       return PL ("odsłuch");
            case S::Cut:          return PL ("cięcie");
            case S::ToMix: case S::AbSwitch: case S::Style: case S::Save:
                                  return PL ("miks");
            case S::Done:         return PL ("gotowy plik");
            case S::Finish: case S::Count: return PL ("zakończenie");
        }
        return {};
    }

    zs::tut::Observation tutorialObservation() const
    {
        using Sc = zs::tut::Screen;
        zs::tut::Observation o;
        o.hardwareChecked = settings.hardwareChecked();
        o.recordings = recordingsStarted;
        if (inWizard) o.screen = Sc::Wizard;
        else if (inReview && review != nullptr) o.screen = review->flowStepNow() == 4 ? Sc::Final : review->flowStepNow() == 5 ? Sc::Done : Sc::Mix;
        else if (inStart) o.screen = Sc::Start;
        else if (settingsOpen) o.screen = Sc::Other;
        else if (preparation) o.screen = Sc::Preparation;
        else o.screen = Sc::Recording;
        if (prompter != nullptr)
        {
            o.pauses = prompter->pausesDone(); o.lineResumes = prompter->lineResumesDone(); o.repeats = prompter->repeatsDone();
        }
        if (review != nullptr)
        {
            const auto& a = review->activityNow();
            o.listens = a.listens; o.cuts = a.cuts; o.abToggles = a.abToggles; o.styles = a.styles; o.accepts = a.accepts;
        }
        return o;
    }

    /** Co klatke zegara: czy czynnosc wykonana, i czy dymek ma byc pokazany. */
    void tickTutorial()
    {
        if (! tutorial.active() || ! autoAssistAllowed) return;
        if (tutorial.observe (tutorialObservation()))
        {
            settings.setTutorialStep (tutorial.save(), true);
            if (tutorial.step() == TutStep::Listen && review != nullptr) settings.setTutorialFile (review->sourceFile());
        }
        if (tourLayer == nullptr) return;
        const bool helpOpen = helpPanel != nullptr && helpPanel->isVisible();
        const bool modal = juce::ModalComponentManager::getInstance()->getNumModalComponents() > 0;
        if (tourLayer->isVisible() && ! tourLayer->isGuided()) return;          // zwykly przewodnik z Pomocy
        if (helpOpen || modal) { if (tourLayer->isVisible()) tourLayer->setVisible (false); tutorialSeen = {}; return; }
        if ((int) tutorial.step() != tutorialSeen.step || recorder.isRecording() != tutorialSeen.compact
            || inWizard != tutorialSeen.wizard || ! tourLayer->isVisible())
            showTutorialStep();
        else
            tourLayer->refreshGuided();
    }

    /** Tekst i element dla kroku. */
    std::pair<juce::String, zs::TourStep> tutorialContent (TutStep s)
    {
        namespace T = zs::tour;
        auto* p = prompter.get();
        auto inPrompterBtn = [this] (juce::Component* c) { return (c != nullptr && inPrompter) ? T::of (*c, {}) : zs::TourStep(); };
        auto inReviewTarget = [this] (const char* id) { return (inReview && review != nullptr) ? review->tutorialTarget (id) : zs::TourStep(); };
        switch (s)
        {
            case TutStep::Welcome:
                return { (tutorial.isShowOnly() ? PL ("Przejdziemy razem cały program — około 5 minut, od przygotowania do gotowego pliku (bez mikrofonu tylko pokażę, co gdzie jest). ")
                                                 : PL ("Zrobimy razem krótkie nagranie próbne — około 5 minut, od mikrofonu do gotowego pliku. "))
                         + PL ("Tekst próby jest już wczytany. Nagrania trafią do osobnego folderu „Samouczek” i nie pomieszają się z odcinkami."),
                         T::rectIn (*this, [this]   // karty "Odcinek" i "Tekst do promptera" (jak w layoutPreparation)
                         {
                             if (! preparation || inStart || inReview || inWizard || settingsOpen) return juce::Rectangle<int>();
                             auto r = zs::ScreenFrame::mainArea (getLocalBounds());
                             r.removeFromTop (zs::ScreenFrame::headHeight (getLocalBounds(), preparationSubtitle()) + 8 + 12);
                             return r.removeFromTop (62 + 10 + 88);
                         }, {}) };
            case TutStep::Hardware:
                if (inWizard) return { PL ("Kreator sprawdza mikrofon i pokój. Przejdź go do końca — samouczek poczeka i poprowadzi dalej."), {} };
                return { PL ("Sprzęt nie był jeszcze sprawdzany. Kliknij „Sprawdź sprzęt” — w minutę program posłucha mikrofonu i pokoju. Możesz to pominąć i zrobić później."),
                         T::of (checkButton, {}) };
            case TutStep::Prepare:
                return { PL ("Wszystko gotowe. Kliknij „Przejdź do nagrania →”."), T::of (prepareButton, {}) };
            case TutStep::Record:
                return { PL ("Kliknij „Nagraj” (albo spacja) i czytaj tekst na głos. Prompter sam przesuwa się za Twoim głosem."),
                         inPrompterBtn (p != nullptr ? &p->tRecord : nullptr) };
            case TutStep::Pause:
                return { (tutorial.isShowOnly() ? juce::String() : PL ("Świetnie! ")) + PL ("Po zdaniu lub dwóch zrób pauzę: „Pauza” albo spacja."),
                         inPrompterBtn (p != nullptr ? &p->tPause : nullptr) };
            case TutStep::LineResume:
                return { PL ("Na pauzie kliknij wers, który chcesz przeczytać jeszcze raz, a potem „Nagraj od linii”. To, co było po linii, wypadnie z nagrania."),
                         inPrompterBtn (p != nullptr ? &p->tRecord : nullptr) };
            case TutStep::Repeat:
                return { PL ("Nieobowiązkowe: przy pomyłce naciśnij R („Powtórz wers”). Nagranie stanie na początku wersu — potem znowu „Nagraj od linii”."),
                         inPrompterBtn (p != nullptr ? &p->tRepeat : nullptr) };
            case TutStep::EndRecording:
                return { PL ("Przeczytaj tekst do końca i kliknij „Zakończ nagranie” (albo Esc)."),
                         inPrompterBtn (p != nullptr ? &p->tEnd : nullptr) };
            case TutStep::Listen:
                return { (tutorial.isShowOnly() ? PL ("Zamiast Twojego nagrania — krótki przykład. ") : PL ("Nagranie gotowe. "))
                         + PL ("Najpierw posłuchaj go, jeszcze przed miksem: kliknij w falę, żeby posłuchać od tego miejsca."), inReviewTarget ("fala") };
            case TutStep::Cut:
                return { PL ("Przeciągnij myszą po fali, żeby zaznaczyć kawałek (np. zbędne słowo), i kliknij „Wytnij”. „Cofnij” go przywróci, a oryginał zostaje na dysku."),
                         inReviewTarget ("ciecie") };
            case TutStep::ToMix:
                return { PL ("Wszystko gra? Kliknij „Dalej: miks →” — program zmiksuje próbkę."), inReviewTarget ("dalej") };
            case TutStep::AbSwitch:
                return { PL ("Program zmiksował próbkę. Przełącz „Przed miksem” i „Po miksie” (albo Tab) i posłuchaj, co zmienił miks."), inReviewTarget ("przedpo") };
            case TutStep::Style:
                return { PL ("Wybierz brzmienie: kliknij jedną z kart. Miks przeliczy się od nowa, głośność zostaje ta sama."), inReviewTarget ("brzmienia") };
            case TutStep::Accept:
                return { PL ("Podoba się? Kliknij „Akceptuję — miksuj całość”. Program zmiksuje cały odcinek i zapisze pliki WAV i MP3."), inReviewTarget ("dalej") };
            case TutStep::Save:
                return { PL ("Program miksuje całość i zapisuje pliki WAV i MP3 — to chwila."), inReviewTarget ("zapisz") };
            case TutStep::Done:
                // nie obiecuje MP3, gdy go nie ma (wtedy powod jest na ekranie, nad przyciskiem)
                return { review != nullptr && ! review->savedHasMp3()
                             ? PL ("Gotowe! „Pokaż w folderze” otworzy folder z gotowym plikiem WAV. Dlaczego nie ma MP3 — przeczytasz wyżej.")
                             : PL ("Gotowe! „Pokaż w folderze” otworzy folder z gotowym MP3 i WAV (w „Samouczek”, podfolder „Gotowe odcinki”)."),
                         inReviewTarget ("folder") };
            case TutStep::Finish: case TutStep::Count:
                return { PL ("Umiesz już wszystko. Asystent zostaje włączony i podpowie przy kolejnych nagraniach — możesz go wyłączyć przełącznikiem obok Pomocy."),
                         inReview && review != nullptr ? review->tutorialTarget ("asystent") : T::of (assistToggle, {}) };
        }
        return {};
    }

    /** Pokazuje dymek biezacego kroku. */
    void showTutorialStep()
    {
        if (! tutorial.active()) return;
        ensureOverlays();
        if (prompter != nullptr) prompter->setBeforeCardAllowed (false);   // dymek "Kliknij Nagraj" bez karty
        const auto s = tutorial.step();
        auto [text, target] = tutorialContent (s);

        zs::TourOverlay::Guided g;
        g.counter = PL ("SAMOUCZEK  ·  KROK ") + juce::String (tutorial.number()) + PL (" Z ") + juce::String (tutorial.total());
        if (tutorial.isShowOnly() && ! zs::tut::isInfoStep (s))
            text = PL ("(Bez mikrofonu — tylko pokazuję.) ") + text;
        g.text = text;
        g.next = tutorial.hasNext();
        g.nextText = s == TutStep::Welcome ? PL ("Zaczynamy") : s == TutStep::Finish ? PL ("Zakończ") : PL ("Dalej");
        g.skip = ! zs::tut::isInfoStep (s) && ! tutorial.isShowOnly();
        // w trakcie nagrania (i w kreatorze) maly dymek z boku, bez przyciemnienia
        const bool rec = recorder.isRecording();
        const bool noTarget = ! target.area || target.area (*tourLayer).isEmpty();
        g.compact = rec || inWizard || noTarget;
        if (inPrompter && ! inReview)
        {
            auto side = zs::ScreenFrame::sidebar (getLocalBounds()).reduced (8, 8);
            if (lamp.isVisible() && lamp.getBottom() > side.getY()) side.setTop (juce::jmin (side.getBottom() - 120, lamp.getBottom() + 4));
            g.park = side;
        }
        else if (inWizard)    // kreator: prawy panel nad jego przyciskami (wyniki pomiarow i tak sa nizej)
        {
            auto side = zs::ScreenFrame::sidebar (getLocalBounds()).reduced (8, 8);
            g.park = side.withTrimmedTop (juce::jmin (90, side.getHeight() / 6)).withTrimmedBottom (juce::jmin (190, side.getHeight() / 2));
        }
        else if (g.compact)   // brak elementu: lewy dolny rog, nad stopka
            g.park = getLocalBounds().reduced (16).removeFromBottom (260).removeFromLeft (juce::jmin (340, getWidth() / 3)).translated (0, -40);
        tourLayer->showGuided (target, g);
        tutorialSeen = { (int) s, rec, inWizard };
    }

    /** "Dalej" w dymku. W trybie tylko pokaz — jak "Pomin ten krok". */
    void tutorialNext()
    {
        if (! tutorial.active()) return;
        if (zs::tut::isInfoStep (tutorial.step()))
        {
            tutorial.skip();
            if (! tutorial.active()) { endTutorial (tutorial.completed()); return; }
            settings.setTutorialStep (tutorial.save(), true);
            showTutorialStep();
            return;
        }
        tutorialSkip();
    }

    /** "Pomin ten krok": kroki, ktore przenosza na nastepny ekran, robia to
        same (inaczej nastepny krok nie mialby czego pokazac). */
    void tutorialSkip()
    {
        if (! tutorial.active()) return;
        switch (tutorial.step())
        {
            case TutStep::Prepare:
                if (preparation && prepareButton.onClick) prepareButton.onClick();
                break;
            case TutStep::EndRecording:
                if (recorder.isRecording()) stopRequested();
                else if (! inReview) openTutorialExample();
                break;
            case TutStep::ToMix: case TutStep::Accept: case TutStep::Save:
                if (inReview && review != nullptr) review->pressPrimary();
                break;
            default: break;
        }
        tutorial.skip();
        if (! tutorial.active()) { endTutorial (tutorial.completed()); return; }
        settings.setTutorialStep (tutorial.save(), true);
        showTutorialStep();
    }

    /** Bez nagrania (brak mikrofonu albo pominiete): krotki przyklad do montazu
        i miksu — 8 s sylab z syntezy, w folderze proby. */
    void openTutorialExample()
    {
        const auto f = recordFolder().getChildFile (PL ("Przykład samouczka.wav"));
        if (! f.existsAsFile())
        {
            const double rate = 48000.0;
            juce::AudioBuffer<float> b (1, (int) (rate * 8.0));
            juce::Random rnd (7);
            float lp = 0.0f;
            for (int i = 0; i < b.getNumSamples(); ++i)
            {
                const double t = i / rate;
                const double word = std::fmod (t, 2.0) < 1.6 ? 1.0 : 0.0;          // slowa i przerwy
                const double syl = 0.5 - 0.5 * std::cos (2.0 * juce::MathConstants<double>::pi * 4.0 * t);
                const double f0 = 140.0 + 25.0 * std::sin (2.0 * juce::MathConstants<double>::pi * 0.7 * t);
                double v = 0.0;
                for (int h = 1; h <= 8; ++h) v += std::sin (2.0 * juce::MathConstants<double>::pi * f0 * h * t) / (h * h * 0.6 + 0.4);
                lp += 0.05f * ((rnd.nextFloat() * 2.0f - 1.0f) - lp);
                const bool lead = t < 1.0;                                            // sekunda ciszy na poczatek (do wyciecia)
                b.setSample (0, i, lead ? 0.002f * lp : (float) (0.18 * word * syl * v + 0.01 * lp));
            }
            juce::WavAudioFormat wav;
            auto stream = std::make_unique<juce::FileOutputStream> (f);
            if (stream->openedOk())
                if (auto out = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (stream.get(), rate, 1, 24, {}, 0)))
                {
                    stream.release();   // pisarz wlada strumieniem
                    out->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
                }
        }
        if (inPrompter) showPrompter (false);
        preparation = false;
        openReview (f, false, true);
    }

    juce::File sessionFolder;
    std::unique_ptr<WizardComponent> wizard;
    std::unique_ptr<PrompterComponent> prompter;
    juce::TextButton prompterButton, otherTextButton, checkButton;
    juce::TextButton forgetProfileButton;     ///< "Usun wzorzec" w Mikrofon i sprzet
    bool inPrompter = false;

    /** Wczytuje tekst i przelacza ekran na prompter.

        Prompter nie jest osobnym trybem nagrywania — nagrywa dokladnie to samo
        i tak samo. Jest innym widokiem TEGO SAMEGO nagrania, bo czlowiek, ktory
        czyta, potrzebuje na ekranie czego innego niz ten, ktory mowi z glowy. */
    void openScript()
    {
        chooser = std::make_unique<juce::FileChooser> (
            PL ("Wybierz plik z tekstem"), settings.lastScript(), "*.txt");

        chooser->launchAsync (juce::FileBrowserComponent::openMode
                            | juce::FileBrowserComponent::canSelectFiles,
            [this] (const juce::FileChooser& fc)
            {
                const auto f = fc.getResult();
                if (! f.existsAsFile()) return;

                loadScript (f);
            });
    }

    /** Plik muzyczny wybiera się dopiero w Przygotowaniu po wskazaniu tego trybu. */
    void chooseBacking()
    {
        chooser = std::make_unique<juce::FileChooser> (PL ("Wybierz podkład muzyczny"),
            backingFile.existsAsFile() ? backingFile : sessionFolder, "*.mp3;*.wav;*.flac;*.aif;*.aiff;*.ogg");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [safe = juce::Component::SafePointer<MainComponent> (this)] (const juce::FileChooser& fc)
            {
                const auto f = fc.getResult();
                if (safe == nullptr || ! f.existsAsFile()) return;
                juce::AudioFormatManager formats;
                formats.registerBasicFormats();
                std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (f));
                if (reader == nullptr || reader->sampleRate <= 0.0)
                {
                    juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon, PL ("Podkład"),
                        PL ("Nie umiem otworzyć „") + f.getFileName() + PL ("”. Wybierz WAV, MP3, FLAC albo AIFF."));
                    return;
                }
                safe->backingFile = f;
                safe->preloadBacking();
                safe->resized(); safe->repaint();
            });
    }

    /** Otwiera ostatni tekst jednym klikniecem.

        Szukanie tego samego pliku w okienku przed kazdym nagraniem to kilka
        sekund i trzy decyzje w chwili, w ktorej czlowiek ma w glowie tekst, a
        nie drzewo katalogow. Przycisk pokazuje nazwe, wiec nie trzeba pamietac,
        co sie otworzy; "inny…" stoi obok dla kazdego innego razu. */
    void openLastOrChoose()
    {
        const auto f = settings.lastScript();

        if (f.existsAsFile())
        {
            loadScript (f);
            return;
        }

        openScript();
    }

    void loadScript (const juce::File& f)
    {
        ensurePrompter();
        scriptInput.setText (f.loadFileAsString());
        prompter->load (scriptInput.getText());
        settings.setLastScript (f);
        updatePrompterButton();
        if (!preparation) showPrompter (true);
        else { resized(); repaint(); }
    }

    void ensurePrompter()
    {
        if (prompter == nullptr)
        {
            prompter = std::make_unique<PrompterComponent> (recorder, settings);
            prompter->onClose = [this] { if (correctionMode) cancelReplacement(); else showPrompter (false); };
            prompter->setSpeech (&speech);
            prompter->onStopRequest = [this] { stopRequested(); };
            prompter->onStartStop = [this] { startStop(); };
            addChildComponent (*prompter);
        }
    }

    void updatePrompterButton()
    {
        const auto f = settings.lastScript();

        prompterButton.setButtonText (f.existsAsFile() ? PL ("Czytaj: ") + f.getFileName()
                                                       : PL ("Otwórz tekst do czytania"));
    }

    void showPrompter (bool on)
    {
        inPrompter = on;

        if (prompter != nullptr)
        {
            prompter->setVisible (on);

            if (on) { zs::trace ("prompter: begin"); prompter->begin (recorder.currentSampleRate()); zs::trace ("prompter: po begin"); }
            else    prompter->end();
        }

        lamp.setVisible (! on);
        meter.setVisible (! on);
        folderButton.setVisible (! on);
        okButton.setVisible (! on);
        events.setVisible (! on);
        status.setVisible (! on);
        prompterButton.setVisible (! on);
        checkButton.setVisible (! on);
        otherTextButton.setVisible (! on && settings.lastScript().existsAsFile());

        if (selector != nullptr) selector->setVisible (! on);

        refreshHomeVisibility();
        resized();
        repaint();
    }
    //==========================================================================
    /** Ekran po nagraniu. Powstaje przy pierwszym nagraniu i juz zostaje —
        wczytanie nowego materialu jest tansze niz budowanie okna od nowa. */
    /** Nagrania przerwane awaria (zostal znacznik ".nagrywanie"): naprawa
        naglowka (WavRepair.h) i propozycja otwarcia najnowszego. */
    void recoverInterrupted()
    {
        if (! sessionFolder.isDirectory()) return;
        double secs = 0.0;
        for (const auto& marker : sessionFolder.findChildFiles (juce::File::findFiles, true, "*.wav.nagrywanie"))
        {
            const auto wav = marker.getSiblingFile (marker.getFileNameWithoutExtension());
            const auto r = wav.existsAsFile() ? wavio::repairHeader (wav.getFullPathName().toStdString()) : wavio::RepairResult {};
            marker.deleteFile();
            if (! r.ok || r.seconds < 0.5) continue;
            append (PL ("--- odzyskane nagranie: ") + wav.getFileName() + " (" + juce::String (r.seconds, 1) + " s)");
            // nagranie z tekstem: R i miejsce w tekscie z dziennika (audyt 14.10)
            const auto j = zs::recoverJournal (wav);
            if (j.error.isNotEmpty()) append (PL ("--- dziennik nagrania: ") + j.error);
            if (recovered == juce::File() || wav.getLastModificationTime() > recovered.getLastModificationTime())
            { recovered = wav; secs = r.seconds; recoveredLine = j.lastLine; recoveredProposals = j.proposals; }
        }
        recoveredSeconds = secs;
    }

    void offerRecovered()
    {
        const auto wav = recovered;
        recovered = juce::File();
        const int s = (int) recoveredSeconds;
        juce::AlertWindow::showOkCancelBox (juce::AlertWindow::QuestionIcon, PL ("Odzyskane nagranie"),
            PL ("Program zamknął się w trakcie nagrania. Odzyskałem nagranie „") + wav.getFileNameWithoutExtension()
              + PL ("” (") + juce::String (s / 60) + ":" + juce::String (s % 60).paddedLeft ('0', 2)
              + PL (") — leży w folderze nagrań.")
              + (recoveredLine.isNotEmpty() ? PL ("\n\nCzytanie urwało się na wersie: „") + recoveredLine + PL ("”.") : juce::String())
              + (recoveredProposals > 0 ? PL ("\nPowtórzone wersy (") + juce::String (recoveredProposals)
                                          + PL (") czekają na decyzję po wczytaniu nagrania.") : juce::String())
              + PL ("\n\nOtworzyć je teraz do odsłuchu?"),
            PL ("Otwórz"), PL ("Później"), this,
            juce::ModalCallbackFunction::create ([safe = juce::Component::SafePointer<MainComponent> (this), wav] (int result)
            {
                if (safe == nullptr) return;
                if (result == 1 && wav.existsAsFile()) safe->openReview (wav, false, true);
                else if (safe->inStart && safe->settings.tutorialRunning()) safe->offerTutorialResume();   // dwa okna naraz zaslanialy sie
            }));
    }

    void openReview (const juce::File& wavFile, bool waitForIt = false, bool fromDisk = false)
    {
        if (! wavFile.existsAsFile())
        {
            append (PL ("--- nie ma czego ocenić: plik nie powstał"));
            return;
        }

        if (review == nullptr)
        {
            review = std::make_unique<ReviewComponent> (recorder);
            review->onClose = [this] { zs::trace ("Gotowe: nowe podejscie"); closeReview(); zs::trace ("Gotowe: z powrotem na nagraniu"); };
            review->onReplaceSelection = [this] (double from, double to, const std::vector<float>& audio, double rate)
            { beginReplacement (from, to, audio, rate); };
            review->onUndoReplacement = [this] { undoReplacement(); };
            // "Nowy projekt" z ekranu Gotowe (Adrian 25.10): porzucic projekt i zaczac inny
            review->onNewProject = [this]
            {
                zs::trace ("Gotowe: nowy projekt");
                closeReview();
                if (inPrompter) showPrompter (false);
                preparation = true; settingsOpen = false; detailsOpen = false;
                showStart (true);
                zs::trace ("Gotowe: ekran startowy");
            };
            review->onGoToPreparation = [this]
            {
                closeReview();
                if (preparationButton.onClick) preparationButton.onClick();
            };
            review->onGoToStart = [this] { showStart (true); };
            review->onOpenHelp = [this] (int step) { openHelp (step); };
            review->onToggleAssistant = [this] (bool on) { setAssistant (on); };
            review->setAssistantOn (settings.assistantOn());
            review->onOpenSettings = [this] {
                settingsReturnToReview = true;
                showReview (false);
                settingsOpen = true;
                refreshHomeVisibility(); resized(); repaint();
            };
            addAndMakeVisible (*review);
        }

        preparation = false;
        reviewCameFromPrompter = inPrompter;

        if (inPrompter)
            showPrompter (false);

        review->setRecordingDamaged((!fromDisk && recorder.recordingDamaged()) || wavFile.getSiblingFile(wavFile.getFileName()+".problem.txt").existsAsFile());
        review->setRoom (settings.roomCheck());
        review->authorProvider = [this] { return settings.author(); };
        review->setVoiceProfile (mix::VoiceProfile::fromText (settings.voiceProfile().toStdString()));
        review->onRememberProfile = [this] (const juce::String& t) { settings.setVoiceProfile (t); repaint(); };
        review->load (wavFile, takeEvents, ! fromDisk, waitForIt);
        showReview (true);
    }

    void closeReview()
    {
        zs::trace ("closeReview: chowam odsluch");
        showReview (false);
        zs::trace ("closeReview: odsluch schowany");

        // Wracamy tam, skad przyszlismy. Czlowiek, ktory czytal z promptera,
        // chce czytac dalej od tego samego miejsca — a nie szukac przycisku
        // promptera po raz drugi.
        if (reviewCameFromPrompter && prompter != nullptr)
        {
            showPrompter (true);
            zs::trace ("closeReview: prompter pokazany");
        }
        else
            lamp.setState (0, PL ("Gotowy — kliknij Nagraj."), true);
    }

    void showReview (bool on)
    {
        inReview = on;

        if (review != nullptr)
        {
            review->setVisible (on);

            if (on) review->begin();
            else    review->end();
        }

        if (on)
        {
            lamp.setVisible (false);
            meter.setVisible (false);
            recButton.setVisible (false);
            folderButton.setVisible (false);
            okButton.setVisible (false);
            events.setVisible (false);
            status.setVisible (false);
            prompterButton.setVisible (false);
            otherTextButton.setVisible (false);
            checkButton.setVisible (false);

            if (selector != nullptr) selector->setVisible (false);
        }
        else if (! reviewCameFromPrompter)
        {
            showRecordingUi (true);
        }

        refreshHomeVisibility();
        resized();
        repaint();
    }

    bool inWizard = true, wizardStarted = false;
    std::unique_ptr<StartComponent> startScreen;
    juce::File backingFile;               ///< podklad muzyczny projektu (pusty = sam glos)
    bool previewBackingEnabled = false;
    juce::String previewBackingName;
    double previewBackingDuration = 0.0, previewBackingPosition = 0.0;
    juce::String loadedBackingKey;        ///< sciezka@czestotliwosc tego, co siedzi w Recorderze
    std::vector<float> backingEnvelope;   ///< obwiednia promptera, liczona poza callbackiem
    bool inStart = false, preparationAfterWizard = false, wizardReturnToStart = false, hardwareCheckedThisSession = false;
    bool startWithPrompter = true, startWithMusic = false;

    /** Nazwa urzadzenia MIKROFONU. AudioIODevice::getName() na Windows (WASAPI,
        DirectSound) to nazwa wyjscia, gdy wejscie i wyjscie sa rozne — Adrian
        25.10 widzial "FxSound" (domyslne sluchawki) zamiast SSL2. */
    juce::String inputDeviceName()
    {
        juce::AudioDeviceManager::AudioDeviceSetup setup;
        deviceManager.getAudioDeviceSetup (setup);
        if (setup.inputDeviceName.isNotEmpty()) return setup.inputDeviceName;
        auto* dev = deviceManager.getCurrentAudioDevice();
        return dev != nullptr ? dev->getName() : juce::String();
    }

    /** Każdy nowy projekt przechodzi przez Przygotowanie. */
    void afterStartChoice()
    {
        settingsOpen = false; detailsOpen = false;
        preparation = true;
        preparationButton.setVisible (false);
        refreshHomeVisibility(); resized(); repaint();
    }

    /** Podklad wczytywany w tle zaraz po Starcie, nie po Nagraj: dekodowanie
        MP3 i przeliczenie czestotliwosci 3-4 minut muzyki to kilka sekund,
        ktore zamrazaly okno w chwili nagrania (Adrian 25.10). */
    struct BackingPreload
    {
        juce::String key, error;
        zs::BackingTrack track;
        std::atomic<bool> done { false };
        std::atomic<bool> cancelled { false };   ///< nowszy plik albo projekt: wyniku nie uzywac
    };
    std::shared_ptr<BackingPreload> backingPreload;
    bool startAfterBacking = false;       ///< Nagraj klikniete w trakcie wczytywania
    bool replacementAfterBacking = false; ///< "Nagraj poprawke" klikniete w trakcie wczytywania
    juce::ThreadPool backingPool { 1 };

    juce::String currentBackingKey()
    {
        const double rate = recorder.currentSampleRate();
        if (backingFile == juce::File() || rate <= 0.0) return {};
        return backingFile.getFullPathName() + "@" + juce::String (rate);
    }

    /** Trwa wczytywanie podkladu, ktory jest teraz wybrany. */
    bool backingLoading()
    {
        return backingPreload != nullptr && ! backingPreload->done.load()
               && ! backingPreload->cancelled.load() && backingPreload->key == currentBackingKey();
    }

    /** Przycisk Nagraj zablokowany i napis na lampce, dopoki muzyka sie wczytuje. */
    void refreshBackingUi()
    {
        const bool loading = backingLoading() && ! recorder.isRecording();
        recButton.setEnabled (! loading);
        if (loading) lamp.setState (0, PL ("Wczytuję muzykę…"), true);
        repaint();
    }

    /** Watek okna, po zakonczeniu pracy w tle (callAsync). */
    void onBackingLoaded (const std::shared_ptr<BackingPreload>& job)
    {
        zs::trace ("Podklad: koniec wczytywania " + job->key
                   + (job->error.isNotEmpty() ? " BLAD: " + job->error : juce::String())
                   + (job->cancelled.load() || job != backingPreload ? " (anulowane)" : ""));
        if (job != backingPreload || job->cancelled.load()) { refreshBackingUi(); return; }
        const bool start = startAfterBacking;
        startAfterBacking = false;
        refreshBackingUi();
        if (start && job->key == currentBackingKey() && ! recorder.isRecording()
            && ! inReview && ! correctionMode)
            startRecording();
        const bool replacement = replacementAfterBacking;
        replacementAfterBacking = false;
        if (replacement && correctionMode && job->key == currentBackingKey() && ! recorder.isRecording())
            startReplacement();
    }

    void preloadBacking()
    {
        const double rate = recorder.currentSampleRate();
        if (backingFile == juce::File() || rate <= 0.0) return;
        const auto key = backingFile.getFullPathName() + "@" + juce::String (rate);
        if ((key == loadedBackingKey && recorder.hasBacking()) || (backingPreload != nullptr && backingPreload->key == key)) return;
        if (backingPreload != nullptr) backingPreload->cancelled.store (true);   // stary plik: wynik do kosza
        startAfterBacking = false;
        auto job = std::make_shared<BackingPreload>();
        job->key = key;
        backingPreload = job;
        zs::trace ("Podklad: start wczytywania " + key);
        backingPool.addJob ([job, file = backingFile, rate,
                             safe = juce::Component::SafePointer<MainComponent> (this)]
        {
            if (! job->cancelled.load())   // w kolejce za starym plikiem: nie dekoduj na darmo
                job->error = job->track.load (file, rate);
            job->done.store (true);
            juce::MessageManager::callAsync ([safe, job]
            {
                if (auto* self = safe.getComponent()) self->onBackingLoaded (job);
            });
        });
        refreshBackingUi();
    }
    bool inReview = false, reviewCameFromPrompter = false;
    bool closeAsked = false;              ///< okno "czy zamknac" juz pokazane
    std::unique_ptr<ReviewComponent> review;
    std::vector<tw::Event> takeEvents;
    std::vector<zs::doubt::LampMark> lampLive;   ///< zmiany lampki w biezacym nagraniu
    int lampLiveState = 0;

    /** <nagranie>.lampka.txt (Doubts.h). Czasy na czas pliku po wycieciach po R. */
    void saveLampMarks (const juce::File& wav, const std::vector<tw::Removal>& plan)
    {
        auto marks = std::exchange (lampLive, {});
        lampLiveState = 0;
        const auto f = wav.getSiblingFile (wav.getFileNameWithoutExtension() + ".lampka.txt");
        if (marks.empty()) { f.deleteFile(); return; }
        if (! plan.empty()) { tw::Punch p; for (auto& m : marks) m.sec = p.remap (m.sec, plan); }
        f.replaceWithText (juce::String::fromUTF8 (zs::doubt::lampToText (marks).c_str()), false, false, "\n");
    }
    zs::LampLogic logic;
    float  peakHold  = 0.0f;
    tw::Kind lastKind = tw::Kind::Clipping;
    double lastTime  = -100.0;
    int    repeatCount = 0;
    int    lastLineStart = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
