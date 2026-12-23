# Zasady pracy w tym repo (dla ChatGPT/Codex, Claude i człowieka)

Ten plik czytają wszyscy, którzy tu pracują. `CLAUDE.md` odsyła do niego.

## Co to jest
Zielone światło: Windows, C++17 + JUCE 7. Lampka nagrania, prompter, miks z głosu. Opis i założenia: `0-PRZECZYTAJ-NAJPIERW.md`.

## Twarde ograniczenia (nie do negocjacji)
- Całe DSP jest napisane od zera w nagłówkach w `Source/DSP/`. Żadnych zewnętrznych bibliotek DSP, żadnych SDK wtyczek. Jedyna zależność to JUCE. Wyjątek do omówienia: Vosk (rozpoznawanie mowy w prompterze), tylko jako osobna DLL obok .exe. Drugi wyjatek (decyzja wlasciciela, listopad 2026): RNNoise (BSD-3) do "Usuwania tla (AI)" — kod C i model w `ThirdParty/rnnoise/`, statycznie w .exe (`CMakeLists.txt`, testy: `Tests/rnnoise-lib.sh`), licencja w `LICENCJE.txt` (`Tools/instalator.sh`). Nowe zewnetrzne biblioteki tylko za zgoda wlasciciela.
- Program ma być jednym plikiem .exe, bez płatnych wtyczek.
- Interfejs i komunikaty po polsku.
- Każda zmiana w DSP ma test w `Tests/`. Przed wypchnięciem: `cd Tests && ./wszystko.sh` (bez mikrofonu i karty dźwiękowej).
- GitHub Actions puszcza przy każdym PR `Tests/ci.sh`: te same testy, każdy osobno, z tabelą. Testy, które nie przechodzą na `main` od dawna, są w `Tests/znane-bledy.txt` — PR jest oblany, gdy psuje się coś spoza tej listy albo gdy test z listy zaczyna przechodzić (wtedy usuń go z listy).
- Obok, w zadaniu `testy-juce`, idą testy potrzebujące JUCE (ustawienia, punch na plikach, panel cięć, Recorder): `bash Tests/juce-testy.sh <folder budowania>`. Nowy test JUCE dopisz tam i do listy celów w `.github/workflows/testy.yml`.
- Liczby w opisach zmian mają pochodzić z pomiaru (test, nagranie), nie z przypuszczenia.

## Jak nie wchodzić sobie w drogę
- Nikt nie pcha prosto do `main`. Każdy pracuje na własnej gałęzi: `claude/<temat>`, `codex/<temat>`, `adrian/<temat>`, i otwiera pull request.
- Jedna gałąź = jeden temat. Małe commity, opis po polsku: co i dlaczego.
- Przed rozpoczęciem: `git pull` na `main`. Nie zmieniaj tego samego pliku, który ma otwarty PR kogoś innego, bez uzgodnienia w PR.
- Nie commituj: `.exe`, `.dll`, `.wav`, katalogów `build*`, modeli Vosk. Są w `.gitignore`.
- Wersja jest tylko w `CMakeLists.txt` (`project(... VERSION ...)`); `Source/Version.h` bierze ją stamtąd. Podbija ją tylko ten, kto scala PR.

## Zadania dla Gemini przez GitHub
Zgłoszenie (issue) z etykietą `gemini`, nadaną przez właściciela repo, uruchamia `.github/workflows/gemini.yml`: Gemini robi zadanie na maszynie GitHuba, a automat robi commit na gałęzi `gemini/zgloszenie-<nr>`, puszcza `Tests/ci.sh` i otwiera PR z wynikiem. Wymaga sekretu `GEMINI_API_KEY`. Treść zgłoszenia ma być samowystarczalna (przykłady: `Tools/ZADANIA.md`).

## Wydanie
1. Podbij wersję w `CMakeLists.txt` (`project(... VERSION x.y.z)`, plik CRLF) w osobnym commicie „Wersja x.y.z”.
2. Scal gałąź do `main` (PR, testy i `Instalator` zielone).
3. Postaw tag `vX.Y.Z` na `main`. Workflow `Instalator` odrzuci tag niezgodny z wersją z CMake, zbuduje instalator i założy draft Release (opis z instrukcją SmartScreen).
4. Sprawdź draft: nazwa pliku z właściwą wersją, opis zgodny z `README.md`. Najlepiej przymierz instalator na czystym Windows. Potem „Publish”.
5. Fałszywy alarm Defendera (instalator nie jest podpisany): zgłoś plik jako fałszywe wykrycie w Microsoft Security Intelligence (https://www.microsoft.com/wdsi/filesubmission).

## Budowanie
    cmake -B build -DZS_JUCE_PATH=/sciezka/do/JUCE-7.0.12
    cmake --build build
Cross-kompilacja Linux→Windows: `mingw-toolchain.cmake`.

## Stan i plan
- `main` jest aktualny (październik 2026): ekran startowy, przygotowanie z kreatorem sprzętu, nagranie z prompterem (Vosk), pauzą, R i cięciem, „Posłuchaj i popraw” na surowym nagraniu (cięcia, poprawki z przesuwaną czerwoną linią, znaczniki wątpliwości), potem miks z trzema brzmieniami i torem modułów i zapis WAV i MP3 (kolejność od 29.11.2026), instalator (NSIS), podkład muzyczny (krok 1: muzyka w słuchawkach).
- Wygląd: specyfikacja „ciemny sprzęt z poświatą” w `Docs/projekt/ciemny-sprzet/`. Paleta w `Source/UiRules.h`, rysowanie w `Source/Look.h`, ramy ekranów w `Source/ScreenFrame.h`.
- Podkład muzyczny (wątek audio, synchronizacja: `Recorder.h`, `Backing.h`, `DSP/EditedView.h`) robi Claude. Nie zmieniaj tych plików bez uzgodnienia w PR.
- Prompter: Vosk (słownik ograniczony do słów skryptu), licznik sylab jako rezerwa, tylko do 6 s po ostatnim rozpoznanym słowie.

## Końce wierszy
Pliki z końcówkami CRLF zostają w CRLF (m.in. `Source/MainComponent.h`, `Source/PrompterComponent.h`, `Source/ReviewComponent.h`, `Source/Main.cpp`, `CMakeLists.txt`). Nie zmieniaj końcówek całego pliku przy małej zmianie.

## Podgląd ekranów bez mikrofonu
`"Zielone swiatlo" --preview-ui plik.png <tryb> [nagranie.wav]`. Tryby: `witaj`, `settings`, `wizard`, `prompter`, `prompter-rec`, `prompter-znaczki`, `prompter-wskazanie`, `przed-nagraniem` (karta przed nagraniem, cicho), `przed-nagraniem-tlo` (słychać tło), `review` (Miks), `review-ciecia` (powtórki po R po awarii), `posluchaj` („Posłuchaj i popraw”), `posluchaj-zaznaczenie`, `posluchaj-znaczniki`, `posluchaj-po-cieciu`, `poprawka-linia` (nagranie poprawki przed startem, linia przesunięta; bez pliku WAV), `tor`, `done` (po zapisie), `pomoc`, `pomoc-skroty`, `pomoc-awaria`, `powitanie`, `przewodnik-start`, `przewodnik-przygotowanie`, `przewodnik-nagranie`, `przewodnik-miks`, `przewodnik-posluchaj`, `przewodnik-gotowe`; dopisek `-small` daje okno 960×640. Zmiany wyglądu pokazuj w PR zrzutami w obu rozmiarach.
