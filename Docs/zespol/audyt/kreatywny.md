# Audyt 29.11.2026: dyrektor kreatywny (teksty, ton, marka)

Wersja: `claude/posluchaj-calosci`. Zrzuty: `Docs/zespol/audyt/zrzuty/kreatywny-*.png` (witaj, witaj-small, powitanie, pomoc, pomoc-skroty, posluchaj, review, done). Xvfb :226, zatrzymany.

## 1. Werdykt: GOTOWE PO POPRAWKACH
Większość blokerów z 27.11 jest naprawiona (nazwa w oknie, „Ustawienia”, „Powtórki”, polskie znaki, przecinek i „−”, „Folder nagrań…”), ale w pomocy i podpowiedziach zostało jedno zdanie, które mija się z działaniem programu (R), a „projekt” i „Popraw fragment” nadal mieszają nazwy.

## 2. Ocena: 7,5/10 (27.11: 6/10)
Pierwsze wrażenie jest dobre: ekran startowy bez ucięć (także 960×640), powitanie „Cześć!” krótkie, ton ciepły, pięć kroków w jednej kolejności wszędzie (pasek, pomoc, samouczek).

## 3. Blokery wydania
1. **R opisany odwrotnie niż działa.** `PrompterComponent.h:629-632` (`repeatLine` w trakcie nagrania: `pauseRecording()` i wybór wersu), czyli nagranie staje i trzeba kliknąć „Nagraj od linii”. A teksty mówią „nagranie leci dalej”: `PrompterComponent.h:661` (tooltip), `HelpComponent.h:53` i `:79`, `MainComponent.h:749`. Sprzeczne z samouczkiem (`MainComponent.h:2959`: „Nagranie stanie na początku wersu”). Użytkownik nagrywa, naciska R i czeka, aż „poleci dalej”. Poprawić na „Nagranie staje na pauzie; kliknij „Nagraj od linii”, gdy jesteś gotowy” (patrz tabela). Do potwierdzenia przez testera na żywo, ale kod jest jednoznaczny.
2. **„Projekt” obok „odcinek”.** Pole nazywa się „Odcinek”, domyślna nazwa „Nowy odcinek”, a: `StartComponent.h:144` „NOWY PROJEKT”, `:248`, `HelpComponent.h:48`, `ReviewComponent.h:465,468,469,847,848,1911`. Przycisk „Nowy projekt” na ekranie końcowym to pierwsza rzecz po sukcesie. Jedno słowo: **odcinek**.
3. **Okno „Wrócić do nagrania?”** (`ReviewComponent.h:1909-1912`) ma przycisk „Popraw fragment”, a wszędzie indziej to „Nagraj poprawkę”. Tester z 27.11 wskazał to samo.

## 4. Ważne, nieblokujące
- **Ekran końcowy: ton ostrzeżenia dla dobrej wiadomości.** `DSP/TakeReview.h:577` daje pomarańczowe „Posłuchaj 3 miejsc na osi (pierwsze 0:02) — nie wymagają poprawki” zaraz pod „Odcinek zapisany”. „Na osi” to żargon, a pomarańcz każe się bać. Zamiana: „Możesz publikować. Jeśli chcesz, posłuchaj 3 miejsc (pierwsze 0:02)”. Brak gratulacji; ekran jest suchy (zrzut `kreatywny-done.png`).
- **Nazwa pliku „t2__miks-6.wav”** (podwójne podkreślenie, numer): `ReviewComponent.h:2623,2632`. Lepiej „t2 (miks).wav”.
- **Żargon w kreatorze:** „Przydźwięk”, „Przesłuch słuchawek”, „dBFS” (`WizardComponent.h:264-270`). Na ekranie końcowym „dBTP” (`ReviewComponent.h:1523`, mały druk, więc OK, ale „szczyt” wystarczy). Nazwa „wzorzec brzmienia” (`MainComponent.h:399,1619,1630`, `ReviewComponent.h:1402`) jest techniczna; „moje brzmienie” (jak proponowałem 27.11).
- **Lampka „GOTOWY” / „SŁUCHAM”** (`MainComponent.h:157,159,1423`): wielkie litery, rodzaj męski. „Gotowe”, „Słucham”.
- **Rodzaj męski w tekstach do użytkownika:** `PrompterComponent.h:1203` „jeszcze nie czytałeś” → „jeszcze nie czytasz”/„tego wersu jeszcze nie ma”.
- **Pomoc „Nagranie”** (`HelpComponent.h:47-68`): ściany tekstu, krok „Posłuchaj i popraw” ma 9 zdań i uwagę o „Nagraj od linii”. Okno pomocy ucina czwarty krok pod przewijaniem (zrzut `kreatywny-pomoc.png`). Skrócić do 3-4 zdań na krok, resztę zostawić skrótom.
- **Samouczek / powitanie:** powitanie ma 6 zdań (`HelpComponent.h:429-433`) i dwa przyciski „Samouczek (5 minut, nagrasz próbę)” / „Pomiń”. Za dużo naraz: asystenta można zostawić do pomocy.
- **Dziennik uwag z „---”** (`MainComponent.h:502,509,1991,2084,2160…`): trzy łączniki jako punktor widoczny dla użytkownika po „Pokaż uwagi”. Zamienić na „·” albo usunąć.
- **Instalator:** „lektorki” (`Installer/zielone-swiatlo.nsi:48`), „nie są ruszane”. Plik i skrót .exe nadal „Zielone swiatlo” (ASCII, `nsi:52,76,90`, `CMakeLists.txt:23`), co pasuje do bezpieczeństwa; menu Start i pasek tytułu mają „Zielone światło”. Ścieżka w pomocy „%APPDATA%\Zielone swiatlo” (`HelpComponent.h:112`) jest zgodna z `Trace.h:9`.
- „Wycięto 0 fragmentów…” (`ReviewComponent.h:3104`): nadal komunikat o niczym.

