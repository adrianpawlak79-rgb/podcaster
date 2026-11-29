# Decyzja: krok „Odsłuch i montaż” (PO + UX, 29.11.2026)

Pytanie Adriana: wyrzucić krok, czy zostawić tylko do wycinania i odsłuchu?
**Decyzja: wariant B+ — krok zostaje, ale prosty, pod nazwą „Posłuchaj i wytnij”, i da się go pominąć jednym przyciskiem.**

## 1. Do czego ten krok realnie służy laikowi (po #137)
Powtórki znikają w trakcie nagrania (R, „Nagraj od linii”). Zostaje to, czego program sam nie wie:
- **Z prompterem:** przejęzyczenie zauważone dopiero po fakcie (nie nacisnął R), kaszel, telefon, „yyy” w środku zdania, za długa pauza. Szwy po R/punch-in — rzadko, ale trzeba je dać odsłuchać.
- **Bez promptera (rozmowa, improwizacja):** tu krok jest najważniejszy — nie ma wersów, więc R/„od linii” działa słabiej; człowiek wycina dygresje, pomyłki, ciszę na początku i końcu.
- **Przycięcie początku i końca:** prawie każde nagranie ma kilka sekund ciszy/szurania przed startem i po „Zakończ nagranie”. Najczęstsza czynność.
- **Z podkładem:** sprawdzenie, czy głos z muzyką brzmi dobrze; cięcie = wyciszenie (żeby muzyka nie rozjechała się z głosem).
- **Poprawka fragmentu:** nagranie zdania od nowa zamiast wycinania.
- Częstość po #137: szacujemy (bez pomiaru — do potwierdzenia u Adriana), że ok. połowa odcinków z prompterem potrzebuje tylko przycięcia końców albo nic; bez promptera — prawie zawsze coś do wycięcia.

## 2. Ustalenia z kodu (origin/main, `Source/ReviewComponent.h`)
- Montaż pracuje na **surowym** nagraniu; każde cięcie podbija `takeVersion`, a przejście do miksu przy `mixedVersion != takeVersion` wywołuje `startMix()` → `TakeReview::run` liczy tor **od nowa** (decyzja + łańcuch). Nie ma miksu przyrostowego.
- Próbka 15 s istnieje dlatego, że godzina liczyła się ok. 3 min przy każdym kliknięciu (komentarz w `TakeReview.h`). Całość liczy się dopiero po „akceptacji próbki”.
- Z podkładem przycięcie początku = `BackingEdit::muteRange` (wyciszenie, nie usunięcie); środek też wyciszany.
- **„Powtórki po R” (CutReviewPanel) nadal może się pojawić:** lista `.ciecia.tsv` powstaje przy odzysku po awarii (`recoverJournal` → `applyPunch` → `writeCutList`) i gdy automatyczne cięcie jest wyłączone; blokuje „Dalej: miks” do czasu decyzji. Zwykłe nagranie jej nie pokaże.
- Gałąź `claude/montaz-prosty` na razie jest na 57ef3e3 (= main), bez zmian — przebudowa dopiero się zaczyna, więc można ją jeszcze ukierunkować.

