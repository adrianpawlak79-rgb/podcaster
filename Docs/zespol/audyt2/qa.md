# QA, runda 2 (29.11.2026): `claude/posluchaj-calosci` @ 6660283 (1.0.0)

## 1. Werdykt: GOTOWE DO WYDANIA (z 2 poprawkami zalecanymi przed tagiem)
Bloker B1 z rundy 1 jest naprawiony i potwierdzony w aplikacji przy wejściu stereo. Nie znalazłem nowego blokera, a nagranie nigdy nie przepadło. Zostały dwie ważne rzeczy (W-A, W-B), które łatwo poprawić.

## 2. Ocena: 8/10 (runda 1: 7/10)
- `Tests/ci.sh`: 49/49 przechodzi, EXIT 0 (doszły cisza-test i ai-krawedz-test).
- `Tests/juce-testy.sh /tmp/qa2` (build -j2): 4/4 przechodzą (UstawieniaTest, PunchPlikTest z nowymi przypadkami B1/W2, CieciaPanelTest, RuntimeTest), EXIT 0.
- Przebieg w aplikacji: około 20 min, Xvfb :223, PulseAudio null-sink 2 kanały, espeak-ng, xdotool. Wszystkie nagrania wyszły stereo 32-bit float.

## 3. Uwagi z rundy 1: stan
| # | Stan | Dowód |
|---|---|---|
| B1 poprawka stereo odrzucana | **NAPRAWIONE** | Przycięcie 1,5 s + 3,0 s → zapis na dysk: plik zostaje 2 kan. flt. Poprawka wstawiona, czas 8,4 → 13,4 s. `conformTake` w `PunchFile.h:234`, test B1 w punch-plik-test |
| W1 sierota po nieudanej poprawce | **NAPRAWIONE** (`archiveFailedReplacement`, MainComponent.h:2158). Plik udanej poprawki trafia do `surowe` | ls folderu |
| W2 zapis obniża format | **NAPRAWIONE** (`writeEditedTake`, PunchFile.h:286). Po commicie dalej 2 kan. 32-bit float | ffprobe |
| W3 samouczek nie przywraca wyborów | **NAPRAWIONE w kodzie** (TutorialRestore + `cleanTutorialFolder`). Nie przeklikane | MainComponent.h:2912, 2933 |
| W4 Cofnij po zapisie | **NAPRAWIONE** (`undoStack.clear()`, ReviewComponent.h:2320). „Cofnij” jest nieaktywne po zapisie | zrzut 22 |
| W5 sprzeczne komunikaty i mojibake | **NAPRAWIONE**: `reopenAfterReplacement(inserted)`, wszystkie błędy PunchFile przez `fromUTF8` | kod |
| Drobne: licznik „● REC” w oknie „Czy wstawić poprawkę?” | **NIE** | `zrzuty/qa-poprawka-licznik-rec.png` (00:07 ● REC, lampka „Gotowy”) |
| Drobne: zdanie na ekranie Gotowe | naprawione (TakeReview.h:573) | |
| Drobne: przesunięcie czerwonej linii w poprawce | **NIE działa / brak informacji**: klik w falę ani w wers nie rusza linii | `zrzuty/qa-poprawka-linia-nie-rusza.png` |

## 4. Blokery
Brak.

## 5. Ważne, nieblokujące (nowe)
- **W-A. Poprawka po zapisie odcinka po cichu zabiera gotowy plik z „Gotowe odcinki”.**
  - Kroki: zapis → „Posłuchaj i popraw” → poprawka → Wstaw.
  - Wynik: `Gotowe odcinki/Test QA2.wav` znika i trafia do `surowe/…_4 gotowy Test QA2.wav`. Plik `.gotowe.txt` zostaje usunięty (`PunchFile.h:454-460`). Ekran mówi tylko „Nowy fragment wstawiony” (`zrzuty/qa-gotowy-znika-po-poprawce.png`).
  - Po „Cofnij” poprawki plik nie wraca, a nagranie traci znacznik „gotowy plik”.
  - Laik, który już opublikował odcinek, nie wie, gdzie jest jego plik.
  - **Propozycja:** zostawić gotowe pliki na miejscu i tylko wyczyścić `.gotowe.txt`. Druga możliwość: powiedzieć w notce, dokąd poszły. „Cofnij” powinno przywracać `.gotowe.txt`.
- **W-B. Nagrywanie poprawki nie ma wyjścia „Anuluj”.**
  - Podczas nagrywania przycisk „Anuluj poprawkę” znika. Zostają „Pauza” i „Zakończ poprawkę”, a Esc kończy poprawkę, czyli pyta „Wstawić?” (`zrzuty/qa-poprawka-nagrywanie-bez-anuluj.png`).
  - Przycisk „Pauza” w trybie poprawki kłóci się z podpowiedzią „Spacja albo Esc — zakończ poprawkę”.
  - Da się z tego wyjść przez „Zostaw oryginał”, więc to nie bloker.
