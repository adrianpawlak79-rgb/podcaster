# Audyt UX i wyglądu przed 1.0 (29.11.2026), gałąź `claude/posluchaj-calosci`

Zrzuty: `Docs/zespol/audyt/zrzuty/ux-wyglad-<tryb>[-small].png`. Mam wszystkie 26 trybów w 1280×800 i 960×640, ekran Xvfb :222.
Uwaga do narzędzia: `przewodnik-posluchaj`, `przewodnik-miks` i `przewodnik-gotowe` **trzeba uruchamiać z `t2.wav`** (`Source/Main.cpp:93-97` używa fixture). Bez pliku pokazują ekran Przygotowania bez dymka. Instrukcję w WSPOLNE.md/AGENTS.md trzeba poprawić.

## 1. Werdykt: GOTOWE PO POPRAWKACH
Nowa kolejność kroków działa i jest zrozumiała. „Posłuchaj i popraw” jest czytelny, a pomoc i samouczek są dobre. Na ekranie nagrania wciąż jednak widać sprzeczne stany, a w trybie poprawki są mylące wyjścia.

## 2. Ocena: 7/10 (27.11: UX 6/10, wygląd 6/10)
Co poprawiono od 27.11:
- start: brak ucięcia „Promp…”, przycisk „Sprawdź sprzęt” już nie zasłania tekstu;
- miks: przełącznik „Przed miksem | Po miksie” to teraz prawdziwe przyciski, zaawansowane ustawienia są zwinięte, „Ustawienia domyślne” widać w 960;
- Gotowe: powód braku MP3 jest na ekranie, głośność −16 LUFS (stereo);
- lampka w 960 ma napis (GOTOWY/SŁUCHAM/PAUZA);
- „Zakończ nagranie” to jedna nazwa;
- w poprawce przed startem jest szare „GOTOWY”;
- ustawienia mają „Zamknij ustawienia”;
- nowa pomoc w trzech zakładkach, łącznie z „Gdy coś nie działa”.

## 3. Blokery wydania
**B1. Nagranie: trzy sprzeczne stany naraz (z 27.11 B1, poprawione tylko częściowo).**
- Zrzuty: `ux-wyglad-prompter-rec.png`, `ux-wyglad-prompter-znaczki-small.png`.
- Co widać: przy 00:00 jednocześnie są czerwone „● REC”, „● NAGRYWANIE · ostatnie 10 s”, plakietka „ZACZNIJ CZYTAĆ”/„CZEKAM NA GŁOS”, lampka „SŁUCHAM” i „Sprawdzam wejście — powiedz coś”. Laik nie wie, czy już nagrywa.
- Propozycja: dopóki nie ma głosu, wszędzie szare „Czekam na głos — jeszcze nic nie zapisuję”. Czerwień dopiero od pierwszej sekundy nagrania.

**B2. Poprawka (czerwona linia): mylące wyjścia (z 27.11 W5, bez zmian).**
- Zrzuty: `ux-wyglad-poprawka-linia*.png`.
- Na ekranie naraz są „← Przygotowanie”, „Wróć”, „Wstecz”, „Dalej”, „A−”, „A+” i „Lustro”. „Wstecz/Dalej” przewijają tekst, a wyglądają jak nawigacja kroków. Stopka mówi „Esc — zakończ nagranie”, a nie „anuluj poprawkę”. Nie ma widocznego „Anuluj poprawkę”.
- Ślepy zaułek: nie wiadomo, jak wrócić do „Posłuchaj i popraw” bez nagrywania.
- Propozycja:
  - w trybie poprawki ukryć „← Przygotowanie” i Wstecz/Dalej (albo podpisać ↑/↓);
  - dodać „Anuluj poprawkę (Esc)”, który wraca do odsłuchu.

## 4. Ważne, nie blokuje
1. **Panel „TEKST: bez tekstu”, choć prompter pokazuje tekst.**
   - Gdzie: `prompter-rec`, `poprawka-linia` (w `wskazanie`/`znaczki` jest poprawnie „wers 4 z 7”).
   - Sprzeczne. Pokazywać „wers 1 z N”.
2. **„Posłuchaj i popraw”: panel obiecuje „Zostaw, Wytnij albo Nagraj poprawkę”, a te przyciski są dopiero po kliknięciu znacznika** (`posluchaj-znaczniki`).
   - Przy wejściu w panelu jest duża pusta przestrzeń.
   - Propozycja: od razu pokazać kartę pierwszego miejsca albo przycisk „Pokaż pierwsze miejsce”.
