# Zielone światło: zlecenie testów dla ChatGPT (grudzień 2026)

Wklej ChatGPT cały ten plik. Zawiera wszystko, czego potrzebuje do testów.

## 1. Twoja rola
Jesteś niezależnym testerem programu „Zielone światło”, dawniej rozwijanego z Claude. Masz znaleźć wszystko, co jeszcze nie działa albo myli użytkownika, zanim wydamy wersję 1.0.

- **Bądź krytyczny.** Pochwały są niepotrzebne, liczą się konkretne błędy.
- **Kodu nie zmieniasz.** Tylko testujesz i piszesz raport. Jeśli chcesz zaproponować poprawkę, opisz ją w raporcie albo zrób osobną gałąź `codex/test-<temat>` bez scalania.
- **Język:** pisz do Adriana (właściciela) po polsku i prosto. Nie jest programistą.
- **Bezpieczeństwo:** nigdy nie wklejaj do czatu ani do kodu kluczy API ani tokenów.

## 2. Co to za program
- **Technologia:** program na Windows w C++17 i JUCE 7.0.12. Jeden plik .exe i instalator NSIS.
- **Dla kogo:** do nagrywania podcastu głosowego przez osobę, która nie zna się na dźwięku.
- **Kroki:**
  1. **Przygotowanie:** nazwa odcinka, tekst do promptera albo nagranie bez tekstu, opcjonalnie muzyka w tle, kreator sprawdzenia sprzętu.
  2. **Nagranie:**
     - karta „Przed nagraniem” z przyciskiem „Sprawdź ciszę”;
     - prompter z rozpoznawaniem mowy (Vosk, polski);
     - pauza, a potem kliknięcie wersu i „Nagraj od linii”;
     - R robi pauzę na początku wersu;
     - „Zakończ nagranie”.
  3. **Posłuchaj i popraw:** na surowym nagraniu przed miksem.
     - przeciągnięcie po fali zaznacza fragment, którego brzegi przesuwasz niebieskimi uchwytami;
     - przyciski: Wytnij (z podkładem: Wycisz), Nagraj poprawkę, Cofnij;
     - pomarańczowe i czerwone znaczniki wątpliwości;
     - automatyczne przycinanie ciszy na początku i końcu.
  4. **Miks:**
     - próbka 15 s;
     - brzmienia Delikatny, Studyjny, Mocny, przełącznik „Przed miksem | Po miksie”;
     - usuwanie tła AI (RNNoise);
     - „Akceptuję — miksuj całość”, które od razu zapisuje.
  5. **Gotowe:**
     - pliki WAV i MP3 w folderze „Gotowe odcinki”, nazwane jak odcinek;
     - tagi ID3;
     - przyciski „Kopiuj ścieżkę”, „Nagraj od nowa”, „Nowy odcinek”.
- **Dodatkowo:** Pomoc (F1), przełącznik „Asystent” z dymkami, samouczek na nagraniu próbnym.
- **Głośność wyniku:** −16 LUFS, plik stereo, szczyt ≤ −1 dBTP.

