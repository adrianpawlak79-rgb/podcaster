# QA — audyt przed 1.0 (29.11.2026), gałąź `claude/posluchaj-calosci` (b9dd0cd)

## 1. Werdykt: GOTOWE PO POPRAWKACH
Testy są zielone, a nagranie nigdy nie przepadło. Jednak „Nagraj poprawkę” po przycięciu ciszy albo cięciu odrzuca poprawkę, gdy wejście jest stereo. Zostawia wtedy osierocony plik i pokazuje sprzeczne komunikaty.

## 2. Ocena: 7/10
Ocena z 27.11 nie jest dostępna w worktree. Na oko: przepływ jest prostszy, testów jest więcej, ale doszła nowa ścieżka zapisu (commitEditsToDisk), która zmienia format pliku.

**Testy:**
- `Tests/ci.sh`: 46/46 przechodzi, EXIT 0. Uwaga: `prosody-test` wykonuje 0 sprawdzeń.
- `Tests/juce-testy.sh /tmp/qa-build` (zbudowane z -j2): wszystkie 4 przechodzą (UstawieniaTest, PunchPlikTest, CieciaPanelTest, RuntimeTest).

## 3. Blokery
**B1. Poprawka odrzucona: „poprawka ma inne parametry dźwięku niż nagranie”.** Waga: wysoka.
- **Kroki:** wejście PulseAudio „Automatycznie (1 lub 2)”, źródło stereo z mową w obu kanałach. Nagranie → koniec (program sam przycina ciszę 2,3 s + 4,5 s) → zaznaczenie → Nagraj poprawkę → mowa → spacja → Wstaw poprawkę.
- **Wynik:** okno „Nie podmieniono fragmentu” (zrzut `zrzuty/qa-poprawka-odrzucona.png`).
  - Plik poprawki ma 2 kanały, 32-bit (ffprobe).
  - Plik główny po `commitEditsToDisk` ma 1 kanał, 24-bit.
  - Recorder wybiera mono albo stereo przy każdym starcie (`Source/Recorder.h:57-58`, `bothChannelsLive`).
  - `commitEditsToDisk` zawsze zapisuje mono (`Source/ReviewComponent.h:2222`).
  - `replaceRecordedRange` porównuje liczbę kanałów i się poddaje (`Source/PunchFile.h:238-239`).
  - Przycięcie ciszy działa prawie zawsze, więc commit przed poprawką też jest prawie zawsze.
- **Oczekiwane:** poprawka wstawiona.
- **Propozycja:** w `replaceRecordedRange` zmiksować poprawkę do liczby kanałów oryginału (do mono). Druga możliwość: na czas poprawki wymusić w Recorderze liczbę kanałów oryginału. Do tego test w PunchPlikTest: oryginał mono + poprawka stereo.

## 4. Ważne, nieblokujące
- **W1. Odrzucona poprawka zostaje na dysku jako osobne nagranie.**
  - Po B1 „Test QA poprawka_….wav” leży w folderze nagrań i widnieje w „Ostatnich nagraniach” jako „bez miksu” (`zrzuty/qa-sierota-poprawka.png`).
  - Gałąź błędu w `Source/MainComponent.h:2075-2080` nie sprząta pliku. Ścieżka anulowania sprząta (`:2099-2100`).
  - **Propozycja:** przenieść plik do „surowe” albo usunąć.
- **W2. `commitEditsToDisk` obniża format pliku.**
  - Oryginał 32-bit float jest nadpisywany jako 24-bit PCM (`Source/ReviewComponent.h:2222`).
  - Próbki powyżej 0 dBFS są obcinane, a kanał stereo przepada (zob. B1).
  - Oryginał trafia do „surowe”, więc nie jest to utrata danych, tylko jakości. **Propozycja:** zapisywać w formacie wczytanego pliku.
- **W3. Samouczek nie przywraca wyborów użytkownika.**
  - `beginTutorial` ustawia `startWithPrompter=true`, `startWithMusic=false`, `backingFile=File()` (`Source/MainComponent.h:968`).
  - `endTutorial` przywraca tylko nazwę i tekst (`:1003-1008`, struktura `:2831`). Wybrany wcześniej podkład i tryb giną.
  - Projekt próbny „Mój pierwszy odcinek (próba)” zostaje na dysku. Nic go nie usuwa ani nie oznacza.
