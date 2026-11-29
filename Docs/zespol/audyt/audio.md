# Audyt dźwięku przed 1.0 (29.11.2026), inżynier dźwięku

Wersja: `claude/posluchaj-calosci` (b9dd0cd). Pomiary: `/tmp/audio-audyt/` (`m.cpp` woła `TakeReview` i `MusicBed` jak `ReviewComponent.h`, z RNNoise, g++ -O2; `an.py`: ffmpeg ebur128, pyloudnorm, 8× nadpróbkowanie dla true peak).
Materiał: 6 prawdziwych lektorów z Wolnych Lektur (45–117 s) + „telewizor” −25 dB pod mową + szum różowy −45 dB (znane osobno głos i tło), K/M z `/tmp/badania/ns` (30 s, też z pogłosem), 20 min, cichy mikrofon (−22 dB), przester, syntetyczna muzyka 3 min.

## 1. Werdykt: GOTOWE PO POPRAWKACH
Głośność, szczyt, ogon podkładu, próbka vs całość, cięcia i szwy są w normie. Do poprawy zostaje włączanie usuwania tła, które na granicy progu (telewizor −25 dB) bywa pomijane. Tło wtedy rośnie względem mowy, tak jak w raporcie z 27.11.

## 2. Ocena: 8/10 (27.11: 7/10)
Naprawione od 27.11: mono −19 LUFS (teraz stereo −16 w pliku), ogon i ucięcie podkładu, brak ostrzeżenia o przesterze, tło „telewizor” rosnące o 2,7–4 dB (teraz RNNoise, poza przypadkiem z B1). Nowe ryzyka: RNNoise ucina ciche końcówki słów i robi cyfrową ciszę w pauzach. Całość liczy się kilkanaście % dłużej.

## 3. Blokery
**B1. Usuwanie tła (AI) włącza się „na krawędzi” i telewizor −25 dB czasem go nie dostaje.**
- Dowód: `Decide.h:493` i `:514–519`: AI włącza się przy `headroom < 35 dB`, a `headroom` (`Decide.h:340`, tło z `noiseFloor`/`pauseDb`) pokazuje telewizor −25 dB jako 33–35 dB. Tło jest więc ok. 10 dB niższe w pomiarze niż w rzeczywistości (to samo co B1 z 27.11, tylko przesunięte pod próg).
- Z 7 nagrań z telewizorem AI włączyło się w 6. K_A (kobieta, 30 s): „tło jest 35 dB pod mową”, AI wyłączone. Tło względem mowy wtedy rośnie o 1,3 dB (Studyjny) i 2,6 dB (Mocny); Delikatny: −1…+2,4 dB (nie ma AI z założenia).
- Kiedy AI działa: tło w pauzach spada z −42 do −61…−105 dBFS (napój −16 dB, konopnicka −34 dB, kwiaty −63 dB). Studyjny i Mocny różnią się o ≤ 1,3 dB.
- Rozwiązanie: próg `aiBelowSpeechDb` 35 → 40 dB, albo pomiar tła z mediany ramek bez mowy zamiast najcichszych (`Decide.h:340`). Test: dopisać do `Tests/ai-tlo-test.cpp` nagranie na granicy (K_A z `/tmp/badania/ns/K_A.wav`).

## 4. Ważne, nieblokujące
**W1. RNNoise ucina ciche końcówki słów.** Mierzone: ostatnie 80 ms segmentów mowy względem ich środka, wejście vs wyjście, 3 nagrania z telewizorem. Końcówka ciszej o więcej niż 6 dB: kwiaty 6/41 słów, konopnicka 4/24, napój 0/24; w najgorszych przypadkach −51 i −32 dB. Dotyczy ogonów leżących na poziomie telewizora (−38…−44 dBFS, ok. 20 dB pod środkiem słowa). Bez AI (Studyjny z wyłączonym AI przez Tweaks) tylko 1+0+1 z 89 słów; Delikatny 0/89. Czysty lektor bez telewizora (AI się nie włącza): 1/26. Suwak „mniej” (domieszka −40 dB) tego nie naprawia, bo domieszka też schodzi z poziomem końcówki (sprawdzone dla −14…−30 dB). Do sprawdzenia uchem na głosie Adriana. Jeśli słychać: wolniejszy zanik bramki po AI albo zostawić Delikatny jako wybór „bez ucinania”.
**W2. Pauzy po AI to cyfrowa cisza**: −105 dBFS (kwiaty), −140 dBFS (K_B z pogłosem), −61 dBFS (napój). Tło telewizora znika całkiem, ale razem z nim „powietrze” pokoju; w nagraniu Wolnych Lektur bez telewizora (bez AI) pauzy zostają naturalne. Do odsłuchu. Przy samym telewizorze bez głosu (np. 4 s na początku) RNNoise go zostawia (−44 dBFS), a w pauzach między słowami zeruje. Niespójne, ale to cecha sieci.
**W3. Przycinanie ciszy nie działa z telewizorem.** Z tłem −42 dBFS (4 s na początku, 6 s na końcu) `edgeTrim` nie przycina nic (lead 0,2 s, trail 0,56 s), bo próg to „95. percentyl −30 dB” (`Doubts.h:70`) i telewizor jest nad nim. Bez tła: 4,66/7,14 s ciszy → przycięte 4,16/6,64 s, zostaje 0,5 s, OK. Ciche zanikanie ostatniego słowa (−50 dB w 3 s) zostaje skrócone do 0,5 s poniżej progu: niesłyszalne.
**W4. Podkład, cały plik −16,50 LUFS** (lektor 74 s, ogon 8 s); część z głosem −16,11. Z drugiego pliku (kwiaty) cały −16,00. Odchyłka ≤ 0,5 LU, w normie, ale „−16” z podkładem to ±0,5. Przy muzyce +5 dB (`musicDb` −6) cały plik −16,19.
**W5. Szwy po poprawce, gdy w poprawce nie ma telewizora** (włączony w oryginale, wyłączony przy nagrywaniu poprawki): bez AI (Delikatny) skok poziomu pauzy przez szew rośnie z 11–17 dB do 17–24 dB po miksie. Z AI pauzy są ciszą po obu stronach, więc szwu nie słychać. Program oznacza szwy (`replacementSeams`), ale tylko ostrzega.

