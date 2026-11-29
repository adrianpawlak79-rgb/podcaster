# Audyt przed wydaniem 1.0 (29.11.2026, runda 2): wspólne zasady

## Co sprawdzamy
- **Wersja kandydująca do 1.0:** gałąź `claude/posluchaj-calosci`. To `main` plus nowa kolejność kroków:
  Przygotowanie → Nagranie → Posłuchaj i popraw → Miks → zapis.
- **Kod:** `/home/user/podcaster/.claude/worktrees/agent-a3f9b5cb5735c0be1`. Tylko do czytania.
- **Gotowy program (Linux):** `/home/user/build-audit/ZieloneSwiatlo_artefacts/Release/Zielone swiatlo`.
  - Nie przebudowuj go, inni agenci używają tego samego.
  - Jeśli musisz coś zbudować (np. test), rób to w `/tmp/<twoja-rola>` z `-j1`.
- **Ostatnie zmiany:**
  - historia PR #143–#158 na `main`;
  - plan i decyzje: `git -C /home/user/podcaster show origin/claude/zespol:Docs/zespol/PLAN-1.0.md` oraz `Docs/zespol/decyzje/montaz.md` (ta sama gałąź);
  - poprzednie raporty z 27.11: `Docs/zespol/raporty/*.md` (gałąź `claude/zespol`).

## Narzędzia
- **Zrzuty ekranu:**
  - uruchom własny ekran: `Xvfb :<twój nr> -screen 0 1400x900x24 &`;
  - zrób zrzut: `DISPLAY=:<nr> "<program>" --preview-ui plik.png <tryb> [Tests/t2.wav]`;
  - lista trybów jest w `AGENTS.md` w worktree. Tryby inne niż review/edit/tor/done/posluchaj* uruchamiaj bez pliku wav.
  - `Tests/t2.wav` leży w `/home/user/podcaster/Tests/`.
- **Prawdziwa aplikacja (opcjonalnie):** xdotool z odstępami ~150 ms. Okno zamykaj wyłącznie przez `pkill -x "Zielone swiatlo"`, NIGDY `pkill -f`. Na koniec zatrzymaj własny Xvfb przez `kill <PID>`.

## Zasady
- Nie zmieniaj kodu i nic nie commituj.
- **Raport:** po polsku, w `/home/user/podcaster/Docs/zespol/audyt2/<rola>.md`, najwyżej ok. 80 linii. Zawiera:
  1. werdykt: GOTOWE DO WYDANIA / GOTOWE PO POPRAWKACH / NIEGOTOWE, z jednym zdaniem dlaczego;
  2. ocenę 0–10 i porównanie z oceną z 27.11;
  3. blokery wydania (z dowodem: plik:linia, zrzut, pomiar) i propozycją rozwiązania;
  4. rzeczy ważne, ale nieblokujące;
  5. drobne;
  6. czego nie dało się sprawdzić.
- **Zrzuty:** w `/home/user/podcaster/Docs/zespol/audyt2/zrzuty/<rola>-*.png`.
- **Wydajność kontenera:** 4 CPU i 15 GB, a pracuje kilka osób naraz. Nie uruchamiaj ciężkich buildów. Nie puszczaj `Tests/ci.sh` (robi to tylko tester).

## Runda 2
- **Co sprawdzamy:** wersja po poprawkach z audytu (gałąź `claude/posluchaj-calosci`, commit 6660283, wersja 1.0.0). Program w `/home/user/build-audit` jest już przebudowany z tej wersji.
- **Punkt odniesienia:**
  - raporty z rundy 1: `/home/user/podcaster/Docs/zespol/audyt/<rola>.md`;
  - lista poprawek z rundy 1: `/home/user/podcaster/Docs/zespol/audyt/PODSUMOWANIE.md`.
- **Co zawiera twój raport:**
  - które twoje uwagi z rundy 1 są naprawione, a które nie;
  - co nowego się zepsuło;
  - werdykt.
- **Nowe tryby podglądu:** `przed-nagraniem`, `przed-nagraniem-tlo`, `poprawka-linia` (pełna lista w AGENTS.md).
- **Ekran Gotowe:**
  - uruchamiasz go z `Tests/t2.wav`;
  - tworzy pliki w `/home/user/podcaster/Tests/` (folder „Gotowe odcinki”, plik `t2.gotowe.txt`), które trzeba potem usunąć.
