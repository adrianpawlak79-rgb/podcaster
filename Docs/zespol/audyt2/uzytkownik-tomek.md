# Audyt 2 – użytkownik Tomek (handlowiec, krótki podcast motywacyjny z muzyką)

**Werdykt:** GOTOWE PO POPRAWKACH. Muzyka i ekran końcowy są wreszcie zrozumiałe, ale dalej nie wiem, czy muzyka ląduje w gotowym pliku i jak głośno.
**Ocena: 6,5/10** (27.11: 5/10).

## Co się poprawiło
- **Muzyka w przygotowaniu** (`tomek-prepare-music.png`): jest karta „Podkład muzyczny” z przyciskiem „Dodaj muzykę” i listą formatów (MP3 też). O to chodziło.
- **Nagrywanie z podkładem** (`tomek-prompter-podklad.png`): widzę tytuł utworu, pasek 01:12/03:40 i fioletowy pasek „PODKŁAD” pod głosem. Czuję, że muzyka gra.
- **Hałas przed nagraniem** (`tomek-przed-nagraniem-tlo.png`): „Słyszę dźwięki w tle (np. telewizor). Wycisz je i sprawdź jeszcze raz” plus „Nagrywaj mimo to”. Krótko i po ludzku, super. Lista „wyłącz telewizor, zamknij okno…” w jednej linii – przeczytałem.
- **Miks mówi o hałasie** (`tomek-review.png`): „Studyjny i Mocny ściszają hałas tła (telewizor, wentylator)”. Wiem, co wybrać.
- **Gotowe** (`tomek-done.png`): pełny folder, „Kopiuj ścieżkę”, „Pokaż w folderze”, „Jak w podcastach (stereo)” zamiast samych LUFS. Nazwa bez `__miks`.
- Przycisk w miksie mówi „Zapisz odcinek (WAV + MP3)” – jasne, co dostanę (na Windowsie).

## Co dalej przeszkadza
1. **Brak suwaka „głośność muzyki”.** Ani w przygotowaniu, ani w miksie. Na nagraniu panel pisze „Podkład: do słuchawek” – czyli muzyka jest tylko w słuchawkach i NIE będzie w odcinku? Dla mnie to kluczowe i dalej niejasne.
2. **Miks nic nie mówi o muzyce.** Lista 7 punktów po prawej jest o głosie; o podkładzie (czy jest, czy ścisza się pod głosem) – zero. Lista nadal za długa.
3. **Nazwa pliku „t2 (2).wav”.** Lepsza niż `t2__miks.wav`, ale „(2)” wygląda jak kopia. Wolałbym nazwę odcinka + data.
4. **Nadal brak napisu „Gotowe do wrzucenia na Spotify/YouTube”** i ani słowa o obrazku do YouTube.
5. Na Linuksie (test) pomarańczowe „MP3 nie powstał” – na Windowsie podobno będzie, nie sprawdzę.

## Co nowego (minusy)
- Na nagraniu z podkładem: REC przy zegarze 00:00 i jednocześnie napis „ZACZNIJ CZYTAĆ” – nie wiem, czy już nagrywa. Duży szary guzik „REC” wygląda na nieaktywny.
- Na „Przed nagraniem” są dwa poziomy przycisków („Sprawdź jeszcze raz/Nagrywaj mimo to” i niżej „Nagraj”) – trochę się gubię, który kliknąć.
- W miksie przy „Delikatny” pisze, że hałasu nie ścisza – OK, ale domyślny jest „Studyjny”? Dobrze, tylko tego nie widać wprost.

## 5 rzeczy do poprawy
1. Suwak „Głośność muzyki w odcinku” + jasna informacja „muzyka będzie w gotowym pliku / tylko w słuchawkach”.
2. W miksie jedna linijka o muzyce: „Muzyka ściszana, gdy mówisz” (ducking) i odsłuch z muzyką.
3. Ekran Gotowe: „Gotowe do wrzucenia na Spotify” + ładna nazwa (odcinek + data, bez „(2)”), MP3 zawsze.
4. Skrócić listę „Co zrobił miks” do 2 zdań, resztę pod „Więcej”.
5. Nagrywanie: jeden stan – albo „Nagrywam” z biegnącym czasem, albo „Gotowy”; usunąć sprzeczne REC/00:00/„Zacznij czytać”.

## Czy zapłaciłbym?
Teraz bliżej: jednorazowo ok. 50 zł. Gdyby był suwak muzyki z automatycznym ściszaniem i MP3 „pod Spotify” – 80–100 zł jednorazowo. Abonamentu nie.

## Czego nie sprawdziłem
- Nie uruchomiłem żywej aplikacji (xdotool, PulseAudio, espeak) – tylko podglądy `--preview-ui` w 1280×800; 960×640 nie zrobiłem.
- Nie słyszałem, czy muzyka faktycznie jest w pliku i czy telewizor znika.
- Zrzuty: `zrzuty/tomek-{prepare-music,prompter-podklad,przed-nagraniem,przed-nagraniem-tlo,review,done}.png`. Pliki z ekranu Gotowe w `Tests/` usunięte.
