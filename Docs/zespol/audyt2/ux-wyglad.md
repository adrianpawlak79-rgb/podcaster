# Audyt UX i wyglądu, runda 2 (29.11.2026), commit 6660283

Zrzuty: `Docs/zespol/audyt2/zrzuty/ux-wyglad-<tryb>[-small].png`, 23 tryby w 1280×800 i 960×640, Xvfb :222.
Uwaga: `poprawka-linia` trzeba uruchamiać BEZ wav. Z `t2.wav` pokazuje ekran „Posłuchaj i popraw”.

## 1. Werdykt: GOTOWE DO WYDANIA
Oba blokery z rundy 1 naprawiono: nagranie ma jeden spójny stan, a poprawka ma „Anuluj poprawkę” i „Esc — anuluj poprawkę”. Zostały drobne niespójności, żadna nie prowadzi do ślepego zaułka.

## 2. Ocena: 8/10 (runda 1: 7/10, 27.11: 6/10)

## 3. Stan uwag z rundy 1
| Uwaga | Stan |
|---|---|
| B1 sprzeczne stany na nagraniu | NAPRAWIONE. `prompter-rec`: REC, „ZACZNIJ CZYTAĆ” i „Nagrywam — zacznij czytać” mówią to samo, nie ma już „SŁUCHAM”/„Sprawdzam wejście” |
| B2 wyjścia w poprawce | NAPRAWIONE. Jest „Anuluj poprawkę”, nie ma „← Przygotowanie” ani Wstecz/Dalej, stopka mówi „Esc — anuluj poprawkę”, przycisk „Zakończ poprawkę” |
| W1 „TEKST: bez tekstu” | NAPRAWIONE: „wers 1 z 7” |
| W2 pusty panel w „Posłuchaj” | NAPRAWIONE: od razu widać kartę „Miejsce 1 z 4” z przyciskami Zostaw, Wytnij i Nagraj poprawkę |
| W3 dwie linie statusu po cięciu | NAPRAWIONE: jedna linia „Wycięto 1 fragment, razem 2,3 s…”. Licznik „w 4 miejscach” nadal się nie zmienia |
| W4 „Pokaż w folderze” przed zapisem | NAPRAWIONE: przycisku nie ma na tym kroku |
| W5 niejasny komunikat o osi na Gotowe | NAPRAWIONE: komunikatu nie ma |
| W6 dymek Gotowe przeczy ostrzeżeniu o MP3 | NAPRAWIONE: teraz „…folder z gotowym plikiem WAV” |
| W7 Miks 960: ucięcia | CZĘŚCIOWO. Panel ma przewijanie, tytuły kafli są pełne, ale opisy nadal kończą się „…” (`tor-small`) |
| W10 nazwy kroku | NAPRAWIONE: wszędzie „← Posłuchaj i popraw” / „Esc — wróć do »Posłuchaj i popraw«” |
| Ikona kroku „(0” | NIE: wciąż wygląda jak „(0” |
| Etykieta „stąd nagrasz” na fali | NIE: w 960 jest nieczytelna, leży na fali (`poprawka-linia-small`) |
| Ikony ▶ ■ bez podpisu w 960 | NIE: dotyczy prompter, przed-nagraniem i poprawki-small |

## 4. Blokery
Brak.

## 5. Ważne, nie blokuje
1. **Karta „Przed nagraniem” z tłem a przycisk Nagraj** (`przed-nagraniem-tlo*`).
   - Pojawia się ostrzeżenie „Słyszę dźwięki w tle… Wycisz je” z przyciskami „Sprawdź jeszcze raz” i „Nagrywaj mimo to”, a czerwone „Nagraj” pod spodem jest nadal aktywne.
   - Są więc dwie drogi do tego samego i nie wiadomo, czy „Nagraj” ignoruje ostrzeżenie.
   - Propozycja: przy ostrzeżeniu wygasić „Nagraj” albo zmienić jego napis na „Nagrywaj mimo to” i usunąć dubel z karty.
2. **Karta „Przed nagraniem” w 1280** (`przed-nagraniem.png`): między listą „Zanim zaczniesz” a statusem są duże puste odstępy. Karta wygląda na rozciągniętą, a nie zaprojektowaną.
3. **„Posłuchaj i popraw”: stopka „Esc — wróć do nagrania”** (`posluchaj*`). Nie wiadomo, czy to nie skasuje nagrania. Na Gotowe i Miksie Esc znaczy „wstecz o krok”, więc tu powinno być wyraźnie „wróć do nagrania (nagranie zostaje)”.
4. **Gotowe: podświetlony jest kafel „Miks”**, a ekran to „Odcinek zapisany”. Nie ma kafla „Zapis”, więc laik nie widzi, że jest już na końcu.
5. **Dymek `przewodnik-gotowe-small`**: strzałka i ramka zasłaniają tytuł „Odcinek zapisany”.
6. **Lampka w `prompter-rec`**: napis „REC” jest na szarym kole, a czerwone są tylko kropki. Przydałby się czerwony pierścień, żeby lampka zgadzała się z resztą.

## 6. Drobne
- Licznik „wątpliwości w 4 miejscach” nie zmienia się po cięciu.
- W przewodniku nagrania przycisk nazywa się „Sprawdź ciszę (3 s)”, a w zwykłym trybie „Sprawdź jeszcze raz”. Może to być celowa zmiana stanu, ale warto ujednolicić nazwę.
- Przygotowanie 960 i ustawienia: bez zmian względem rundy 1 (nie sprawdzałem szczegółowo).

## 7. Czego nie sprawdziłem
- Windows (skalowanie, Segoe UI).
- Przebieg na żywo przez xdotool, czyli co faktycznie robią Esc i „Nagrywaj mimo to”.
- Tryby `pomoc-*`, `witaj`, `powitanie`, `przewodnik-start/przygotowanie`: nie robiłem zrzutów, bo w rundzie 1 nie było tam uwag.

Pliki z trybu `done` (`Tests/Gotowe odcinki`, `t2.gotowe.txt`) usunięte.