## 3. Którą wersję testujesz (ważne)
- **Repo:** `adrianpawlak79-rgb/podcaster`.
- **Wersja kandydująca do 1.0:** gałąź `claude/posluchaj-calosci`, commit `6660283`, w programie wersja 1.0.0.
- **Uwaga: `main` NIE jest aktualny.** Na `main` scalono wcześniej (#159) starszy stan tej gałęzi, w którym „Posłuchaj całości” było po miksie. Na gałęzi jest jeszcze 13 commitów, m.in.:
  - kolejność kroków z odsłuchem przed miksem;
  - poprawka stereo;
  - karta „Przed nagraniem”;
  - poprawki AI;
  - nowy ekran Gotowe;
  - wersja 1.0.0.

  Testuj więc gałąź, nie `main`.
- **Instalator tej wersji:** GitHub Actions → workflow „Instalator”, przebieg nr 90 (id 46281477471) → Artifacts → „instalator”. Jeśli wygasł, uruchom workflow ręcznie („Run workflow”) na gałęzi `claude/posluchaj-calosci`.

## 4. Jak budować i testować
- **Zasady repo:** `AGENTS.md` (CRLF w części plików, commity po polsku, tryby podglądu ekranów).
- **Build:**
  - Linux: `cmake -B build -DZS_JUCE_PATH=<JUCE 7.0.12> && cmake --build build --target ZieloneSwiatlo`;
  - Windows: MinGW (`-DCMAKE_TOOLCHAIN_FILE=mingw-toolchain.cmake`) albo instalator z Actions.
- **Testy bez karty dźwiękowej:** `bash Tests/ci.sh`, musi dać 0 (dziś 49/49).
- **Testy JUCE:** `bash Tests/juce-testy.sh <build>` (dziś 4/4).
- **Podgląd ekranów bez mikrofonu:** `"Zielone swiatlo" --preview-ui plik.png <tryb> [Tests/t2.wav]`. Lista trybów jest w `AGENTS.md`, dopisek `-small` daje okno 960×640.
  - Tryby `review`, `edit`, `tor`, `done` i `posluchaj*` uruchamiaj z `t2.wav`.
  - Pozostałe tryby uruchamiaj bez pliku.
  - Tryb `done` tworzy w `Tests/` folder „Gotowe odcinki” i plik `t2.gotowe.txt`. Usuń je po teście.
- **Uwaga:** w podglądzie plik nazywa się „t2”, bo bierze nazwę z pliku testowego. To nie jest błąd programu.

## 5. Co już wiemy (nie zgłaszaj ponownie, chyba że to potwierdzasz albo masz nowe szczegóły)
Dwie rundy audytu zespołu (29–30.11): `Docs/zespol/audyt/` i `Docs/zespol/audyt2/` na gałęzi `claude/zespol`.

Znane i jeszcze nienaprawione:
1. **Czerwona linia w nagraniu poprawki** nie przesuwa się kliknięciem w wers ani w falę. Powinna. Sprawdź to szczególnie.
2. **W trakcie nagrywania poprawki:**
   - brak „Anuluj poprawkę”;
   - zbędny przycisk „Pauza”;
   - licznik REC w oknie „Czy wstawić poprawkę?”.
3. **Poprawka po zapisie odcinka:**
   - po cichu przenosi gotowy plik do „surowe”;
   - kolejne zapisy tworzą „(2)”, „(3)” zamiast nadpisać plik.
4. **„Zostaw oryginał”** zostawia plik `.dziennik.txt`.
5. **„Nagraj od nowa” po poprawce** otwiera tryb bez promptera.
6. **Przycinanie ciszy** może uciąć bardzo ciche ostatnie zdanie (próg 12 dB).
7. **Poprawka z mikrofonu nagrywającego tylko na jednym kanale** wchodzi 6 dB ciszej.
8. **Napis „Podkład: do słuchawek”** sugeruje, że muzyki nie będzie w pliku. Lista „Co zrobił miks” jest za długa.
9. **Drobne:** dwa przyciski przy ostrzeżeniu o hałasie, „Esc — wróć do nagrania”, brak podświetlenia ostatniego kroku na ekranie Gotowe, „mów ok. dłoń od mikrofonu”, „wzorzec” zamiast „brzmienie”.

## 6. Co przetestować
**A. Scenariusze krok po kroku** (na Windows, jeśli masz; inaczej na podglądach i w kodzie):
1. **Pierwsze uruchomienie:** logo JUCE, powitanie, samouczek do końca, czy samouczek przywraca wybory.
2. **Sam głos z prompterem, ok. 2 min:**
   - karta „Przed nagraniem” i „Sprawdź ciszę” przy cichym pokoju i przy włączonym TV;
   - 3× pauza i „Nagraj od linii”, 2× R;
   - czy okno cały czas reaguje.
3. **Posłuchaj i popraw:**
   - wytnij, cofnij, zaznacz fragment, „Nagraj poprawkę”;
   - przesunięcie czerwonej linii (patrz znany błąd 1), „Wstaw poprawkę”, „Zostaw oryginał”, „Anuluj”;
   - znaczniki wątpliwości: Zostaw, Wytnij, Nagraj poprawkę.
4. **Miks:**
   - próbka, trzy brzmienia, Przed/Po;
   - zaawansowane: kafel „Usuwanie tła (AI)”, „Przywróć ustawienia domyślne”;
   - „Akceptuję — miksuj całość”, zapis.
5. **Gotowe:**
   - werdykt;
   - MP3 i WAV w „Gotowe odcinki” z nazwą odcinka;
   - tagi MP3 (Właściwości → Szczegóły: tytuł, autor z Ustawień);
   - „Kopiuj ścieżkę”, „Nagraj od nowa” 3× pod rząd, „Nowy odcinek”.
6. **Bez promptera:** nagranie, poprawka fragmentu.
7. **Z podkładem MP3 (kilka minut):**
   - czy okno nie stanie przy wczytywaniu;
   - poprawka zgodna z muzyką;
   - Wycisz zamiast Wytnij;
   - muzyka po głosie: ok. 8 s z łagodnym wyciszeniem;
   - poziomy Ciszej, Średnio, Głośniej.
8. **Odporność:**
   - zamknięcie okna w trakcie nagrania i w trakcie miksu;
   - zabicie procesu w trakcie nagrania, a potem odzysk przy następnym starcie;
   - długie nagranie (30–60 min): czas miksu, czy próbka 15 s jest szybka;
   - brak mikrofonu albo odłączenie USB w trakcie.
9. **Okno 960×640 i skalowanie Windows 125/150%:** ucięcia, nachodzenie elementów.
10. **Instalacja i deinstalacja:** SmartScreen, czy nagrania zostają po deinstalacji, `%APPDATA%\Zielone swiatlo\slad.txt`.

**B. Przegląd kodu,** wybiórczo, najbardziej ryzykowne miejsca:
- `Source/PunchFile.h`: podmiana fragmentu, `conformTake`;
- `Source/ReviewComponent.h`: zapis zmian, `commitEditsToDisk`, cofanie;
- `Source/FinishedFiles.h`;
- `Source/QuietCheck.h`;
- `Source/DSP/Mix/Decide.h`: próg AI 42 dB, `edgeSilence`;
- `ThirdParty/rnnoise/src/denoise.c`: `zs_rnnoise_tune`;
- wątki w `MainComponent.h`: wczytywanie podkładu w tle, asystent, samouczek.

**C. Oczami laika:** przejdź program jak osoba, która pierwszy raz nagrywa podcast. Co jest niejasne, co straszy, gdzie nie wiadomo, co dalej.

## 7. Raport
- **Plik:** `Docs/testy-chatgpt/raport-<data>.md`, na osobnej gałęzi `codex/raport-testow`. Zrzuty dołącz w `Docs/testy-chatgpt/zrzuty/`.
- **Na początku raportu:**
  - werdykt: GOTOWE DO WYDANIA / GOTOWE PO POPRAWKACH / NIEGOTOWE;
  - ocena 0–10.
- **Lista błędów** od najważniejszego. Dla każdego:
  - ekran;
  - kroki;
  - co się stało;
  - co powinno się stać;
  - dowód (zrzut, `plik:linia`, pomiar);
  - waga: bloker / ważne / drobne.
- **Na końcu:**
  - czego nie dało się sprawdzić i dlaczego;
  - krótkie podsumowanie dla Adriana, w 5 zdaniach, prostym językiem.
