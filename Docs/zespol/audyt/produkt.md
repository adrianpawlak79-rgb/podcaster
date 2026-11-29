# Audyt produktu przed 1.0 (29.11.2026), rola: właściciel produktu

Kandydat: `claude/posluchaj-calosci` (main + kolejność Przygotowanie → Nagranie → Posłuchaj i popraw → Miks → zapis).

## 1. Werdykt: GOTOWE PO POPRAWKACH
Funkcje z listy MUSI z raportu z 27.11 są w kodzie, a przepływ jest spójny od startu do pliku. Brakuje formalności (wersja, README), jednej niespójności tekstu na ekranie Gotowe i przede wszystkim dowodu z Windows (scenariusze A–F), którego nie da się zdobyć w kontenerze.

## 2. Ocena: 7,5/10 (27.11: 6/10)
Wzrost o 1,5 za: tagi ID3, werdykt „Gotowe do publikacji”, pomoc + przewodnik + samouczek, stereo −16 LUFS, naprawiony przepływ poprawek i prostszy miks. Nie więcej, bo nadal nikt nie przeszedł całości na Windows z mikrofonem.

## 3. Kryteria 1.0 z produkt.md: stan
| Kryterium (MUSI) | Stan | Dowód |
|---|---|---|
| Podmiana fragmentu po teście | zrobione w kodzie, test na plikach; Windows: brak | #149, `Tests/podmiana-fragmentu-test`, „Nagraj poprawkę” na ekranie Posłuchaj |
| Tagi ID3 (tytuł, autor, nr) | zrobione | `Source/Id3.h`, `Tests/id3-test`, `ReviewComponent.h:1443`, pole „Autor” w Ustawieniach (`MainComponent.h:545`) |
| Wersja 1.0.0 | NIE: 0.9.0 | `CMakeLists.txt:2` (podbija scalający) |
| README aktualny | NIE: nadal „wersja 0.4.0”, „przepadły kod 0.5.x” | `README.md:5` (AGENTS.md sam mówi, że jest nieaktualny) |
| Jedna strona pomocy | zrobione z nadwyżką | `HelpComponent.h` (Jak to działa, skróty, awarie, SmartScreen), przewodnik w dymkach, samouczek |
| Głośność / wyjaśnienie | zrobione: stereo −16, zrzut „Jak w podcastach (stereo) −16,0 LUFS” | `zrzuty/marta-21-done.png` |
| Powód braku MP3 widoczny | zrobione | `ReviewComponent.h:1425–1432`, zrzut done |
| SmartScreen w instrukcji | zrobione | `HelpComponent.h:114` |
| Licencje, JUCE, SHA Vosk | zrobione wg #147/#155 (Apache, OFL, BSD RNNoise) | `Tools/instalator.sh:54` |
| Scenariusze A–F + „5× nowe podejście” + Adrian sam | NIE (Windows) | — |
| `ci.sh` / `juce-testy.sh` zielone | nie sprawdzałem (zakaz, robi tester) | — |
| Instalator na czystym Win 10/11 | nie sprawdzone | `Installer/zielone-swiatlo.nsi`, workflow `instalator.yml` |
MOŻE: okładka MP3 nie; bitrate nie; wielopoziomowe Cofnij tak (`undoStack`); YouTube na Gotowe nie. Zgodne z planem.

## 4. Spójność nowego przepływu (zrzuty `marta-07…22`, kod)
Start → Przygotowanie → Nagranie (Zakończ nagranie, Esc) → Posłuchaj i popraw (surowe nagranie, wątpliwości na osi, Wytnij / Nagraj poprawkę / Cofnij) → Miks (próbka, „Akceptuję — miksuj całość”) → odsłuch całości z cięciem na gotowym miksie → „Zapisz odcinek (WAV + MP3)” → Gotowe (Pokaż w folderze, Nowy projekt, Wróć do odsłuchu). Przyciski, skróty i krok na pasku zgadzają się z ekranami. Odsłuchy są dwa (surowy i po miksie); to świadoma zmiana wobec decyzji `montaz.md` (wariant D), działa, ale laik słucha dwa razy.

