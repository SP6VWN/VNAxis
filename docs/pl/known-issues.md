# Znane ograniczenia / KNOWN ISSUES

| Obszar | Ograniczenie i postępowanie |
|---|---|
| Kompatybilność | Docelowo tylko DeepVNA 101 HW 3.2 / BL1.1.0; inne wersje nie są zakwalifikowane. |
| Metrologia | Brak pełnego niezależnego wzorcowania S11/S21 w całym zakresie. Nie deklarujemy dokładności, dynamiki ani niepewności bez danych. |
| S11 | Nowe profile wymagają ponownego OSL; wieloprofilowa korekcja działa tylko w Teście filtra. Inne moduły wymagają pojedynczego profilu pokrywającego pomiar. |
| Granice profili | Możliwe różnice na granicach niezależnych kalibracji; nie są sztucznie wygładzane. Sprawdź standardy po obu stronach granicy. |
| S21 | Dokładne dopasowanie zakresu i liczby punktów do THRU. Przy zmianie siatki sprawdź status; duże tłumienie wymaga ostrożności. |
| Filtr | Klasyfikacja zależy od zakresu i próbek; niejednoznaczne przebiegi nie dają granic. Parametry przedziałów zależą od ustawienia markerów. |
| Dławik | Model szeregowy 50 Ω; nie jest bezpośrednim pomiarem tłumienia prądu wspólnego. Minima z próbek mogą pominąć wąskie minima między punktami. |
| Rdzeń | L, AL i Q zależą od częstotliwości, uzwojenia i warunków pomiaru. Pracuj poniżej rezonansu własnego. |
| Zapis | Kopia CAL i poprawne wysuwanie dysku są zalecane. Krzywe porównawcze mają mniej próbek niż bieżący pomiar. |
| Diagnostyka | Napięcia baterii i PC0 są oszacowaniami przy nominalnym odniesieniu 3,3 V; VDDA i VREFINT niedostępne. Dokładność i stabilność napięć wymagają niezależnego pomiaru. |
| Aktualizacja | Zachowaj oryginalny firmware; nie aktualizuj przy nierozwiązanym błędzie zapisu. Nie zmieniaj bootloadera. |

Status beta oznacza możliwość wystąpienia nieznanych błędów. Zgłaszaj je według formularza. Brak pozycji na tej liście nie stanowi gwarancji poprawności pomiaru.