## 3. Warianty
**A. Usunąć krok (Nagranie → Miks; wycinanie z Miksu/Gotowe).**
Zysk: jeden krok mniej, szybciej do wyniku. Ryzyka: cięcie po miksie = przeliczenie całego miksu (minuty przy godzinie) i ponowna próbka; użytkownik słucha próbki 15 s, a nie całości, więc i tak nie znajdzie pomyłek w miksie — odsłuch całości musiałby powstać gdzieś indziej; przycięcie końców wpływa na decyzję miksu (cisza/szum na początku liczy się do pomiaru tła). Samouczek i przewodnik (#154, #157) do przepisania. Koszt: duży (przenieść cały edit do ekranu miksu/gotowe, przejścia w MainComponent, StepBar, przewodnik).
**B. Prosty krok „Posłuchaj i wytnij” (przebudowa w toku).**
Zysk: jedno miejsce, jedna czynność, cięcia przed miksem (tani, poprawny pomiar). Ryzyko: krok nadal „jest” — trzeba jasno powiedzieć, że jest opcjonalny. Koszt: średni, już zaplanowany.
**C. Połączyć z Miksem (jedna fala).**
Zysk: jedna fala. Ryzyka: każde cięcie unieważnia miks → kręcący się wskaźnik po każdym cięciu albo dwa stany fali (surowa/miks) na jednym ekranie — dokładnie to, co pogubiło Adriana; z podkładem fala miksu ma ściszanie pod mową, cięcie w niej myli. Koszt: największy (przeliczanie przyrostowe lub kolejkowanie miksu, nowy układ).
**D. Inny: B + „Pomiń”.** Jak B, ale na końcu nagrania wybór: „Posłuchaj i wytnij” albo „Od razu do miksu”. Przycięcie ciszy na końcach program proponuje sam (zaznaczenie gotowe, jeden klik „Wytnij”).

## 4. Decyzja: B + D
Uzasadnienie: cięcie musi być przed miksem (koszt przeliczenia, próbka 15 s); laik bez promptera potrzebuje odsłuchu całości; ale ten, kto nagrał czysto, nie powinien być zmuszany. Jedna czynność w kroku: posłuchaj → zaznacz → wytnij albo nagraj poprawkę.

### Przepływ
1. „Zakończ nagranie” → ekran kroku 3 „Posłuchaj i wytnij” (nazwa w pasku kroków; ikona czytelna, nie „◖0”).
2. Na górze zdanie: „Posłuchaj nagrania. Jeśli coś jest niepotrzebne, zaznacz to na fali i kliknij Wytnij. Jeśli wszystko gra — Dalej: miks.”
3. Fala z odtwarzaniem; przeciągnij = zaznaczenie z dwoma uchwytami (jedyny mechanizm). Klik bez przeciągania = przesuń odtwarzanie.
4. Przyciski pod falą (zawsze widoczne, wyłączone gdy nic nie zaznaczone): **„Wytnij”** (z podkładem: **„Wycisz”** + podpis „z muzyką fragment się wycisza, żeby muzyka nie uciekła”), **„Nagraj poprawkę”**, **„Cofnij”** (widoczny zawsze, wyszarzony gdy nie ma czego).
5. Cisza na początku/końcu: program sam zaznacza ją przy wejściu, jeśli > 1,5 s (podpowiedź „Na początku jest 3 s ciszy — Wytnij?”). Uchwyty przycięcia znikają.
6. Prawy dół: **„Dalej: miks →”** zawsze aktywne (krok jest opcjonalny).
7. Miks (bez zmian, próbka 15 s) → Gotowe.

### Co zostaje / co znika
- Zostaje: odtwarzanie, zoom (kółko/pinch + przycisk „Dopasuj”), Wytnij/Wycisz, Nagraj poprawkę, Cofnij (wielopoziomowe — MOŻE w 1.0, na start jednopoziomowe OK).
- **Znika:** osobne uchwyty przycięcia początku/końca, „Początek/Koniec cięcia”, trzeci mechanizm zaznaczania.
- **„Następne miejsce”** → zostaje, ale nazwa **„Posłuchaj podejrzanych miejsc (N)”** i licznik „3 miejsca”; pokazujemy tylko szwy po poprawkach/R i przester. Ciche fragmenty pokazywać tylko długie (> 3 s). Gdy 0 miejsc — przycisk ukryty.
- **Przełącznik sam głos / głos z podkładem** → zostaje tylko gdy jest podkład, domyślnie „z muzyką” (tak usłyszy słuchacz); słowa: „Słuchaj: z muzyką | sam głos”.
- **„Powtórki po R”** → zostaje tylko na sytuację po awarii / wyłączonym auto-cięciu; nagłówek „Po przerwanym nagraniu znalazłem powtórki — sprawdź je”, przycisk „Wytnij wszystkie pewne”. Nie blokować „Dalej” — przy przejściu zapytać „Wyciąć pewne powtórki? Tak / Zostaw”.
- **„Popraw fragment” w Gotowe** → zmienić na „← Wróć do wycinania”: wraca do kroku 3 z zachowanymi cięciami; po zmianie miks liczy się od nowa (komunikat „Po zmianie miks policzę jeszcze raz”). Bez osobnego edytora w Gotowe.
- Z Miksu: link „← Wróć do wycinania” (jest „Wróć do montażu”, #wroc-do-montazu — zmienić napis).

## 5. Co dopowiedzieć przebudowie `claude/montaz-prosty`
Kierunek pasuje (jeden mechanizm: zaznacz → Wytnij / Nagraj poprawkę / Cofnij). Dopisać:
1. Nazwa kroku „Posłuchaj i wytnij” w StepBar, przewodniku (`przewodnik-montaz`) i samouczku (#157); tekst przewodnika = zdanie z p. 2.
2. Automatyczne zaznaczenie ciszy na początku/końcu zamiast „zaznacz od początku i wytnij” ręcznie (laik nie trafi uchwytem w 0:00) — albo co najmniej przyciąganie zaznaczenia do początku/końca przy < 0,5 s.
3. „Dalej: miks” zawsze aktywne; panel powtórek nie blokuje (pytanie przy przejściu).
4. Z podkładem napis „Wycisz” i wyjaśnienie; przełącznik słuchania tylko z podkładem.
5. „Następne miejsce” → nowa nazwa i licznik, ukryte przy 0.
6. Cofnij widoczne zawsze (raport UX).
7. Zrzuty `edit`, `edit-small`, `review-ciecia` w PR; test JUCE panelu cięć bez zmian w zachowaniu odzysku.
8. Nie ruszać `EditedView.h`/`Backing.h` bez uzgodnienia (AGENTS.md).
Do potwierdzenia u Adriana: czy po nagraniu chce widzieć wybór „Posłuchaj i wytnij / Od razu do miksu”, czy wystarczy aktywne „Dalej: miks”.
