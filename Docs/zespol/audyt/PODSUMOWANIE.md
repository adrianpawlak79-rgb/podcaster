# Audyt 29.11: podsumowanie kierownika

## Werdykt i oceny
Wszyscy: GOTOWE PO POPRAWKACH.

| Rola | Ocena teraz | Ocena 27.11 |
|---|---|---|
| Produkt | 7,5 | 6 |
| UX i wygląd | 7 | 6 |
| QA | 7 | — |
| Dźwięk | 8 | 7 |
| Integracja | 8 | 6 |
| Kreatywny | 7,5 | 6 |
| Marta | 6 | — |
| Tomek | 5 | — |

## Blokery (P1)
1. **Poprawka odrzucana przy wejściu stereo** (QA B1). Przed wstawieniem ujednolicić kanały i format. Plik nieudanej poprawki ma trafić do „surowe”. Komunikat po polsku, bez krzaków.
2. **Ekran Gotowe:**
   - zamiast pomarańczowego „Posłuchaj 3 miejsc… nie wymagają poprawki” gratulacje i krótki werdykt;
   - nazwa pliku taka jak tytuł odcinka;
   - pełna ścieżka zapisu i przycisk „Kopiuj ścieżkę”.

   Zgłosili to wszyscy.
3. **Klawisz R:** teksty mają mówić, że R robi pauzę (pomoc, podpowiedzi, samouczek).
4. **Ekran nagrania:**
   - jeden prawdziwy stan przy 00:00, bez REC i NAGRYWANIE przed startem (sprawdzić, co jest artefaktem podglądu);
   - „bez tekstu” przy widocznym tekście;
   - komunikat o braku śledzenia tekstu nie może straszyć ani mówić „zainstaluj”.
5. **Nagranie poprawki:**
   - jedno wyjście „Anuluj poprawkę” (wraca do „Posłuchaj i popraw”);
   - ukryć „← Przygotowanie”, „Wstecz” i „Dalej” w tym trybie;
   - poprawny opis Esc.
6. **Usuwanie tła (AI):**
   - próg włączania bezpieczniejszy, mierzony medianą pauz albo progiem 40 dB;
   - przycinanie ciszy działa też przy tle;
   - sprawdzić ucinanie cichych końcówek słów, np. domieszką albo łagodniejszym ustawieniem w Studyjnym.
7. **Karta „Przed nagraniem”** (życzenie Adriana):
   - przypomnienie: wyłącz TV i radio, zamknij okno, wycisz telefon, załóż słuchawki, zachowaj odległość od mikrofonu;
   - 3-sekundowy pomiar ciszy: zielone „cicho” albo pomarańczowe „słyszę tło”, z przyciskiem „Sprawdź jeszcze raz”;
   - opcja „Nie pokazuj za każdym razem”.
8. **Wydanie:**
   - wersja 1.0.0;
   - nowe README z instrukcją SmartScreen;
   - sprawdzenie w workflow, czy tag zgadza się z wersją.

## Ważne, nie blokują (P2)
- **Spójne nazwy:**
  - „odcinek” zamiast „projekt”;
  - „Nagraj poprawkę” zamiast „Popraw fragment”;
  - nazwa kroku „Posłuchaj i popraw” zgodna z przyciskami „Wróć do…”;
  - „Po R” → zwykłe słowa.
- **Samouczek przywraca wybory użytkownika** (podkład, tryby) i sprząta projekt próbny.
- **„Posłuchaj i popraw”:**
  - przyciski przy wątpliwościach widoczne bez klikania;
  - bez „Pokaż w folderze” przed zapisem;
  - jedna linia statusu.
- **Krótsze teksty:** powitanie do 3 zdań, pomoc w krótszych akapitach.
- **Kreator sprzętu:** „Dalej” wyróżnione, „Pomiń” drugorzędne. Ustawienia: opis paska poziomu.
- **Miks w 960×640:** pełne nazwy kafli.
- **Przygotowanie przy „Głos z podkładem”:** widoczny przycisk „Dodaj muzykę”. Sprawdzić, czy to nie artefakt podglądu.
- **Miks mówi wprost, że usunie hałas tła,** i co dzieje się z muzyką.
- **Zapis zmian bez utraty jakości** (format i kanały jak w oryginale). Cofnij po zapisie: wyczyścić historię.

## Po 1.0
- intro i outro;
- biblioteka muzyki;
- wideo z okładką na YouTube;
- wybór folderu przy zapisie;
- wtyczka neuronowa;
- tempo i klik;
- lektor.