- **W-C. „Zostaw oryginał” zostawia `… poprawka_….dziennik.txt` w folderze nagrań.**
  - `discardPendingReplacement` (`MainComponent.h:2177`) nie ma sufiksu `.dziennik.txt`. Ma go `archiveFailedReplacement`.
  - Potwierdzone na dysku. Dodatkowo w trakcie widać chwilowo plik `.wav.nagrywanie`.
- **W-D. „Nagraj od nowa” po poprawce otwiera ekran „Nagranie bez promptera”**, choć tekst jest w przygotowaniu.
  - Prawdopodobna przyczyna: `reopenAfterReplacement` → `openReview(…)` gubi `reviewCameFromPrompter`, a `closeReview` (`MainComponent.h:3459`) wtedy nie pokazuje promptera.
  - Bez wcześniejszej poprawki „Nagraj od nowa” wraca do promptera poprawnie (3 razy).
- **W-E. Przycinanie krawędzi (`Doubts.h edgeSilence`, warunek „loud” −12 dB pod 95. percentylem).**
  - Ciche zakończenie, np. „do usłyszenia” ściszone o ponad 12 dB i oddzielone pauzą powyżej 0,3 s, zostanie potraktowane jak tło i wycięte.
  - Jest „Cofnij” i oryginał w „surowe”, ale warto dodać test: ciche ostatnie zdanie po pauzie 0,5 s.
- **W-F. RNNoise `zs_rnnoise_tune`.**
  - Kod jest poprawny: bez wywołania działa jak oryginał, a stan jest zerowany w `rnnoise_init`.
  - Przytrzymanie szczytu w czasie mowy trzyma maksimum całej frazy (peak rośnie monotonicznie przy vad ≥ 0,8). Do tego dochodzi release 0,95 (RT60 ok. 1,3 s), więc po każdym słowie tło przecieka około 0,2 s + 0,45 s do −20 dB.
  - Pomiary w teście tego nie wykluczają. Odsłuchać na prawdziwym telewizorze.
  - Próg AI 42 dB leży tylko 2,6 dB pod nagraniami lektorów z własnym szumem (44,6 dB). Margines jest mały.

## 6. Drobne
- Dwa przyciski „Cofnij” naraz po przycięciu ciszy: przy przycięciu i w rzędzie edycji (zrzut 13).
- Po „Nagraj od nowa” prompter pokazuje ✓/✗ i „wers 4 z 4” z poprzedniego podejścia.
- Podpis pod falą w trybie poprawki: „Gotowy — kliknij Nagraj albo spacja”. Lampka mówi poprawnie „kliknij »Nagraj poprawkę«”.
- Napis „stąd wznowisz” nachodzi na falę i czerwoną linię.
- Nagłówek okna po nagraniu pokazuje surową nazwę „Test QA2_2026-11-29_18-47-16”, a ekran Gotowe pisze już „Test QA2.wav”.
- Trzy razy „Nagraj od nowa” daje `Test QA2.wav`, `(2)`, `(3)`, `(4)` w „Gotowe odcinki”. Nic nie mówi, który plik jest aktualny.
- Karta „Sprawdź ciszę”: działa. Espeak w tle daje „Słyszę dźwięki w tle”, a cisza daje „Cicho — można nagrywać” (`zrzuty/qa-sprawdz-cisze-tlo.png`). Próg miernika −39 dBFS ustalono na szumie gaussowskim, a mowa telewizora ma inny crest. Działa jednak w obie strony.

## 7. Przebieg (działa)
Karta „Przed nagraniem” + Sprawdź ciszę → Nagraj → pauza → klik w falę → Nagraj od linii → R (pauza i czerwona linia) → Nagraj od linii → Esc → auto-przycięcie z „Cofnij” → Wytnij 1,5 s / Cofnij → Nagraj poprawkę (zapis stereo) → Wstaw → Cofnij poprawki (plik 8,38 s, stereo) → Anuluj poprawkę przed startem → poprawka przez Esc + „Zostaw oryginał” → Miks Studyjny −16,0 LUFS / −1,6 dBTP → zapis `Gotowe odcinki/Test QA2.wav` + `.gotowe.txt` → Nagraj od nowa ×3 → Ekran startowy („gotowy plik” ×3).

## 8. Czego nie sprawdziłem
- Pełnego samouczka (W3 sprawdziłem tylko w kodzie).
- Nagrania z podkładem.
- MP3 (na Linuksie z założenia nie działa).
- Odzysku po awarii.
- Odsłuchu AI na prawdziwym tle.
- Powodu, dla którego czerwona linia się nie przesuwa: espeak nie robi pauz, więc linia może nie mieć ciszy, do której mogłaby przeskoczyć. Mimo to brak jakiejkolwiek informacji na ekranie jest błędem UX.

Nagrania testowe leżą w `/root/Music/Zielone swiatlo` (Test QA2*). Nie tknąłem `Tests/`.
