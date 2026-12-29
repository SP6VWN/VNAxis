
# SP6VWN VNA

### Alternatywne oprogramowanie dla DeepVNA 101 HW 3.2

**Projekt rozwijany przez SP6VWN · Polska**

![Sprzęt](https://img.shields.io/badge/Sprzęt-DeepVNA%20101%20HW%203.2-blue)
![Częstotliwość](https://img.shields.io/badge/Częstotliwość-50%20kHz–1500%20MHz-blue)
![Licencja](https://img.shields.io/badge/Licencja-GPL%20v3-blue)
![Status](https://img.shields.io/badge/Status-BETA%20w%20przygotowaniu-orange)

[English version](README.md) | [Oficjalna strona WWW](https://sp6vwn.pages.dev/)

---

## O projekcie

SP6VWN VNA to niezależny projekt alternatywnego oprogramowania dla wektorowego analizatora sieci DeepVNA 101 HW 3.2.

Projekt koncentruje się na rozszerzaniu możliwości pomiarowych urządzenia, poprawie ergonomii obsługi oraz zwiększaniu wiarygodności i powtarzalności pomiarów wykonywanych w warsztacie krótkofalarskim i elektronicznym.

Oprogramowanie bazuje na otwartym projekcie NanoVNA-DipStick, łącząc klasyczne możliwości analizatora wektorowego VNA z wyspecjalizowanymi funkcjami pomiarowymi, rozbudowanym interfejsem użytkownika oraz usprawnionym zarządzaniem kalibracją.

## Specyfikacja techniczna


## Interfejs użytkownika – zapowiedź wersji rozwojowej

Ekrany wygenerowane przez środowisko testowe interfejsu firmware z wykorzystaniem symulowanych danych pomiarowych. Nie przedstawiają wyników rzeczywistych pomiarów.

| DARK | LIGHT | BLUE |
|---|---|---|
| ![Menu główne – DARK](screenshots/pl/main-menu-dark.png) | ![Menu główne – LIGHT](screenshots/pl/main-menu-light.png) | ![Menu główne – BLUE](screenshots/pl/main-menu-blue.png) |
| Menu główne | Menu główne | Menu główne |
| ![Ustawienia – DARK](screenshots/pl/settings-dark.png) | ![Ustawienia – LIGHT](screenshots/pl/settings-light.png) | ![Ustawienia – BLUE](screenshots/pl/settings-blue.png) |
| Ustawienia | Ustawienia | Ustawienia |
| ![Amplituda S21 – DARK](screenshots/pl/s21-magnitude-dark.png) | ![Amplituda S21 – LIGHT](screenshots/pl/s21-magnitude-light.png) | ![Amplituda S21 – BLUE](screenshots/pl/s21-magnitude-blue.png) |
| Amplituda S21 | Amplituda S21 | Amplituda S21 |
| ![Faza S21 – DARK](screenshots/pl/s21-phase-dark.png) | ![Faza S21 – LIGHT](screenshots/pl/s21-phase-light.png) | ![Faza S21 – BLUE](screenshots/pl/s21-phase-blue.png) |
| Faza S21 | Faza S21 | Faza S21 |
| ![Test filtra – DARK](screenshots/pl/filter-check-dark.png) | ![Test filtra – LIGHT](screenshots/pl/filter-check-light.png) | ![Test filtra – BLUE](screenshots/pl/filter-check-blue.png) |
| Test filtra (S11 + S21) | Test filtra (S11 + S21) | Test filtra (S11 + S21) |
| ![Test dławika – DARK](screenshots/pl/choke-check-dark.png) | ![Test dławika – LIGHT](screenshots/pl/choke-check-light.png) | ![Test dławika – BLUE](screenshots/pl/choke-check-blue.png) |
| Test dławika | Test dławika | Test dławika |

| Parametr | Nadchodząca wersja BETA |
|---|---|
| Obsługiwany sprzęt | DeepVNA 101 HW 3.2 |
| Bootloader | 1.1.0 |
| Zakres częstotliwości | 50 kHz – 1500 MHz |
| Liczba punktów pomiarowych | Do 301 |
| Pomiary odbicia | S11 |
| Pomiary transmisji | S21 |
| Połączony tryb pomiarowy | S11 + S21 |
| Wyświetlacz | Ekran dotykowy 4,3 cala |
| Obsługa | Ekran dotykowy i enkoder obrotowy |
| Języki | Polski i angielski |
| Motywy kolorystyczne | DARK, LIGHT i BLUE |

## Możliwości pomiarowe

### Pomiary odbicia — S11

- Analiza i strojenie anten
- Współczynnik fali stojącej (SWR)
- Straty odbiciowe (Return Loss)
- Impedancja zespolona
- Rezystancja i reaktancja
- Wykres Smitha
- Analiza rezonansów

### Pomiary transmisji — S21

- Charakterystyka amplitudowa transmisji
- Charakterystyka fazowa transmisji
- Tłumienie wtrąceniowe
- Charakterystyki częstotliwościowe układów RF
- Badanie filtrów i tłumików

### Pomiary połączone — S11 + S21

Połączony pomiar odbicia i transmisji umożliwia bardziej kompleksową analizę badanego układu RF, uwzględniając zarówno dopasowanie wejściowe, jak i charakterystykę transmisji.

### Zaawansowane funkcje pomiarowe

Rozwijane i dopracowywane są wyspecjalizowane funkcje przeznaczone do praktycznych pomiarów RF, obejmujące między innymi:

- Test anteny
- Strojenie anteny
- Pomiar parametrów kabla koncentrycznego
- Test kabla
- Pomiar współczynnika AL rdzeni ferrytowych
- Pomiary RF wykorzystujące kanał transmisyjny

Funkcje zaawansowane mają ułatwiać wykonywanie typowych pomiarów laboratoryjnych i krótkofalarskich bez konieczności przeprowadzania rozbudowanych obliczeń ręcznych.

## Interfejs użytkownika

Oprogramowanie oferuje trzy wybierane motywy kolorystyczne:

- **DARK** — ciemny interfejs przeznaczony do pracy przy słabym oświetleniu.
- **LIGHT** — jasny interfejs przeznaczony do pracy w dobrze oświetlonym otoczeniu.
- **BLUE** — interfejs utrzymany w niebieskiej kolorystyce, przeznaczony do codziennej pracy.

Interfejs użytkownika dostępny jest w pełnej polskiej i angielskiej wersji językowej.

## Kalibracja

Nadchodząca wersja BETA zawiera usprawniony system zarządzania kalibracją dla pomiarów odbicia, transmisji oraz połączonego trybu pomiarowego.

Szczególną uwagę poświęcono powtarzalności pomiarów, poprawności kalibracji oraz niezawodności działania w obsługiwanym zakresie częstotliwości.

## Priorytety rozwoju

- Dokładność i powtarzalność pomiarów
- Niezawodność kalibracji
- Efektywne wykorzystanie zasobów sprzętowych
- Szybkość pomiarów i płynność obsługi
- Czytelny i intuicyjny interfejs użytkownika
- Praktyczne funkcje pomiarowe
- Zgodność sprzętowa z DeepVNA 101 HW 3.2

## Wydania oprogramowania

Pierwsza publiczna wersja BETA jest obecnie przygotowywana.

Nadchodzące wydanie wprowadzi pomiary transmisji S21, połączony tryb pomiarowy S11+S21 oraz zwiększoną liczbę punktów pomiarowych z 201 do 301.

Pliki binarne firmware, odpowiadający im kod źródłowy, opisy zmian oraz instrukcje instalacji będą udostępniane w sekcji GitHub Releases.

Wcześniejsza eksperymentalna wersja oprogramowania dostępna jest na oficjalnej stronie SP6VWN.

## Kompatybilność sprzętowa

Oprogramowanie rozwijane jest specjalnie dla urządzeń:

- **DeepVNA 101**
- **Wersja sprzętowa 3.2**
- **Bootloader w wersji 1.1.0**

Zgodność z innymi wersjami sprzętowymi oraz pozostałymi modelami NanoVNA nie została potwierdzona.

## Instalacja i bezpieczeństwo

Przed instalacją alternatywnego oprogramowania:

- Sprawdź wersję sprzętową urządzenia oraz wersję bootloadera.
- Pobierz oryginalne oprogramowanie producenta.
- Wykonaj kopię zapasową dostępnych danych użytkownika i plików kalibracyjnych.
- Zapoznaj się z instrukcją instalacji wybranego wydania.
- Po aktualizacji wykonaj ponowną kalibrację, jeżeli jest wymagana.

Oprogramowanie eksperymentalne może zawierać błędy i nie powinno być wykorzystywane do pomiarów krytycznych lub związanych z bezpieczeństwem.

## Opinie użytkowników i współpraca

Mile widziane są uwagi krótkofalowców, elektroników, specjalistów RF oraz użytkowników analizatorów DeepVNA.

Po rozpoczęciu publicznych testów sekcja GitHub Issues będzie wykorzystywana do:

- Zgłaszania błędów
- Przekazywania wyników pomiarów
- Raportowania zgodności sprzętowej
- Zgłaszania propozycji nowych funkcji
- Przekazywania uwag technicznych

## Podziękowania

SP6VWN VNA wykorzystuje dorobek społeczności rozwijających otwarte projekty NanoVNA oraz NanoVNA-DipStick.

Szczególne podziękowania dla pierwotnych twórców i wszystkich współautorów, których praca umożliwiła dalszy rozwój oprogramowania.

Projekt bazowy:
https://github.com/HamRadioDude/NanoVNA-DipStick

## Licencja

Projekt rozwijany jest na licencji GNU General Public License w wersji 3 (GPL v3).

Oryginalne informacje o prawach autorskich, autorach oraz obowiązujące warunki licencyjne zostaną zachowane w udostępnianym kodzie źródłowym.

## Oficjalna strona WWW

**SP6VWN – Ham Radio Projects**

https://sp6vwn.pages.dev/

Na stronie dostępne są informacje o projekcie, aktualizacje oprogramowania, galerie ekranów oraz pozostałe projekty krótkofalarskie.

---

**73! SP6VWN**

Krótkofalarstwo · Elektronika RF · Projektowanie urządzeń i oprogramowania
