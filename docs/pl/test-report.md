# Raport testów / TEST REPORT

**Zakres:** pierwsze wydanie beta; stan dowodów 30.12.2026. Wyniki obejmują bazę funkcjonalną i dodatkowe testy wydania V0.1.0-beta.1.

| Obszar | Wynik / rodzaj dowodu |
|---|---|
| Kompilacja źródeł | Powtarzalny BIN z oczyszczonego pakietu; porównanie bajtowe pozytywne. |
| S11 / OSL | Testy modelowe matematyki, pokrycia i interpolacji oraz obsługi markerów pozytywne. |
| S21 | Testy modelowe korekcji, fazy i wyświetlania pozytywne. |
| Filtr, dławik, rdzeń, strojenie | Testy modelowe algorytmów i interfejsu pozytywne. |
| Zapis i odczyt | Próby CRC, zapisu A/B, symulowane przerwy zapisu i ochrona obszarów danych pozytywne. |
| Interfejs | Wybrane konfiguracje PL/EN, motywy, dotyk i wykresy przeszły próby symulacyjne. |
| Sprzęt | Na egzemplarzu rozwojowym HW 3.2 / BL1.1.0 zgłoszono poprawne działanie nowego systemu S11 bez zauważonych anomalii. |

Nie przeprowadzono pełnej kwalifikacji metrologicznej ani kompletnej regresji wszystkich historycznych grup testowych. Nie potwierdzono niepewności na granicach profili, dynamiki S21 ani zgodności innych wersji sprzętu. Nie przedstawiamy symulacji jako pomiarów fizycznych.

**V0.1.0-beta.1:** ponowna kompilacja, test modelu diagnostyki i odświeżania, renderowanie PL/EN w trzech motywach, odczyt QR, powtórne testy S11 i magazynu kalibracji — pozytywne. Wartości napięć na ilustracjach są syntetyczne. 

## Próby na fizycznym urządzeniu — V0.1.0-beta.1

Właściciel egzemplarza rozwojowego zgłosił następujące wyniki 30.12.2026:

| Próba | Wynik |
|---|---|
| Ekran startowy | PASS |
| O PROGRAMIE PL/EN | PASS |
| Trzy motywy | PASS |
| QR strony projektu | PASS |
| QR GitHub | PASS |
| Zachowanie ustawień i kalibracji | PASS |
| Dokładność i stabilność napięcia baterii | Niepotwierdzone |
| Kontrolny pomiar S11 | PASS — ocena jakościowa właściciela |
| Kontrolny pomiar S21 | Niepotwierdzony — brak możliwości precyzyjnej weryfikacji |

Odczyt QR potwierdza czytelność kodu, nie publiczną dostępność repozytorium. Niepotwierdzone próby nie oznaczają błędu. Dokładność napięć wymaga niezależnego pomiaru.

Wynik S11 ma charakter jakościowy; brak ilościowego potwierdzenia dokładności w całym zakresie.