## 5. Drobne
- `StartComponent.h:163` „przejdziesz do krótkiego przygotowania” ok; `MainComponent.h:1075` ok.
- „Zostaw, Wytnij albo Nagraj poprawkę” po dwukropku wielkimi literami (`ReviewComponent.h:856` i panel „Wątpliwości”): małe litery, w cudzysłowach.
- „Ekran startowy” w pasku kroków i „Plik końcowy” (`ReviewComponent.h:1495`) → „Gotowy odcinek”.
- „wątpliwość” / „podejrzane miejsca” / „znaczniki”: trzy nazwy tego samego. Zostawić „podejrzane miejsca” (przycisk) i „wątpliwości” (panel).
- Typografia dobra: „”, —, …, „−16,0”, „18,8 s” zgodnie z regułą. Półpauza w zakresach, pauza w opisach.

## 6. Opis programu (3 zdania, strona i instalator)
Zielone światło to program do nagrywania podcastów i lektoratów dla ludzi, którzy chcą mówić, a nie kręcić gałkami. Prowadzi krok po kroku: od sprawdzenia mikrofonu, przez nagranie z prompterem i szybką poprawkę pomyłek, po gotowy plik MP3 o głośności jak w znanych podcastach. Jeden program dla Windows, bez wtyczek i abonamentu; Twoje nagrania zostają na Twoim dysku.

Zdanie do instalatora (`nsi:48`): „Program do nagrywania głosu: podcastów, audiobooków i lektoratów. Instalacja nie wymaga uprawnień administratora. Twoje nagrania i ustawienia zostaną nietknięte, także przy aktualizacji i odinstalowaniu.”

## 7. Teksty do zmiany (stary → nowy, plik:linia)
| Plik:linia | Stary | Nowy |
|---|---|---|
| PrompterComponent.h:661 | …przeczytaj go jeszcze raz — nagranie trwa dalej (R) | Nagranie staje; przeczytaj wers jeszcze raz i kliknij „Nagraj od linii” (R) |
| HelpComponent.h:53 | …przeczytaj wers jeszcze raz — nagranie leci dalej. | …nagranie na chwilę staje; kliknij „Nagraj od linii” i czytaj od początku wersu. |
| HelpComponent.h:79 | Powtórz wers: tekst wraca na początek wersu, nagranie leci dalej | Powtórz wers: pauza i powrót na początek wersu, potem „Nagraj od linii” |
| MainComponent.h:749 | …Przeczytaj wers jeszcze raz — nagranie leci dalej. | …Nagranie staje; wróć na początek wersu i „Nagraj od linii”. |
| StartComponent.h:144 | NOWY PROJEKT | NOWY ODCINEK |
| StartComponent.h:248 | Wpisz nazwę projektu… | Wpisz nazwę odcinka… |
| HelpComponent.h:48 | wpisz nazwę projektu | wpisz nazwę odcinka |
| ReviewComponent.h:468 | Nowy projekt | Nowy odcinek |
| ReviewComponent.h:469 | …inna nazwa, inny rodzaj nagrania. Ten projekt zostaje na dysku. | Zacznij kolejny odcinek. Ten zostaje na dysku. |
| ReviewComponent.h:465, 847, 1911 | …tego samego projektu / tego projektu | …tego samego odcinka / tego odcinka |
| ReviewComponent.h:848 | „Nowy projekt” wraca… | „Nowy odcinek” wraca… |
| ReviewComponent.h:1910, 1912 | Popraw fragment | Nagraj poprawkę |
| DSP/TakeReview.h:577 | Miks jest gotowy. Posłuchaj %d miejsc na osi (pierwsze %s) — nie wymagają poprawki. | Odcinek gotowy. Jeśli chcesz, posłuchaj %d miejsc (pierwsze %s). |
| ReviewComponent.h:1495 | Plik końcowy | Gotowy odcinek |
| MainComponent.h:157, 159, 1423 | GOTOWY / SŁUCHAM | Gotowe / Słucham |
| PrompterComponent.h:1203 | tego wersu jeszcze nie czytałeś | tego wersu jeszcze nie czytasz |
| WizardComponent.h:265, 270 | Przydźwięk / Przesłuch słuchawek | Brum sieciowy / Dźwięk ze słuchawek w mikrofonie |
| ReviewComponent.h:3104 | Wycięto 0 fragmentów. Obie wersje pozostają… | Nic nie wycięto, obie wersje zostały w nagraniu. |
| MainComponent.h:399, ReviewComponent.h:1402 | Usuń wzorzec / …jako wzorzec | Usuń moje brzmienie / Zapisz jako moje brzmienie |
| Installer/zielone-swiatlo.nsi:48 | …lektorki… nie są ruszane — także… | …lektoratów… zostaną nietknięte, także… |

## 8. Czego nie sprawdzono
- Prawdziwe okno i splash (tryb podglądu go pomija; kod `Main.cpp:150` używa nazwy z „ś”), ikona na pasku zadań, sam instalator NSIS (brak Windows).
- Zachowania R na żywo (wniosek z kodu i samouczka; tester powinien nacisnąć R w trakcie nagrania).
- Teksty dynamiczne miksu (`DSP/TakeReview.h`) wyrywkowo; wyglądają dobrze na zrzucie `kreatywny-review.png`.
- Okno 960×640 sprawdzone tylko dla ekranu startowego.
