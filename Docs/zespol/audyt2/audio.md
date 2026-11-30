# Audyt dźwięku, runda 2 (29.11.2026), inżynier dźwięku

Wersja: `claude/posluchaj-calosci` 6660283 (1.0.0). Narzędzia z rundy 1 przebudowane z tego kodu: `/tmp/audio-audyt2/` (g++ -O2, -j1, RNNoise z `Tests/rnnoise-lib.sh`). Te same materiały co w rundzie 1 (6 lektorów z Wolnych Lektur + telewizor −25 dB + szum różowy −45 dB, K/M, 20 min, cichy mikrofon, przester, muzyka). Nowe: telewizor −30 dB, pokój −50/−40/−35 dB, cicha końcówka, stary RNNoise (hold 0, release 0,6) do porównania na tym samym kodzie.

## 1. Werdykt: GOTOWE DO WYDANIA (dźwięk)
Wszystkie 4 uwagi z rundy 1 (B1, W1, W2, W3) są naprawione pomiarem; głośność i szczyt w normie we wszystkich 18 miksach. Zostają ryzyka do odsłuchu uchem (końcówka telewizora 0,2 s po słowach) i jedna nowa regresja w przycinaniu ciszy (cicha końcówka). Żadna nie blokuje.

## 2. Ocena: 9/10 (runda 1: 8/10, 27.11: 7/10)
Bez pełnej dziesiątki: nic nie odsłuchane uchem, a nowe przycinanie może zjeść cichy koniec.

## 3. Blokery
Brak.

## 4. Tabela przed/po (Studyjny, telewizor −25 dB, 6 lektorów)
| Co | Runda 1 | Runda 2 |
|---|---|---|
| AI włącza się: TV −25 dB | 6/7 (K_A nie) | 6/6 lektorów + K_A, K_B, M_A, M_B (headroom 32–35 dB, próg 42) |
| AI: TV −30 dB | 0/9 (wg commitu) | 6/6 (37–39 dB) |
| AI: pokój −50 dB, czysty głos | wyłączone | wyłączone (12/12) |
| AI: szum −40 / −35 dB pod mową | – | −40: wyłączone (kwiaty), 41 dB wilk włączone; −35: włączone. Granica ok. −40 dB, zgodna z intencją |
| Końcówki słów > 6 dB ciszej (cały tor) | kwiaty 6/41, konopnicka 4/24, napój 0/24 | 0/41, 0/24, 0/24; wilk 0/26, miedzy 0/13, jodla 0/20 (najgorsze −5,6 dB) |
| Końcówki, sam RNNoise, stary vs nowy | 19/148 (stary kod) | 2/148 (wilk −9 dB, jodla −6 dB) |
| Pauzy po AI | −105…−140 dBFS (cyfrowa cisza) | −68 dBFS (szum różowy, ~50 dB pod mową); pauza vs mowa +17…+24 dB lepiej niż wejście |
| Tło w pauzach (TV), Studyjny | −16…−63 dB wg pliku | pauzy ≥0,3 s od mowy: 7–25 dB ciszej niż wejście |
| Przycinanie ciszy, 4 s/6 s TV | 0,2/0,56 s, nic nie przycięte | cisza 3,82/6,00 s, przycięte 3,32/5,50 s |
| Przycinanie bez TV (wilk_edges) | 4,16/6,64 s | 4,16/6,64 s (bez zmian) |
| Głośność sama mowa (18 miksów) | −16,00 | −16,00…−16,10 ebur, pyln −16,04…−16,14 |
| True peak 8× (18 miksów / 20 min) | −1,07…−1,50 / −0,955 | −1,17…−1,59 / −1,118 (limit −1,0 trzymany z zapasem) |
| Z podkładem (wilk / kwiaty) | −16,50 / −16,00 | −16,50 / −16,10 (Delikatny −16,40 / −16,20); muzyka +5 dB: −16,20; bez duckingu −16,10; TP −1,4…−1,5 |
| Próbka 15 s vs całość | +0,7…+1,0 dB, reszta −21…−30 dB (AI) | +0,0…+0,9 dB, reszta −20,5…−26 dB (AI), −31…−56 dB (Delikatny), przesunięcie ≤2 próbki |
| Cichy mikrofon −22 dB / przester | −16,00 / −16,00; ostrzeżenie | −16,00 (TP −1,46) / −16,00 (TP −1,59); ostrzeżenie „przesterowane w 32 miejscach” |
| Szwy poprawki (ReplaceRange 10 ms) | skok 0,0006 | skok 0,0004–0,0011 (ref 0,20): brak stuku |
| Poprawka mono 44,1 kHz → 48 kHz (`conformTake`) | odmowa (QA B1) | resampler `mix::Resampler`: opóźnienie 0, reszta −77,6 dB, wzmocnienie 0,00 dB, +1 próbka na 74 s |
| Czasy 20 min z AI | 65 s całość, próbka 5 s, wczytanie 15 s | 66,7 s całość, próbka 5,1 s, wczytanie 16,8 s (bez zmiany) |
| Czasy 117 s | próbka 3–4 s, całość 6–7 s | próbka 3–4,5 s, całość 3–5 s |

