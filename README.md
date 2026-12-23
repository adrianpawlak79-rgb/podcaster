# Zielone światło

Zielone światło to program do nagrywania podcastów i lektoratów dla ludzi, którzy chcą mówić, a nie kręcić gałkami. Prowadzi krok po kroku: od sprawdzenia mikrofonu, przez nagranie z prompterem i szybką poprawkę pomyłek, po gotowy plik MP3 o głośności jak w znanych podcastach. Jeden program dla Windows, bez wtyczek i abonamentu; Twoje nagrania zostają na Twoim dysku.

## Wymagania

- Windows 10 lub 11,
- mikrofon (może być zestaw słuchawkowy),
- w wersji Windows „N” do zapisu MP3 trzeba doinstalować od Microsoftu „Media Feature Pack” (WAV działa zawsze).

## Instalacja

1. Wejdź w [Releases](../../releases) i pobierz najnowszy plik `Zielone-swiatlo-…-instalator.exe`.
2. Uruchom go. Instalator nie wymaga uprawnień administratora.
3. Program nie ma jeszcze podpisu cyfrowego, więc Windows może pokazać niebieskie okno „System Windows ochronił ten komputer”. To nie znaczy, że plik jest groźny. Kliknij „Więcej informacji”, a potem „Uruchom mimo to”.
4. Przejdź przez okna instalatora (Dalej, Instaluj) i kliknij „Uruchom Zielone światło”.
5. Przy pierwszym uruchomieniu program zaproponuje krótki samouczek.

Jeśli antywirus zgłosi fałszywy alarm, jest to typowe dla niepodpisanych instalatorów. Napisz do nas w zgłoszeniu na GitHubie.

## Gdzie są moje pliki

- Nagrania: folder `Muzyka\Zielone swiatlo` (w programie: Ustawienia, „Folder nagrań…”).
- Ustawienia i plik diagnostyczny `slad.txt`: `%APPDATA%\Zielone swiatlo` (wklej tę ścieżkę w pasek adresu Eksploratora).
- Program: `%LOCALAPPDATA%\Programs\Zielone swiatlo`.

## Odinstalowanie

Menu Start, folder „Zielone światło”, „Odinstaluj” (albo Ustawienia Windows, Aplikacje). Usuwa tylko program. Nagrania i ustawienia zostają na dysku.

## Prywatność

Nagrania i skrypty nie opuszczają komputera. Biblioteka JUCE wysyła anonimowy sygnał o uruchomieniu programu (wymóg licencji JUCE Personal).

## Licencje

Pełne informacje o licencjach składników (JUCE, Vosk i model polski, RNNoise, czcionki Inter i JetBrains Mono, MinGW) są w pliku `LICENCJE.txt`, który instalator kładzie w folderze programu. Program jest wydawany na licencji JUCE Personal, dlatego przy uruchomieniu pokazuje ekran „Made with JUCE”.

## Dla programistów

Windows, C++17 + JUCE 7 (np. 7.0.12), CMake ≥ 3.22. Całe DSP jest napisane od zera w `Source/DSP/`.

    cmake -B build -DZS_JUCE_PATH=/sciezka/do/JUCE-7.0.12
    cmake --build build

Cross-kompilacja Linux → Windows: `mingw-toolchain.cmake`. Instalator: `Tools/instalator.sh`. Testy bez mikrofonu i karty dźwiękowej: `cd Tests && ./wszystko.sh`; testy wymagające JUCE: `bash Tests/juce-testy.sh <folder budowania>`.

Zasady pracy, gałęzie i wydawanie wersji: `AGENTS.md`. Założenia projektu: `0-PRZECZYTAJ-NAJPIERW.md`.