## 5. Drobne
- True peak: ebur128 pokazuje −1,0…−1,5 dBTP; mój 8× nadpróbkowany pomiar dla 20 min Studyjny −0,955 dBTP (ponad cel o 0,05 dB), pozostałe 8 plików −1,07…−1,50. Tolerancja programu +0,1 dB (`TakeReview::mixValid`), więc nie blokuje.
- Próbka 15 s vs całość (ten sam fragment): różnica poziomu stała +0,7…+1,0 dB (próbka sama celuje w −16, w całości fragment jest głośniejszy od średniej), kształt zgodny: reszta po wyrównaniu −56 dB (Delikatny) i −21…−30 dB (AI; RNNoise startuje od nowa 3 s przed próbką). Przesunięcie ≤ 12 próbek względem nagrania (full), brak przesunięcia próbki.
- Podkład po głosie 8 s, zanik 3 s (cos²): ostatnie 50 ms |x| < 0,00004 (−88 dBFS), brak stuku. Muzyka zaczyna się od próbki 0 bez fade-in (plik muzyki zaczyna się sam).

## 6. Pomiary: wyniki
| Co | Wynik |
|---|---|
| Sam głos, plik stereo (dual mono), 3 brzmienia, 6 nagrań, 20 min | −16,00 LUFS (ebur128), pyloudnorm −16,03…−16,07, TP ebur −1,0…−1,5 |
| Cichy mikrofon −22 dB, przester | −16,00; TP −1,4 / −1,5 |
| Przester (×6, 32 miejsca) | ostrzeżenie „Nagranie jest przesterowane w 32 miejscach…” w próbce i w całości; 2 pojedyncze dotknięcia w 0:10 i 0:40 → „w 2 miejscach (pierwsze 0:10)”; czerwony znacznik na fali (`Doubts.h`) |
| Z podkładem (lektor 74 s, kwiaty 117 s) | −16,50 / −16,00 cały; głos −16,1; TP −1,4 |
| Cięcie gotowego miksu vs miks pociętego (`ciecie-miksu-test`, 3 zestawy ciec, lektor bez tła i konopnicka z TV) | różnica ≤ 0,11 LU, TP ≤ −1,02, skok na szwie 0,00–0,44 (ref 0,64–0,81), wszystko OK |
| Szwy `ReplaceRange` (10 ms) | skok próbki 0,0000–0,0006 (ref 0,20): brak stuku |
| Czasy (Linux, 1 wątek, obciążenie ok. 1) | 117 s: próbka 3–4 s, całość 6–7 s (AI) / 2 s; 20 min: wczytanie (zdarzenia) 15 s, próbka 5 s, całość 65 s (AI) / 40 s (bez AI) |

Porównanie z 27.11: 20 min całość 33,4 s → 39,6 s bez AI (+19 %), 65 s z AI. Godzina z AI ok. 3 min (na Windows może być 2×). Próbka 4,5 → 5,0 s.

## 7. Nie sprawdzone
- Odsłuch uchem (końcówki słów i cyfrowa cisza to tylko pomiar).
- MP3 (`zs::mp3`, 192 kbps) i ewentualne przekroczenie −1 dBTP po kodowaniu; Windows i pomiar czasu tam; prawdziwy telewizor i pokój (tu: TV z espeak na prawdziwym głosie lektora).
- Ostrzeżenia z TakeWatch na żywo (listenOffline puste zdarzenia poza przestrzelonymi).
- Pełne `Tests/ci.sh` (zostawione testerowi).
