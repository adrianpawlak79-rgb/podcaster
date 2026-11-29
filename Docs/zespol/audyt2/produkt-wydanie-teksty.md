# Audyt 29.11.2026, runda 2: produkt, wydanie, teksty
Wersja: `claude/posluchaj-calosci` (6660283, 1.0.0). Czytany kod i zrzuty `audyt2/zrzuty/marta-07, 14`. Bez buildów.

## A. WŁAŚCICIEL PRODUKTU
**Werdykt: GOTOWE PO POPRAWKACH.** Lista P1 z PODSUMOWANIA jest zamknięta w kodzie; zostaje tylko dowód z Windows (A–F, mikrofon, MP3), którego nie da się zdobyć w kontenerze.
**Ocena: 8/10** (rundy 1: 7,5; 27.11: 6).

Blokery P1 z PODSUMOWANIA:
| # | Stan | Dowód |
|---|---|---|
| 1 poprawka stereo | zamknięte (commit 7161e41, testy) | nie sprawdzano na żywo |
| 2 ekran Gotowe | zamknięte: „GRATULACJE!”, „Odcinek zapisany/gotowy do publikacji”, nazwa jak odcinek, ścieżka, „Kopiuj ścieżkę”; sprzeczny pomarańcz zniknął (`DSP/TakeReview.h:573-576`) | zrzut marta-14 |
| 3 R | zamknięte w tekstach (pauza + „Nagraj od linii”) | `HelpComponent.h:53,74`, `PrompterComponent.h:866`, `MainComponent.h:751` |
| 4 ekran nagrania | zamknięte: „GOTOWY 00:00”, brak REC przed startem | zrzut marta-07 |
| 5 poprawka | „Anuluj poprawkę” (`PrompterComponent.h:317`) | kod |
| 6 AI tła | próg 42 dB, końcówki słów (e0c3a24) | testy, bez odsłuchu |
| 7 karta „Przed nagraniem” | jest: przypomnienie, pomiar ciszy „Cicho — można nagrywać”, „Sprawdź jeszcze raz”, „Nie pokazuj przy każdym nagraniu” | zrzut marta-07 |
| 8 wydanie | 1.0.0, README, kontrola tagu (patrz B) | `CMakeLists.txt:2` |

Przepływ start → plik spójny: Przygotowanie → Nagranie → Posłuchaj i popraw → Miks → Zapisz → Gotowe; nazwy kroków, przycisków i nagłówków „01…04” zgadzają się.

**Folder „Gotowe odcinki”: dobra decyzja dla laika.** Gotowe MP3/WAV nie mieszają się z surowymi nagraniami, nazwa pliku to nazwa odcinka, kolizje dostają „(2)”, ścieżka i „Kopiuj ścieżkę” są na ekranie, Pomoc i samouczek ją nazywają (`HelpComponent.h:63,111`, `FinishedFiles.h`). Uwagi: (a) folder leży w „Folder nagrań”, więc po zmianie folderu w Ustawieniach stare gotowe zostają w starym miejscu (jedno zdanie w Ustawieniach); (b) w folderze nagrań leży plik pomocniczy `*.gotowe.txt` (lista plików) — dla laika szum, nieszkodliwy.

Blokery: **brak przejścia A–F na Windows z SSL 2** (w tym „5× nowe podejście”). Bez zmian od rundy 1; nic nie scalać po teście poza poprawkami z niego.
Nieblokujące: Gotowe podświetla krok „Miks”, nie ma kroku „Zapis” (`ReviewComponent.h:1358` „04 / MIKS”); brak numeru odcinka w ID3; brak zdania „wgraj MP3 do swojego hostingu”.
Nie sprawdzono: Windows, MP3 w pliku, odsłuch AI tła, `ci.sh`.

## B. INTEGRATOR (wydanie)
**Werdykt: GOTOWE DO WYDANIA** (po scaleniu, tagu `v1.0.0` i przymiarce instalatora na Windows).
**Ocena: 9/10** (runda 1: 8; 27.11: 6).