- **W4. Cofnij po zapisie zmian na dysk.**
  - `commitEditsToDisk` czyści `editLog` (`:2254`), ale nie czyści `undoStack`.
  - Gdy poprawka się nie odbędzie, np. przez błąd B1, a potem użytkownik kliknie „Cofnij”, w pamięci wraca stara wersja. `editLog.resize(u.logSize)` (`:2148`) dopisuje wtedy puste wpisy (0,0).
  - Przy następnym zapisie `.wersy.txt` (już przesunięty) nie zostanie cofnięty, więc czasy wersów rozjadą się z plikiem. Do potwierdzenia testem.
  - **Propozycja:** czyścić `undoStack` w `commitEditsToDisk`.
- **W5. Sprzeczne komunikaty po nieudanej poprawce.**
  - Nad falą: „Nowy fragment wstawiony. Posłuchaj szwów”, choć nic nie wstawiono (`ReviewComponent.h:680` + `reopenAfterReplacement`).
  - W oknie dialogowym polskie znaki są zepsute („dÅºwiÄ ku”): `result.error` to literał UTF-8 bez `fromUTF8`/`PL` (`PunchFile.h:239`, wyświetlany w `MainComponent.h:2079`). Pozostałe błędy z PunchFile mają ten sam problem.

## 5. Drobne
- **Licznik po poprawce:** w oknie „Czy wstawić poprawkę?” pokazuje „00:22 ● REC”, a pod nim „Zatrzymane” (`zrzuty/qa-poprawka-licznik-rec.png`).
- **Ekran Gotowe:** „Posłuchaj 9 miejsc na osi … — nie wymagają poprawki”. Zdanie jest wewnętrznie sprzeczne.
- **Brak promptera:** „Powtórz wers” i R są nieaktywne bez promptera. Pomoc nie mówi, jak w tym trybie zrobić R. Mowa o pomocy dostępnej na ekranie nagrania.
- **Zapis `.wersy.txt`:** `commitEditsToDisk` gubi nagłówek „# wyciete poprzednie wersje …” w przepisanym pliku.
- **Cofnięcie poprawki:** `undoReplacement` nie przywraca `.lampka.txt` (lista sufiksów `MainComponent.h:2143`).
- **Wątki:** ocenione jako poprawne.
  - `renderBed` czyta `review.rawAudio()` w drugim wątku. Miks i joby wykluczają się przez `canEdit`/`isThreadRunning`.
  - `load()` czeka na wątek (`:543-545`). Nie znalazłem wyścigu z danymi ekranu.
  - `musicLufs` jest resetowane w `load` (`:565`).

## 6. Przebieg w aplikacji
Środowisko: Xvfb :223, PulseAudio null-sink, espeak-ng, xdotool, około 20 min.

**Działa:**
- nagranie → pauza → klik w falę → Nagraj od linii (oryginał trafia do „surowe”);
- zakończenie → automatyczne przycięcie ciszy z komunikatem i „Cofnij”;
- Wytnij 5,2 s → Cofnij (stan wraca, licznik wątpliwości wraca z 9 do 11);
- Miks (próbka 15 s → akceptacja całości), zapis WAV −16 LUFS;
- Nowy projekt czyści nazwę;
- czasy `.wersy.txt` przesunięte o przyciętą ciszę: 9,59 → 7,25 s, poprawnie.

**Nie działa:** poprawka (B1).

## 7. Czego nie sprawdziłem
- Przesunięcia czerwonej linii przed poprawką: klik w falę nie przesunął widocznie linii. Nie ustaliłem, czy to błąd, czy zły punkt kliknięcia.
- Cofnięcia poprawki: z powodu B1 nie powstała żadna poprawka.
- Nagrania z podkładem (wyciszanie, wczytywanie muzyki w tle).
- Pełnego samouczka z mikrofonem.
- Odzysku po awarii.
- MP3: na Linuksie z założenia nie działa.