## 5. Blokery wydania
1. **Wersja i README.** Program, instalator i okno „O programie” powiedzą 0.9.0; README mówi 0.4.0 i myli. Propozycja: podbić `CMakeLists.txt:2` na 1.0.0 przy scalaniu i zastąpić README krótką instrukcją (3 akapity, odesłanie do Pomocy). 15 minut.
2. **Brak przejścia A–F na Windows z SSL 2** (w tym zawieszenie po „Nowym podejściu” z 27.11, naprawione w #146/#149 tylko testami). To nadal największe ryzyko. Propozycja: Adrian wykonuje A, B, D, „5× nowe podejście” na instalatorze z gałęzi wydania; nic nowego nie scalać po tym teście poza poprawkami z niego.
3. **Sprzeczny tekst na ekranie Gotowe.** Na zrzucie done: „Miks jest gotowy. Posłuchaj 3 miejsc na osi (pierwsze 0:02) — nie wymagają poprawki”, pomarańczowy, a na tym ekranie nie ma osi; werdykt radzi słuchać i jednocześnie uspokaja. Źródło: `review.verdictLine()` w `doneVerdict()` (`ReviewComponent.h:1413`). Propozycja: na Gotowe nie pokazywać werdyktu o miejscach na osi (miejsca były do rozstrzygnięcia przed zapisem); zielone „Gotowe do publikacji”, gdy brak błędów. Jeżeli to artefakt trybu podglądu, potwierdzić na prawdziwym zapisie.

## 6. Ważne, nieblokujące
- **Nazwa pliku do publikacji:** `t2__miks-3.wav` / `.mp3` (`ReviewComponent.h:2623–2632`). Laik wysyła to na hosting; „__miks-3” wygląda na plik roboczy. Lepiej `Nazwa odcinka.mp3`, a numer tylko przy kolizji. Tytuł w ID3 to nazwa nagrania, więc jest poprawny.
- **Numer odcinka (TRCK) i tytuł:** pole „Autor” jest, ale numeru odcinka i tytułu osobnego od nazwy pliku laik nie ustawi. Dla pierwszego odcinka wystarczy; przy serii brakuje.
- **Po zapisie nie wiadomo, co dalej:** brak zdania „wgraj plik MP3 do swojego hostingu” (rozumiem, że publikacja jest po 1.0, ale jedno zdanie pomogłoby laikowi).
- Brak podpisu: ostrzeżenie SmartScreen opisane w Pomocy, ale nie na stronie pobierania; do dopisania na stronie sprzedaży (D4).
- Lista ostatnich nagrań 8 pozycji, jeden folder (bez zmian od 27.11).

## 7. Czego laik oczekiwałby, a nie ma (po 1.0)
Okładka w MP3; wybór folderu zapisu odcinka przy zapisie (jest tylko „Folder nagrań” w Ustawieniach); numer odcinka; sprawdzanie aktualizacji; zapis projektu z ustawieniami miksu (poza „Zapamiętaj brzmienie”); rozmówca/gość; metronom (1.1); eksport krótkiego „zwiastuna”.

## 8. Drobne
- Pasek kroków ma 5 pól z „Ekran startowy”, a w opisie jest „4 kroki”; w Gotowe świeci „Miks”, nie „Zapis” (spójne z nazwą „04 / ZAPISANE”, ale warto ujednolicić numerację: Posłuchaj to „03”, Miks „04”, Gotowe też „04”).
- Tooltip `ReviewComponent.h:859` i podpowiedź asystenta `MainComponent.h:2973` mówią „Dalej: miks” także tam, gdzie przycisk to „Zapisz odcinek” lub „Akceptuję”; sprawdzić kontekst.

## 9. Nie dało się sprawdzić
Windows, SSL 2, prawdziwy mikrofon, MP3 (koder tylko w Windows, na zrzutach „MP3 nie powstał”, więc tagów nie widziałem w pliku; tylko test `id3-test` w kodzie), instalator, `ci.sh`, czas miksu 60 min, wygląd tekstów JUCE po angielsku. Zrzuty z katalogu `zrzuty/` wykonali inni członkowie zespołu; oceniłem `marta-07, 14, 19, 21`.
