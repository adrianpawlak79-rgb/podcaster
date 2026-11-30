# Audyt, runda 2 (30.11): podsumowanie kierownika

## Oceny

| Rola | Ocena | Runda 1 | Werdykt |
|---|---|---|---|
| Dźwięk | 9 | 8 | gotowe do wydania |
| Wydanie | 9 | 8 | gotowe do wydania |
| Teksty | 8,5 | 7,5 | gotowe do wydania |
| UX i wygląd | 8 | 7 | gotowe do wydania |
| QA | 8 | 7 | gotowe do wydania |
| Produkt | 8 | 7,5 | gotowe po poprawkach |
| Marta | 7 | 6 | — |
| Tomek | 6,5 | 5 | — |

Blokery z rundy 1 są zamknięte.

## Do poprawy przed 1.0 (runda 3, krótka)
1. **Czerwona linia w nagraniu poprawki nie przesuwa się** (QA). Życzenie Adriana, MUSI działać.
2. **W trakcie nagrywania poprawki:**
   - przycisk „Anuluj poprawkę” (Esc = anuluj, spacja = zakończ);
   - bez przycisku „Pauza”;
   - bez licznika REC w oknie „Wstawić?”.
3. **Poprawka po zapisie odcinka:**
   - jasny komunikat, że gotowy plik trzeba zapisać ponownie;
   - „Cofnij” przywraca znaczek gotowego pliku.

   Pliki „(2)”, „(3)” w „Gotowe odcinki”: nadpisywać plik tego samego nagrania zamiast mnożyć kopie (stary trafia do „surowe”).
4. **„Zostaw oryginał”:** sprzątać też `.dziennik.txt`.
5. **„Nagraj od nowa” po poprawce:** zachować tryb promptera.
6. **Przycinanie ciszy:** próg 12 → 18 dB, żeby nie ucinać cichego końca. Test.
7. **Stereo → mono w poprawce:** gdy jeden kanał jest pusty, brać kanał z sygnałem, a nie średnią (−6 dB).
8. **Podkład:**
   - napis „Podkład: do słuchawek” zamienić na jasny („Muzyka w słuchawkach i w gotowym odcinku”);
   - w miksie jedno zdanie o głośności muzyki;
   - lista „Co zrobił miks” skrócona do 2–3 punktów.
9. **Drobne:**
   - dwa przyciski przy ostrzeżeniu o hałasie: zostaje jeden;
   - „Esc — wróć do nagrania” → „(nagranie zostaje)”;
   - kafel „Zapis/Gotowe” podświetlony na końcu;
   - „mów ok. dłoń od mikrofonu” → „mów z odległości dłoni od mikrofonu”;
   - „wzorzec” → „brzmienie”;
   - wzmianka o zmienionym `denoise.c` w LICENCJE.txt.

## Po 1.0
- suwak głośności muzyki;
- intro i outro;
- numer odcinka w tagach ID3;
- odsłuch ogona telewizora po słowie (RNNoise) na prawdziwym nagraniu.
