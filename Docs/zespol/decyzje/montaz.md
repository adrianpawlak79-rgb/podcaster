# Decyzja: krok „Odsłuch i montaż” (PO + UX, 29.11.2026)

Pytanie Adriana: wyrzucić krok, czy zostawić tylko do wycinania i odsłuchu?
Dopowiedzenie Adriana: poprawki robimy w Nagraniu (stop, cofnij, nagraj od nowa), a ten krok to „przede wszystkim ostateczne przesłuchanie” plus drobne szlify.
**Decyzja: wariant D — osobny krok montażu znika. Kroki: Przygotowanie → Nagranie → Miks → Odsłuch końcowy i zapis. Odsłuch całości odbywa się na gotowym miksie, a drobne cięcia robi się w tym samym miejscu.**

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

## 3. Warianty (w świetle zamysłu Adriana)
**A. Usunąć krok, cięcia opcjonalnie z Miksu/Gotowe.** Zgodne z zamysłem, ale bez końcowego odsłuchu całości (miks to próbka 15 s), a każde cięcie po miksie oznacza przeliczenie całego miksu. Koszt: duży.
**B. Prosty krok „Posłuchaj i wytnij” przed miksem (przebudowa w toku).** Jest tani technicznie, ale odsłuch odbywa się na surowym nagraniu, a nie na tym, co usłyszy słuchacz. Po miksie Adrian i tak słuchałby całości drugi raz. Zostają dwa odsłuchy i jeden krok więcej.
**C. Połączyć z Miksem.** Ekran miksu zajmuje wybór brzmienia na próbce 15 s. Dołożenie tam fali całości z cięciami daje dwa stany fali na jednym ekranie, czyli to, co już pogubiło Adriana. Koszt: największy.
**D. Odsłuch końcowy na gotowym miksie (rekomendacja).** Po zaakceptowaniu próbki program miksuje całość, a następny ekran to „Posłuchaj całości”. Na fali gotowego miksu można zaznaczyć fragment i dać „Wytnij” albo „Nagraj poprawkę”, potem „Zapisz”.
Jak to zrobić tanio:
- Cięcie trafia jednocześnie do surowego nagrania (żeby nowe podejście i ponowny miks miały te same cięcia) i do gotowego miksu (szew 10–20 ms). Wtedy nie trzeba przeliczać całego toru.
- Tor jest czasowo lokalny, więc głośność po kilku cięciach zmienia się pomijalnie. Trzeba to potwierdzić testem w `Tests/`: miks z cięciem kontra cięcie miksu, różnica LUFS i szczyt.
- Z podkładem cięcie wycisza głos, a ściszanie pod mową liczymy od nowa. Do sprawdzenia, czy `renderBed()` przy obecnym kodzie da się wywołać samo, bez `TakeReview::run`.
- „Nagraj poprawkę” zmienia materiał, więc wymaga ponownego miksu całości z tą samą decyzją (`reuseDecision`, bez próbki). Pokazujemy wtedy komunikat „Nowy fragment — miksuję całość jeszcze raz (ok. N min)”.
Ryzyko: przycięcie ciszy na końcach po miksie nie wpłynie na pomiar tła. Dlatego program sam wytnie ciszę dłuższą niż 1,5 s na początku i końcu przed miksem, automatycznie, z informacją „Wyciąłem 3 s ciszy z początku”.

## 4. Przepływ
1. Nagranie. Poprawki robi się tu: pauza, R, „Nagraj od linii”. „Zakończ nagranie” przechodzi od razu do Miksu, a cisza na końcach jest przycinana automatycznie.
2. Miks: wybór brzmienia na próbce 15 s, potem „Podoba mi się — zmiksuj całość”.
3. „Posłuchaj całości”, ekran Gotowe przed zapisem:
   - tekst: „Posłuchaj odcinka do końca. Coś niepotrzebnego? Zaznacz na fali i kliknij Wytnij.”;
   - fala gotowego miksu z odtwarzaniem; przeciągnięcie zaznacza fragment z uchwytami (jedyny mechanizm);
   - przyciski: „Wytnij” (z podkładem: „Wycisz”), „Nagraj poprawkę”, „Cofnij” (zawsze widoczne);
   - „Posłuchaj podejrzanych miejsc (3)”: dotychczasowe „Następne miejsce”, tylko szwy i przester, ukryte, gdy nic nie ma;
   - przycisk główny „Zapisz odcinek (WAV + MP3)”.
4. Po zapisie: „Pokaż w folderze”, „Nowy projekt”. Dotychczasowe „Popraw fragment” znika, bo to ten sam ekran.
Co z resztą:
- Przełącznik sam głos / z podkładem znika: słuchamy tego, co usłyszy słuchacz.
- „Powtórki po R” zostaje wyłącznie na odzysk po awarii, jako pytanie przy wejściu do Miksu: „Po przerwanym nagraniu znalazłem 4 powtórki. Wyciąć pewne? Tak / Pokaż”. Zwykłe nagranie tego nie pokazuje.
- Zoom zostaje.
- Uchwyty przycięcia początku i końca znikają, bo cisza jest przycinana automatycznie.

## 5. Przebudowa `claude/montaz-prosty`
Gałąź jest jeszcze pusta (na 57ef3e3 = main). Jej mechanizm zaznaczania pasuje do decyzji (przeciągnij, zaznacz z uchwytami, Wytnij / Nagraj poprawkę / Cofnij), ale trzeba go przenieść na falę gotowego miksu w ekranie Gotowe. Kolejność prac:
1. Test DSP: cięcie miksu z szwem kontra miks z cięciem (LUFS, szczyt). Bez tego nie startujemy.
2. Automatyczne przycięcie ciszy na końcach przed miksem, z testem.
3. Usunięcie kroku z StepBar (4 kroki), przejście Nagranie → Miks w MainComponent, przewodnik i samouczek (#154, #157).
4. Zaznaczanie i cięcie na fali Gotowe, z podwójnym cięciem (surowe i miks). Poprawka uruchamia ponowny miks z `reuseDecision`.
5. Z podkładem: wyciszenie głosu i przeliczenie samego podkładu. `Backing.h` i `EditedView.h` tylko po uzgodnieniu.
6. Zrzuty `done` i `done-small`.
Wariant awaryjny, jeśli test z p. 1 nie przejdzie: każde cięcie liczy miks całości od nowa w tle z tą samą decyzją, z paskiem postępu. Wolniej, ale poprawnie.
Do potwierdzenia u Adriana: 4 kroki i odsłuch końcowy na gotowym brzmieniu.