- **Wersja:** `CMakeLists.txt:2` `VERSION 1.0.0`, jedno źródło (`Main.cpp`, `StartComponent.h`, instalator przez `sed`). Zamknięte (e289f02).
- **README:** nowe, po polsku: wymagania (w tym Windows N), instalacja z krokami SmartScreen, gdzie są pliki, odinstalowanie, prywatność (sygnał JUCE), licencje. Zamknięte. `AGENTS.md:31` odsyła do README przy sprawdzaniu draftu — spójne.
- **Workflow `instalator.yml`:** krok „Tag zgodny z wersją” (tylko na tagu `v*`) porównuje `${GITHUB_REF_NAME#v}` z wersją z CMake; przy braku dopasowania lub pustym `sed` kończy się błędem z czytelnym komunikatem. Job `wydanie`: `--draft --verify-tag`, opis z krokami SmartScreen, `permissions: contents: write` tylko tam. Poprawne. Nie przetestowane na prawdziwym tagu (nie ma tagów).
- **LICENCJE.txt** (generowany przez `Tools/instalator.sh:54-101`, w repo go nie ma — to celowe): JUCE Personal, Vosk i model Apache (pełny tekst), MinGW, Inter i JetBrains Mono OFL (pełne teksty), RNNoise BSD-3 (pełny `COPYING`). Kompletne.
- **RNNoise (`ThirdParty/rnnoise/src/denoise.c`, e0c3a24):** zmiana to `zs_rnnoise_tune()` + 5 pól stanu + 1 pętla przytrzymania szczytu. Zgodna z BSD-3: nagłówek z copyrightem i warunkami zachowany, zmiany oznaczone komentarzem „Zielone swiatlo (dopisane, nie z xiph)”, bez użycia nazw autorów do promocji, domyślnie działa jak oryginał (`zs_release = .6f`, `hold = 0`). Opis w kodzie dobry, w `AGENTS.md:9` wyjątek opisany. **Braki dokumentacyjne (nie blokują):** LICENCJE.txt pkt 6 i `AGENTS.md` nie mówią, że kod jest zmodyfikowany; BSD tego nie wymaga, ale uczciwie i zgodnie z duchem warunku 1 dopisać jedno zdanie: „W pliku denoise.c dodano parametry przytrzymania i wolniejszego opadania wzmocnień (oznaczone w kodzie)”. Przy kolejnej aktualizacji RNNoise łatwo to zgubić — wpisać do `AGENTS.md` listę zmian względem xiph (jedno miejsce: `denoise.c`).
- **Instalator:** tekst powitalny poprawiony (bez „lektorki”), bez UAC, deinstalacja nie rusza nagrań. Komentarz nagłówka nadal może mówić o `-DWERSJA=0.4.0` (nie sprawdzano ponownie; kosmetyka).
- **Checklista wydania:** scalić do `main` (CI zielone) → tag `v1.0.0` → draft Release → pobrać instalator → przymiarka na czystym Windows (SmartScreen, instalacja, nagranie, miks, MP3, „O programie” = 1.0.0, deinstalacja) → sprawdzić `slad.txt` → Publish. Po wydaniu: podpis kodu, podział dużych plików.
Nie sprawdzono: faktycznego przebiegu Release, instalatora na Windows, ostrzeżeń kompilatora.

## C. DYREKTOR KREATYWNY (teksty)
**Werdykt: GOTOWE DO WYDANIA** (z drobną listą poprawek poniżej).
**Ocena: 8,5/10** (runda 1: 7,5; 27.11: 6).

Naprawione z rundy 1: **R = pauza** (pomoc, skróty, samouczek, tooltip, dymek: wszędzie „nagranie staje… »Nagraj od linii«”); **„odcinek”** zamiast „projekt” (Start, Pomoc, Gotowe; „Nowy odcinek”); „Nagraj poprawkę” ujednolicone; „Brum z sieci”, „Dźwięk ze słuchawek w mikrofonie” zamiast żargonu; „Anuluj poprawkę”; powitanie 3 zdania; kroki pomocy po 3–4 zdania; ekran Gotowe z gratulacjami. Typografia („”, —, −16,0, …) dobra.

Zostało (wszystko nieblokujące):
1. `PrompterComponent.h:722` „mów ok. dłoń od mikrofonu” — niegramatyczne. → „trzymaj mikrofon w odległości dłoni” / „mów z odległości ok. dłoni od mikrofonu”.
2. „Wzorzec” wciąż w UI: `MainComponent.h:401` „Usuń wzorzec”, `:1673` „wzorzec brzmienia”, `ReviewComponent.h:1433,1578` „…jako wzorzec”, „Wzorzec brzmienia”, a na Gotowe przycisk mówi „Zapamiętaj to brzmienie”. → wszędzie „moje brzmienie”.
3. Lampka „GOTOWY” wielkimi (`MainComponent.h:157,1451`, zrzut marta-07 dwa razy „GOTOWY” + „Gotowy — kliknij Nagraj.”). → „Gotowe”/„Gotowy do nagrania”.
4. Dziennik uwag nadal z „--- ” (`MainComponent.h:504,511,612,2254,2266`) → „·”.
5. `MainComponent.h:3064` „Nagranie stanie na początku wersu” — sprzeczne z „stanie, a Ty wracasz na początek”; → „Nagranie stanie; kliknij „Nagraj od linii”, gdy będziesz gotowy”.
6. `PrompterComponent.h:2019` „Bez rozpoznawania mowy R tylko cofa tekst” — sprawdzić, czy zgodne z „R = pauza” również bez Vosk.
7. Pomoc: „Dalej: miks →” (`HelpComponent.h:58`) zgadza się z przyciskiem; komentarz `HelpComponent.h:44` „Cztery kroki” a pasek ma pięć pól — tylko komentarz.
8. Gotowe: „Esc — wróć do „Posłuchaj i popraw”” w stopce — ok; w „Szczegóły” „dBTP” (mały druk) → „szczyt”.
9. Instalator i README: spójne z opisem 3 zdania; README powtarza go dosłownie — OK.
Nie sprawdzono: dymków przewodnika na Windows, tekstów dynamicznych miksu poza `TakeReview.h`, okna 960×640 dla Pomocy.

## TOP 5 (cały zespół)
1. Przejście A–F na Windows (SSL 2, mikrofon, „5× nowe podejście”, MP3) — jedyny prawdziwy bloker.
2. Tag `v1.0.0` + przymiarka instalatora na czystym Windows przed „Publish”.
3. Dopisać do LICENCJE.txt/AGENTS.md zdanie o zmodyfikowanym `denoise.c`.
4. Teksty: „dłoń od mikrofonu”, „wzorzec” → „brzmienie”, „GOTOWY” → „Gotowe”, „---”.
5. Po zapisie: jedno zdanie „wgraj MP3 do hostingu” i numer odcinka w ID3 (1.1).