## 5. RNNoise `zs_rnnoise_tune` (hold 200 ms przy vad ≥ 0,8, opadanie 0,95/ramkę, bez ściszania oddechów po AI)
Kod: `ThirdParty/rnnoise/src/denoise.c:494-504`, ustawienia `AiDenoise.h:66-68,107`. Działa i robi to, co obiecuje (końcówki 19→2 z 148 w samej sieci, 0/148 w torze). Ryzyka, mierzone na 6 lektorach (poziom tła wyjście−wejście, dB, po czasie od ostatniej mowy):
| Czas po mowie | 0–0,2 s | 0,2–0,5 s | 0,5–1 s | 1–2 s |
|---|---|---|---|---|
| stary (kwiaty / napój / konopnicka) | −16 / −14 / −13 | −27 / −62 / −20 | −32 / −58 / −27 | −31 / −52 / −17 |
| nowy | −3 / −3 / −3 | −21 / −24 / −15 | −32 / −42 / −15 | −31 / −44 / −8 |
1. **Ogon tła 0,2–0,5 s po każdym słowie** (konopnicka do 1 s): telewizor wraca do pełnego poziomu na 200 ms i potem opada, a nie jest od razu usuwany. To trade-off za końcówki; w miksie to −26 dB pod mową, więc raczej niesłyszalne, ale to dokładnie ten rodzaj „oddychania tła”, który trzeba sprawdzić uchem na prawdziwym telewizorze. Konopnicka (mowa z TV bardziej podobna do głosu): −8 dB w 1–2 s zamiast −17.
2. **Opadanie 0,95/ramkę to −0,45 dB na 10 ms** (−20 dB w ok. 0,45 s). Krótkie pauzy (<0,5 s) praktycznie bez usuwania tła. Przy tempie czytania lektora większość pauz jest krótka, więc w realnym nagraniu TV jest usuwany głównie w długich pauzach.
3. **Telewizor bez głosu >2 s (początek/koniec, długa pauza)** nadal NIE jest usuwany (wejście −1…−2 dB, wyjście ten sam poziom, tak samo w starym kodzie): sieć uznaje mowę TV za mowę. Teraz ratuje to przycinanie ciszy (3,3/5,5 s przycięte), ale długa pauza w środku z TV zostaje (napój −6 dB).
4. **Kod:** stan trzymany per `DenoiseState` (brak globali, bezpieczne wątkowo); bez wywołania `zs_rnnoise_tune` zachowanie jak oryginał (sprawdzone: hold 0 + 0,6 = stary wynik). Hold liczy się tylko w ramkach nie-ciszy (licznik stoi w cyfrowej ciszy, nieszkodliwe). `vad_prob` jest z bieżącej ramki, a wzmocnienie dotyczy ramki opóźnionej o jedną: błąd 10 ms, bez wpływu. Plik `denoise.c` jest zmodyfikowany względem xiph: zachować nagłówek licencji BSD i wspomnieć w pliku licencji/README o modyfikacji.
5. **Podglądy i kolejność:** próbka startuje z rozgrzewką 3 s (>200 ms hold), więc wynik próbki zgodny z całością (reszta −20,5…−26 dB, jak w rundzie 1).

