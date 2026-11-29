# Audyt integracji i drogi do wydania 1.0 (29.11.2026)
Gałąź: `claude/posluchaj-calosci` (22 commity ponad `main` po #158). Tylko czytanie kodu; brak buildów, brak ekranu.

## 1. Werdykt: GOTOWE PO POPRAWKACH
Formalnie (licencje, SHA-256, workflow Release, CRLF) wszystkie bloker z 27.11 są zamknięte; zostaje podbić wersję z 0.9.0 do 1.0.0, napisać README z instrukcją SmartScreen i zrobić ostatnią przymiarkę instalatora na tagu.

## 2. Ocena: 8/10 (27.11: 6/10)
Wzrost bierze się z PR #147 (ekran JUCE, licencje, SHA-256, `.gitattributes`) i zamkniętych B1-B5. Do 9 brakuje wersji 1.0.0, README i próby na prawdziwym Windows.

## 3. Porównanie z integracja.md z 27.11
| Blok | Stan 27.11 | Stan dziś (dowód) |
|---|---|---|
| B1 licencja JUCE | `SPLASH=0` | ZAMKNIĘTY: `CMakeLists.txt:61-62` `JUCE_DISPLAY_SPLASH_SCREEN=1`, `JUCE_REPORT_APP_USAGE=1`; opis w LICENCJE.txt p.1 |
| B2 wersja | 0.4.0-test na sztywno | CZĘŚCIOWO: `Main.cpp:14` i `StartComponent.h:135` biorą `zs::versionString()` z CMake (jedno miejsce). Wartość to 0.9.0 (`CMakeLists.txt:2`) |
| B3 podpis | brak | DECYZJA: bez podpisu + instrukcja (patrz p. 5) |
| B4 Release | brak | ZAMKNIĘTY: `instalator.yml` job `wydanie`, `tags: v*`, `gh release create --draft --verify-tag` |
| B5 SHA-256 | brak | ZAMKNIĘTY: `Tools/instalator.sh:22-41`, `pobierz` odrzuca złą sumę, usuwa podmieniony cache |
| Licencja Apache/OFL | samo zdanie | ZAMKNIĘTE: `instalator.sh` dokleja `Installer/licencje/Apache-2.0.txt`, RNNoise COPYING, OFL.txt, OFL-JetBrainsMono.txt |
| .gitattributes | brak | ZAMKNIĘTY: 12 plików `-text`; `git ls-files --eol`: wszystkie CRLF zgodne, brak plików mieszanych |
| Ślad bez limitu | otwarte | ZAMKNIĘTE: `Trace.h` obraca plik po 2 MB (`slad.stary.txt`, razem max ok. 4 MB) |

## 4. Blokery wydania
**B1. Wersja 0.9.0, nie 1.0.0.** `CMakeLists.txt:2`. Instalator, `DisplayVersion`, nazwa pliku (`Zielone-swiatlo-0.9.0-instalator.exe`), "O programie" i tag ID3 (`ReviewComponent.h:1447`) pokażą 0.9.0. Krok: w commicie wydania ustawić `VERSION 1.0.0` (plik CRLF, edytować bez zmiany końcówek), potem tag `v1.0.0`. Instalator wyciąga wersję `sed`-em z tego samego wiersza, więc nic więcej nie trzeba.
**B2. README.md nieaktualne i bez instrukcji dla słuchacza.** `README.md` mówi "wersja 0.4.0", "kod z 0.5.x przepadł" (AGENTS.md:33 sam to przyznaje). Dla 1.0 wchodzi na stronę repo i Release. Krok: krótkie README po polsku: co to, jak pobrać Release, jak zainstalować, SmartScreen, gdzie są nagrania, jak odinstalować. Wystarczy 20 linii.
**B3. Instrukcja SmartScreen jest tylko w trzech miejscach, żadne nie jest przed pobraniem.** Są: opis draftu Release (`instalator.yml:96`) i Pomoc w programie (`HelpComponent.h:114`), czyli już po instalacji. Okno SmartScreen pojawia się PRZED instalatorem, więc ekran powitalny NSIS nic nie pomoże. Krok: README (B2) plus rozbudowany tekst Release (kroki "Więcej informacji → Uruchom mimo to", zdanie dlaczego), przy tagu ręcznie sprawdzić treść draftu przed "Publish".
(B3 to w praktyce część B2; wszystkie trzy są godzinę pracy.)

## 5. Ważne, nieblokujące
- **SmartScreen / decyzja bez podpisu:** zgodna z planem. Treść w Pomocy: "Windows pyta o zaufanie, bo instalator nie ma podpisu cyfrowego..." (dobra). W instalatorze (`MUI_WELCOMEPAGE_TEXT`) brak wzmianki; nie ma potrzeby, ale można dodać linię o antywirusie. Niepodpisany NSIS może łapać fałszywe alarmy; po 1.0 rozważyć Azure Trusted Signing.
- **Workflow:** `instalator.yml` buduje na `main` i tagu `v*`, artefakt 30 dni, draft Release z instalatorem. Nie sprawdza zgodności tagu z wersją CMake (tag `v1.0.0` a `VERSION 0.9.0` da plik 0.9.0 w Release 1.0.0). Krok: wiersz `test "v$wersja" = "$GITHUB_REF_NAME"` w jobie; pół godziny. Pliku `LICENSE` w repo nadal nie ma, ale droga B1 z 27.11 to teraz JUCE Personal, więc nie jest wymagany; sprawdzić, czy dochód i licencja Personal (< 50 tys. USD) pasują. `JUCE_REPORT_APP_USAGE=1` oznacza, że program wysyła anonimowy sygnał użycia do JUCE; zdanie o tym warto dodać do README (prywatność).
- **Licencje (kompletność):** LICENCJE.txt zawiera JUCE Personal + ekran, Vosk i model Apache 2.0 (pełny tekst), MinGW (opis), Inter i JetBrains Mono OFL (pełne teksty), RNNoise BSD-3 (pełny tekst). Kompletne. Drobiazg: pozycja 4 (MinGW) nie ma pełnego tekstu GPL/runtime exception, tylko nazwy; wyjątek jest dołączony w libgcc, ryzyko niskie.
- **Miejsca zapisu:** ustawienia i `slad.txt` w `%APPDATA%\Zielone swiatlo`, nagrania w `Muzyka\Zielone swiatlo`, instalacja `%LOCALAPPDATA%\Programs\Zielone swiatlo` bez UAC. Deinstalacja (`zielone-swiatlo.nsi`, sekcja Uninstall): kasuje tylko swoje pliki, skróty (menu i pulpit), 2 klucze HKCU; ustawień i nagrań nie rusza (komunikat w oknie powitalnym to mówi). Spójne. Przy aktualizacji w locie jest okno "Zamknij program i kliknij Ponów". Uwaga: `RMDir "$INSTDIR"` bez /r zostawi folder, jeśli program utworzył tam pliki; bezpieczne.
- **Wątki w nowych zmianach (czytane, nie uruchamiane):**
  - Wczytywanie podkładu w tle (`MainComponent.h:3441-3511`): `ThreadPool{1}`, wynik przez `shared_ptr<BackingPreload>`, flagi atomowe `done/cancelled`, powrót na wątek okna przez `callAsync` z `SafePointer`. Stary plik jest unieważniany po kluczu. To usuwa zawieszenie z 27.11 (stara pętla `while(!done) sleep`). Destruktor puli czeka na dekodowanie, ale bez zawieszenia okna po zamknięciu programu tylko do 5 s: akceptowalne.
  - Asystent i samouczek (`TourOverlay.h`, `Tutorial.h`, `AssistantToggle.h`): bez własnych wątków, tylko `SafePointer` w timerach. OK.
  - `ReviewComponent` nadal ma 3 mechanizmy (`juce::Thread` miksu `:203`, `std::thread job` `:2410`, surowy `std::thread raw` `:3178` w `renderBed`). Destruktor (`:505-515`) robi `signalThreadShouldExit` + `waitForThreadToExit(-1)` + `abandonJob()`. Wygląda poprawnie, ale nowa kolejność kroków (miks po "Posłuchaj i popraw") dodała ok. 1700 linii zmian w tym pliku; warto jeszcze jedną przymiarkę "zamknij okno w trakcie miksu" na prawdziwej aplikacji.
- **Ostrzeżenia kompilatora:** `/home/user/build-audit` nie ma żadnego logu (jest tylko `CMakeCache.txt` bez `-Wall`), więc nie przejrzałem. Z 27.11 znane 2 ostrzeżenia (`ReviewComponent.h` `misleading-indentation`, `LampLogic.h` nieużywany `kind`); czy nadal są, nie wiem. Nieblokujące.
- **Duże pliki z CRLF:** `ReviewComponent.h` 3342, `MainComponent.h` 3536, `PrompterComponent.h` 2177 linii (razem ok. 9000). Po 1.0 podzielić.
- **AGENTS.md:** aktualny (RNNoise jako wyjątek, wersja w jednym miejscu, kolejność kroków od 29.11, lista trybów podglądu). Jedyne, co się rozjeżdża, to zdanie o README (nieaktualne).

## 6. Drobne
- `CMakeLists.txt:62` komentarze `#` przy definicjach w jednym bloku `target_compile_definitions` działają, ale łatwo je zepsuć.
- Komentarz w `mingw-toolchain.cmake` (RackRunner) i opcja `ZS_TESTY` dla celów testowych: otwarte od 27.11.
- Nagłówek `zielone-swiatlo.nsi` ma w komentarzu przykład `-DWERSJA=0.4.0`.
- `Tests/t2.txt` jest w repo bez końcówek (`i/none`), nieszkodliwe.

## 7. Czego nie sprawdziłem
Instalatora ani `.exe` na Windows/Wine (SmartScreen, Media Foundation MP3, Windows N). Logów kompilatora. Czy repo jest publiczne i czy draft Release faktycznie się tworzy (zielone przebiegi `Instalator` na tagu: brak tagów, `git tag` puste). Wątków w działaniu (tylko lektura). Zgodności dochodu z limitem JUCE Personal.

## 8. Checklista do wydania 1.0
1. Zmergować `claude/posluchaj-calosci` do `main` (PR; CI `testy` i `Instalator` zielone).
2. Ustawić `VERSION 1.0.0` w `CMakeLists.txt:2` (CRLF), commit "Wersja 1.0.0".
3. Napisać README.md (pobranie, instalacja, SmartScreen, nagrania, odinstalowanie, sygnał użycia JUCE).
4. (Opcja) dodać do `instalator.yml` sprawdzenie tag = wersja CMake.
5. Odświeżyć komentarz w `zielone-swiatlo.nsi` i poprawić tekst opisu Release (kroki SmartScreen).
6. Tag `v1.0.0`; poczekać na draft Release; pobrać instalator.
7. Przymiarka na czystym Windows: SmartScreen, instalacja, start z podkładem, nagranie, miks, MP3, "O programie" = 1.0.0, deinstalacja (nagrania zostają).
8. Sprawdzić `slad.txt` i ostrzeżenia z `-Wall -Wextra`.
9. Publish Release; po wydaniu: podpis kodu, podział dużych plików, `ZS_TESTY`.