3. **Po cięciu dwie linie statusu, pierwsza wcięta o spację** („ Brak zaznaczenia…”, `posluchaj-po-cieciu`). Licznik „wątpliwości w 4 miejscach” się nie zmienia.
4. **„Pokaż w folderze” na kroku „Posłuchaj i popraw”, przed zapisem.**
   - Laik nie wie, co tam znajdzie.
   - Propozycja: ukryć albo przemianować na „Pokaż surowe nagranie”.
5. **Gotowe: komunikat „Posłuchaj 3 miejsc na osi (pierwsze 0:02) — nie wymagają poprawki” jest niejasny.**
   - Na tym ekranie nie ma osi. Nie wiadomo, po co słuchać, skoro poprawki nie są potrzebne.
   - Propozycja: „Gotowe do publikacji. Jeśli chcesz, odsłuchaj 3 miejsca w kroku Miks”.
6. **Dymek samouczka Gotowe** („otwiera folder z plikami WAV i MP3”) zasłania ostrzeżenie „MP3 nie powstał” i mu przeczy (`przewodnik-gotowe*`).
7. **Miks 960** (`tor-small`):
   - tytuły kafli ucięte („Usuwanie t…”), opisy kończą się „…”;
   - tekst panelu „Co zrobił miks” chowa się pod „Wróć do odsłuchu”.
8. **Powtórki po R** (`review-ciecia`):
   - żargon „Po R: 3 miejsca”, „przesłuchałem je od nowa”;
   - przycisk „Wytnij zaznaczone (2)” przy jednej widocznej pozycji listy.
   - Z 27.11 W2, bez zmian.
9. **Prompter przed nagraniem:** „Automatyczne śledzenie tekstu jest wyłączone… Zainstaluj program instalatorem.” Na Linuksie to zapewne brak modelu. Sprawdzić, czy na Windows z instalatora ten komunikat nie pojawia się nigdy.
10. **Nazwy kroku:** pasek mówi „Posłuchaj i popraw”, a przyciski i stopki „Wróć do odsłuchu”. Gotowe ma nagłówek „04 / ZAPISANE”, a podświetlony jest kafel Miks. Lepiej „← Posłuchaj i popraw”.

## 5. Drobne
- Ikona kroku „Posłuchaj i popraw” nadal wygląda jak „(0” (z 27.11 pkt 9).
- Ustawienia:
  - nagłówek „01 / PRZYGOTOWANIE”;
  - pusty szary prostokąt miernika obok „Mikrofon” (bez zmian);
  - „ekranie Gotowe” w opisie wzorca, a ekran nazywa się „Odcinek zapisany”.
- W 960 „Posłuchaj zaznaczenia” skraca się do „Posłuchaj”, a „Odtwórz”/„Zakończ nagranie” w prompterze to same ikony ▶ ■ (z 27.11 B2, częściowo).
- Przygotowanie 960: „Nie dodano tekstu — możesz czytać swobodnie.” łamie się drobnym pismem (bez zmian).
- Nazwa pliku `t2__miks-N.wav` z podwójnym podkreśleniem. Tryb `done` dopisuje kolejne pliki do `Tests/`.
- W poprawce etykieta „stąd nagrasz” leży na fali, przy niskim kontraście w 960.

## 6. Co jest dobrze
- Pomoc „Jak to działa” ma trzy zakładki, „Pokaż mi na ekranie” i „Samouczek”. W obu rozmiarach nic nie jest ucięte.
- Powitanie i dymki asystenta: krótkie, z „1 z N”, „Zakończ” i „Wyłącz asystenta”, strzałka wskazuje właściwy element.
- „Posłuchaj i popraw”: jasny opis, stan przycisków zależy od zaznaczenia, legenda znaczników i podpowiedź pod falą.
- Paleta i typografia są spójne na wszystkich ekranach.

## 7. Czego nie sprawdziłem
- Windows (skalowanie 125/150 %, Segoe UI) i animacje na żywo.
- Prawdziwy przebieg xdotool, czyli co faktycznie robi Esc w poprawce: wniosek w B2 opieram na stopce.
- `przewodnik-*` z drugimi krokami (`-3`, `-2`, `-4`, `nagranie-powtorz`), bo nie ma ich na liście w AGENTS.md.