## 6. Pauzy po AI: szum −68 dBFS
`addRoomTone` (`AiDenoise.h:77-97`, wołane w `SpeechChain.h:357` po limiterze). Mierzone: pauzy −67,9 dBFS (kwiaty) …−60 (napój), ok. 50 dB pod mową przy −16 LUFS, widmo różowe od 80 Hz. Bez wpływu na LUFS (<0,01 LU) i TP (po limiterze, wyniki jak wyżej). Pod podkładem niesłyszalny. Jako problem nie wygląda (słuchawki przy 75 dB SPL na mowie daje ok. 25 dB SPL, poniżej typowego pokoju); to ma być „powietrze”, a nie szum. Do odsłuchu w cichej sali. Szum jest deterministyczny (ten sam ziarno), więc próbka i całość mają inny przebieg szumu, nieistotne.

## 7. Ważne, nieblokujące
**W1. Nowe przycinanie ciszy może zjeść cichy koniec** (`Doubts.h:97-125`, warunek „szczyt ≤12 dB od głośnej mowy”). Sztuczny test: ostatnie fragmenty nagrania ciszej o: 8 dB/4 s: ucięte o 0,1 s więcej niż w starym kodzie; 12 dB/4 s: +0,5 s; 15 dB/2 s: +0,3 s; 15 dB/4 s: +2,7 s (tail 7,34 s zamiast 4,64 s: ucina ok. 2,2 s cichej mowy); 15 dB/8 s: +3 s. Cicha pierwsza fraza (−15 dB, 4 s) bez zmian. W programie to jednak od razu wraca przez „Cofnij” i komunikat (`ReviewComponent.h:623-634`), a ucięcie trwa tylko gdy cały końcowy fragment jest ≥12 dB pod 95. percentylem. Propozycja: próg 12 → 18 dB, albo nie przycinać, jeśli tuż przed ciszą jest ciąg ramek nad progiem −30 dB dłuższy niż 1,5 s.
**W2. Poprawka stereo→mono to średnia kanałów** (`PunchFile.h conformTake`, `ReadMono.h:26`). Gdy mikrofon jest tylko na jednym kanale interfejsu stereo (drugi cichy), poprawka wchodzi o 6 dB ciszej niż reszta nagrania (obliczenie: średnia z kanału i ciszy = −6 dB; szew bez stuku, skok 0,0004–0,0011). Miks wyrównuje całość, ale poprawka zostanie cichsza. Nie zmierzone na prawdziwym interfejsie. Propozycja: przy stereo wybrać kanał o większej energii (jeśli drugi >12 dB cichszy) zamiast średniej.
**W3. Szwy poprawki bez telewizora w poprawce, bez AI (Delikatny)**: kod `replacementSeams` bez zmian od rundy 1, więc W5 z rundy 1 (skok poziomu pauzy 17–24 dB, tylko ostrzeżenie) pozostaje; w ścieżce z AI nie słychać. Nie mierzone ponownie.
**W4. Podkład, cały plik** −16,50 LUFS (wilk, Studyjny, ogon 8 s): ±0,5 LU, w normie, bez zmiany.

## 8. Drobne
- Próbka vs całość: stała różnica poziomu +0,0…+0,9 dB (próbka sama celuje w −16), bez zmian.
- Limiter celuje −1,1 dBTP; szczyt próbkowy −1,5…−1,7 dBFS, wszystko pod −1,0 dBTP (nowy cel działa: 20 min −1,118 zamiast −0,955).
- Pokój −40 dB pod mową (kwiaty) nie włącza AI (headroom ≥42): to zgodne z założeniem, ale szum, który słychać, zostaje bez usuwania; Delikatny/Studyjny tylko go nie wzmacnia (pauza vs mowa +1…+2 dB).
- Binaria testów (`Tests/ai-krawedz-test`) są w .gitignore (`/Tests/*-test`), nie commitowane: OK.

## 9. Nie sprawdzone
- Odsłuch uchem: końcówki słów po zmianie, ogon TV 0,2 s, szum −68 dBFS, szwy.
- MP3 (192 kbps) i TP po kodowaniu; Windows (czasy, SSE bez AVX przy RNNoise); prawdziwy telewizor i pokój (TV tu: espeak/nagranie z `/tmp/badania`); prawdziwy interfejs stereo (W2).
- Szwy poprawki w miksie po zmianach (W3) i `ciecie-miksu-test`: bez zmian w kodzie od rundy 1, nie puszczone ponownie; pełne `Tests/ci.sh` zostawione testerowi.
