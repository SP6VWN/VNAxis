# Instrukcja użytkownika

VNAxis by SP6VWN jest niezależnym oprogramowaniem analizatora DeepVNA 101. Instrukcja dotyczy wydania V0.1.0-beta.1 (PUBLIC BETA) dla HW 3.2 i bootloadera BL1.1.0. Nie jest instrukcją producenta. Zakres częstotliwości oprogramowania wynosi 50 kHz–1500 MHz; nie jest to gwarancja dokładności w całym zakresie.

## 01 / Instalacja i bezpieczeństwo

**Przed aktualizacją:** sprawdź wersję sprzętu i bootloadera. Nie używaj pliku dla innego modelu. Zrób kopię całej zawartości dysku urządzenia, w tym CAL, i zachowaj właściwy oryginalny pakiet firmware producenta. Zapewnij stabilne zasilanie i kabel USB do transmisji danych. Porównaj SHA-256 pobranego BIN z sumą podaną przy wydaniu.

1. Wyłącz analizator i podłącz USB.
2. Wciśnij i przytrzymaj pokrętło podczas włączania, aby wejść do aktualizatora.
3. Skopiuj właściwy plik BIN na dysk aktualizatora pod nazwą `update.bin`.
4. Bezpiecznie wysuń dysk i uruchom urządzenie ponownie zgodnie z zachowaniem aktualizatora. Nie odłączaj zasilania w trakcie zapisu.
5. W ustawieniach otwórz O PROGRAMIE i sprawdź wersję. Wykonaj nowe kalibracje S11; sprawdź zgodność kalibracji S21 z wybraną siatką.

**Powrót do firmware producenta:** korzystaj z oryginalnego pakietu przeznaczonego dla swojego egzemplarza oraz instrukcji producenta. Nie formatuj dysku i nie próbuj nadpisywać bootloadera. Jeśli aktualizator nie zgłasza się lub aktualizacja nie przebiega normalnie, przerwij dalsze eksperymenty i skorzystaj z procedury odzyskiwania producenta. Kopia CAL nie zastępuje kopii firmware.

**Ochrona portów:** podłączaj wyłącznie badany układ bez zewnętrznego napięcia i mocy RF. Odłącz nadajnik, rozładuj elementy, nie mierz czynnej anteny nadawczej. Sprawdź dopuszczalne poziomy wejściowe w dokumentacji sprzętu; ta instrukcja nie określa ich wartości.

## 02 / Obsługa i ustawienia

Obracaj pokrętło, aby zaznaczyć pozycję lub przycisk. Krótkie naciśnięcie aktywuje wybór, długie cofa. W polu regulowanym naciśnij pokrętło, zmień wartość i naciśnij ponownie. Możesz również korzystać z ekranu dotykowego. Dotknij nagłówka z symbolem ? lub wybierz pomoc, aby otworzyć instrukcję kontekstową.

| Ustawienie | Znaczenie |
|---|---|
| Motyw, jasność | Wygląd i czytelność ekranu |
| Ekran, kierunek pokrętła | Orientacja obrazu i kierunek nawigacji |
| Kalibracja dotyku | Wskazuj krzyżyki rysikiem lub paznokciem |
| Odniesienie 50/75 Ω | Odniesienie SWR i wykresu Smitha; OSL wykonuj wzorcem 50 Ω |
| Region ITU | Granice i cele pasm według regionu; dla Polski wybierz 1 |
| Język | Polski lub angielski |
| Punkty pomiarowe | 101, 201 lub 301; siatka S11 OSL pozostaje 201 |
| Grubość linii | 1 lub 2 fizyczne piksele |
| O programie | Wersja, diagnostyka i odnośniki projektu (rozdz. 12) |

![Menu ustawień](../assets/settings.png)

## 03 / Kalibracja odbiciowa S11 (OSL)

Kalibracja usuwa część systematycznych błędów toru odbiciowego. Ustal płaszczyznę odniesienia: jeżeli używasz kabla lub adaptera, przyłączaj wzorce na jego końcu, w miejscu późniejszego podłączenia DUT (badanego elementu). Nie zmieniaj tego połączenia po kalibracji.

| Profil | Zakres | Krok (201 pkt.) |
|---|---|---:|
| LW – dolne pasmo | 50 kHz–1,5 MHz | 7,25 kHz |
| KF | 1,5–30 MHz | 142,5 kHz |
| VHF | 30–300 MHz | 1,35 MHz |
| UHF 300–600 | 300–600 MHz | 1,5 MHz |
| UHF 600–1000 | 600–1000 MHz | 2 MHz |
| 1–1,5 GHz | 1000–1500 MHz | 2,5 MHz |

1. W menu KALIBRACJA wybierz profil i START.
2. Podłącz wzorzec wskazany na ekranie (OPEN – otwarty, SHORT – zwarty, LOAD – obciążenie 50 Ω). Naciśnij MIERZ po każdym podłączeniu; poczekaj na zakończenie etapu i zmień wzorzec zgodnie z ekranem.
3. Jeśli pojawi się ostrzeżenie, sprawdź wzorzec, połączenie i powtórz etap. Nie akceptuj błędnej kalibracji tylko po to, aby zakończyć procedurę.
4. Sprawdź potwierdzenie zapisu i zakres. Powtórz dla pozostałych profili. Opcja Tylko to pasmo umożliwia dodatkową kalibrację bieżącego pasma; może zastąpić poprzedni profil indywidualny.

![Menu profili S11](../assets/cal-s11.png)

Po kalibracji sprawdź LOAD (SWR bliski 1), OPEN i SHORT (duże odbicie). Wyniki nie muszą być idealne. Zmiana przewodów, adapterów lub płaszczyzny odniesienia wymaga ponownej kalibracji. Pliki w `CAL/S11/` mają nowy format nazw; stare profile z wersji rozwojowych są ignorowane. Nie trzeba ich usuwać.

## 04 / Kalibracja transmisji S21

S21 mierzy transmisję z PORT 1 do PORT 2. Korekcja jest niezależna od S11 i wymaga dokładnie zgodnego zakresu oraz liczby punktów. Przed rozpoczęciem wybierz liczbę punktów w USTAWIENIA oraz ZAKRES w KALIBRACJA S21.

1. Wybierz START. Połącz PORT 1 i PORT 2 przez tor kalibracyjny (THRU), bez badanego elementu. Przyrząd odnosi pomiar do tego połączenia.
2. Naciśnij MIERZ. Nie poruszaj przewodami podczas przemiatania.
3. Opcjonalnie wykonaj ISOLIN: rozłącz tor THRU i przyłącz osobne obciążenia 50 Ω do obu portów w odpowiednich płaszczyznach odniesienia. Zmierz izolację lub wybierz POMIŃ.
4. Zapisz kalibrację. Użyj SPRAWDŹ (VERIFY) z tym samym połączeniem THRU; oczekuj wartości bliskich 0 dB i 0° w ramach niepewności urządzenia.

![Menu kalibracji S21](../assets/cal-s21.png)

Przy zmianie zakresu lub liczby punktów sprawdź ponownie status. Zapis kalibracji może zastąpić poprzednią siatkę danego zakresu. Pliki `CAL/S21/` są niezależne od S11. Brak ISOLIN nie oznacza braku THRU, ale może ograniczać wiarygodność pomiaru dużego tłumienia. Nie myl kontroli THRU z niezależnym wzorcowaniem dokładności.

## 05 / Anteny, SWR i strojenie

**Test anteny:** podłącz antenę do PORT 1. Wybierz grupę, pasmo i tryb emisji; ustaw częstotliwość docelową. Duże wskazanie dotyczy celu, a BEST SWR – minimum zmierzone w przemiataniach. Gdy minimum leży poniżej celu, typowa antena rezonansowa może wymagać skrócenia; gdy powyżej – wydłużenia. Nie stosuj tej reguły bezkrytycznie do anten wielorezonansowych i układów dopasowujących. Zapisuj kompletne pomiary do późniejszego porównania.

**Skan wielu pasm:** wybierz grupę i uruchom skan. Tabela wskazuje najniższy SWR i odpowiadającą częstotliwość dla każdego pasma. Wybierz pozycję, aby otworzyć Test anteny.

**SWR:** wykres pokazuje dopasowanie w funkcji częstotliwości. Przesuń marker dotykiem lub enkoderem. SWR = (1 + |Γ|)/(1 − |Γ|) dla |Γ| < 1. Całkowite odbicie daje ∞. Nieprawidłowy wynik nie jest dowodem dobrego dopasowania. SWR = 1,5 nie określa sprawności promieniowania anteny.

**Strojenie:** wybierz jedną częstotliwość i krok. Obserwuj bieżący SWR podczas regulacji układu dopasowującego. Biała kreska wskazuje najlepszy zaobserwowany SWR. Nie doprowadzaj mocy z nadajnika do VNA.

![Wykres SWR](../assets/swr.png)

## 06 / Smith, R + jX, pomiar kabla

**Smith:** wykres współczynnika odbicia. Środek oznacza dopasowanie do wybranej impedancji odniesienia. Górna połowa odpowiada reaktancji indukcyjnej, dolna pojemnościowej. Zielony okrąg wyznacza SWR 2:1. Marker odczytuje punkt pomiarowy.

**R + jX:** impedancja Z = R + jX. R jest częścią rzeczywistą, X – urojoną. X > 0 odpowiada charakterowi indukcyjnemu, X < 0 pojemnościowemu. Wartość bliska X = 0 nie dowodzi sama w sobie rezonansu. Wybierz odpowiednie pasmo i kalibrację.

![Wykres Smitha](../assets/smith.png)

**Test kabla:** podłącz odłączony kabel do PORT 1, pozostaw drugi koniec otwarty. Wybierz typ kabla (COAX) lub własny współczynnik skrócenia VF. Uruchom pomiar. Wynik długości zależy od prawidłowego VF. Jeśli koniec zachowuje się jak zwarcie, wskazanie może określać odległość do zwarcia. Tabela strat to szacunek tłumienia w jedną stronę, nie bezpośredni pomiar S21.

**Test impedancji kabla:** wykonaj pomiar tego samego kabla z otwartym i zwartym końcem według ekranu. Z0 wyznaczane jest z √(Zopen·Zshort). Przy znanej fizycznej długości można oszacować VF. Użyj odpowiedniego profilu S11, szczególnie przy krótkich przewodach. Nie stosuj do kabla podłączonego do aktywnego urządzenia.

## 07 / Tłumienie / Wzmocnienie

Połącz DUT między PORT 1 i PORT 2, po uprzedniej kalibracji THRU w tym samym zakresie i przy tej samej siatce. Wybierz ZAKRES, MIERZ i WIDOK. LOGMAG to 20·log10|S21| w dB: ujemne wartości oznaczają stratę transmisji, dodatnie – wzmocnienie względem THRU. Nie jest to pomiar mocy wyjściowej.

Faza S21 jest wyrażana w stopniach w przedziale ±180°. Pionowe linie przerywane przy zawinięciu oznaczają przejście między granicami fazy, nie skok fizyczny. Dla toru o stałym opóźnieniu τ faza niezawinięta wynosi −360°·f·τ.

![Faza S21](../assets/phase.png)

SKALA zmienia wyłącznie wyświetlanie; AUTO dopasowuje zakres, a skala ręczna może ukryć część przebiegu. Odczyty markerów pozostają wartościami próbki. Wybierz M1–M6, przesuń marker, użyj MIN/MAX do wyszukania ekstremum oraz DELTA do porównania z markerem odniesienia. RAW oznacza brak zgodnej kalibracji; nie używaj go do oceny wymagającego tłumienia.

## 08 / Test filtra

Podłącz filtr pomiędzy portami; wykonaj THRU i niezależną OSL na wejściu filtra. WIDOK przełącza S11/S21 LOGMAG, fazę S21, S21 LOGMAG, S11 LOGMAG i WYNIKI. Program klasyfikuje zmierzoną odpowiedź jako LPF, HPF, BPF lub BSF. Wybierz AUTO lub typ ręczny. W obu przypadkach przebieg niejednoznaczny nie daje wiarygodnych granic.

| Parametr | Interpretacja |
|---|---|
| fMAX / S21 MAX | Częstotliwość próbki o największej transmisji i jej poziom |
| fL / fH | Granice przy maksimum S21 minus 3 dB (interpolowane) |
| fC / BW | Średnia arytmetyczna granic / ich różnica dla dwóch granic |
| M1–M2 | Ręcznie określone pasmo przepustowe: IL, ripple, RL |
| M3–M4 | Ręcznie określone pasmo zaporowe: tłumienie min/max |
| GRANICE | Ustawia M5/M6 na najbliższych próbkach wyznaczonych granic |

Ustaw M1/M2 i M3/M4 w kolejności rosnącej. IL = −S21[dB]; ripple to różnica maksimum i minimum transmisji w przedziale. Return Loss RL = −20·log10|Γ|; większa wartość oznacza mniejsze odbicie. Przycisk GRANICE jest nieaktywny bez rozpoznanych granic. Klasyfikacja wymaga odpowiedniej liczby próbek i kontrastu; nie określa fizycznej konstrukcji filtra.

![Częściowa kalibracja S11](../assets/filter-partial.png)

W Teście filtra S11 może korzystać z wielu profili. Linia ciągła oznacza CAL, przerywana RAW; gwiazdka oznacza nieskalibrowany marker S11. KAL. CZ. oznacza pokrycie części próbek. RL wymaga całkowicie skalibrowanego przedziału M1–M2. S11 i S21 mają oddzielne statusy: sprawdzaj oba. Pozostałe moduły S11 korzystają z pojedynczego profilu.

## 09 / Test dławika

Użyj szeregowego uchwytu pomiarowego 50 Ω. Kalibruj THRU z uchwytem zwartym na zaciskach DUT, a następnie wstaw badany dławik w przerwę toru sygnałowego. Zachowaj możliwie krótkie połączenia. Nie zastępuj układu szeregowego połączeniem równoległym.

`PORT 1 — [ dławik w torze szeregowym ] — PORT 2`

Z zespolonego S21 program szacuje Z = 100·(1/S21 − 1) Ω dla odniesienia 50 Ω. |Z| jest modułem, R składową rezystancyjną, X reaktywną. WIDOK przełącza LOGMAG, fazę, |Z|, R, X i wyniki pasm. Wybierz skalę, marker i interesujące częstotliwości.

![Tabela pasm dławika](../assets/choke-bands.png)

Tabela pokazuje minima |Z| oraz R z próbek w pełni objętych pasm (co najmniej 3 próbki). Minima mogą wystąpić przy różnych częstotliwościach. Zbyt mała transmisja, ujemna R i nieprawidłowe dane powodują brak wyniku; granica obliczeń nie jest deklaracją dynamiki przyrządu. Pojemności i indukcyjności pasożytnicze uchwytu wpływają na wynik. Pomiar nie jest bezpośrednim pomiarem tłumienia prądu wspólnego w rzeczywistej instalacji antenowej.

## 10 / Test rdzenia

Nawiń znaną liczbę zwojów N na rdzeniu. Podłącz uzwojenie do PORT 1 krótkimi przewodami, wykonaj OSL na zaciskach uzwojenia. Ustaw częstotliwość, krok i liczbę zwojów, a następnie MIERZ.

![Test rdzenia: AL i L](../assets/ferrite.png)

| Parametr | Znaczenie |
|---|---|
| L = X/(2πf) | Indukcyjność szeregowa przy częstotliwości f |
| AL = L/N² | Współczynnik indukcyjności (np. nH/N²) |
| R, X, \|Z\| | Składowe i moduł zmierzonej impedancji |
| Q = X/R | Dobroć modelu szeregowego, gdy wynik jest ważny |

Przykład: przy 10 zwojach i L = 12,5 µH uzyskujemy AL = 125 nH/N². Porównuj z danymi producenta dla zgodnej częstotliwości, liczby zwojów i warunków pomiaru. Pracuj poniżej rezonansu własnego uzwojenia; nie wyznaczaj L z przypadkowej niewielkiej reaktancji obciążenia. Zwiększenie liczby zwojów pomaga uzyskać mierzalne Z, ale również zmienia częstotliwość rezonansu i pasożyty. Brak ważnego wyniku nie oznacza zerowej indukcyjności. AL i L mają stałą wielkość cyfr i automatyczne jednostki.

## 11 / Zapisy, personalizacja i diagnostyka

ZAPISZ w Teście anteny przechowuje ostatni kompletny wynik. Otwórz zapisane wyniki, wybierz pomiar do porównania i wykonaj nowe przemiatanie. Krzywa zapisana ma ograniczoną liczbę próbek względem pomiaru bieżącego. Plik `callsign.txt` w katalogu głównym dysku umożliwia wyświetlenie krótkiego znaku wywoławczego w menu głównym (zwykły tekst). Zawsze bezpiecznie wysuwaj dysk i zachowuj kopie CAL.

| Objaw | Co sprawdzić |
|---|---|
| RAW S11 | Właściwy profil, nowa kalibracja, pokrycie zakresu; w innych modułach niż Test filtra potrzebny jest jeden zgodny profil |
| RAW S21 | Identyczna siatka zakresu i punktów, zapis THRU, pliki CAL/S21 |
| KAL. CZ. | Część próbek nie ma korekcji; wykonaj brakujące OSL |
| Faza THRU odbiega od 0° | Użyj tego samego połączenia i sprawdź VERIFY; dodatkowy kabel zmienia fazę |
| Brak granic filtra | Zmień zakres, gęstość próbek, sprawdź kalibrację i charakterystykę |
| Brak AL lub Q | OSL, częstotliwość, liczba zwojów, indukcyjny charakter i mierzalne Z |
| Błąd dysku/zapisu | Nie aktualizuj firmware przy nierozwiązanym błędzie zapisu; zachowaj kopię i sprawdź komunikaty |

**Zgłoszenia:** podaj wersję firmware, HW i BL, moduł, zakres, punkty, status kalibracji obu torów, podłączony DUT, kroki odtworzenia oraz wynik oczekiwany/rzeczywisty. Dołącz zdjęcie, jeśli pomaga. Nie przesyłaj prywatnych plików CAL bez potrzeby.

Dokładność metrologiczna nie została w pełni zakwalifikowana. Do pomiarów wymagających identyfikowalności używaj niezależnie zweryfikowanego przyrządu i wzorców. Oprogramowanie GPL-3.0-or-later, bez gwarancji; projekt: https://sp6vwn.pages.dev; GitHub: https://github.com/SP6VWN/SP6VWN-DeepVNA-101.

## 12 / O PROGRAMIE — identyfikacja i diagnostyka

W Ustawieniach wybierz O PROGRAMIE. Ekran pokazuje nazwę VNAxis, znak SP6VWN, numer firmware, autorów projektów źródłowych, licencję i informacje diagnostyczne. Dwa kody QR prowadzą do strony projektu i repozytorium GitHub.

![O PROGRAMIE — VNAxis](../assets/about-pl.png)

| Pole | Znaczenie |
|---|---|
| Zgodność HW / BL | 3.2 / 1.1.0 — deklarowana zgodność wydania, nie automatyczne rozpoznanie sprzętu. |
| LCD | Trzy bajty identyfikatora odczytane podczas inicjalizacji ekranu, zapis szesnastkowy. |
| Bateria | Szacowane napięcie ogniwa i orientacyjny procent naładowania. |
| BAT RAW / PC0 | Średnia z 16 odczytów 12-bitowego ADC2 (0–4095) i szacowane napięcie na PC0. |
| VDDA / VREFINT | Brak odczytu w tym wydaniu; `-- / --` nie oznacza 0 V. |

PC0 jest przeliczane z założeniem odniesienia ADC 3,3 V (3300 × RAW / 4095); napięcie ogniwa jest szacowane ze współczynnikiem dzielnika 11,1. Symbol `~` oznacza oszacowanie, a nie wzorcowany pomiar napięcia. Procent jest orientacyjny, oparty na dotychczasowym zakresie 3,2–4,1 V, nie na pomiarze pojemności. Dane odświeżają się po zmianie próbki, odczytywanej w odstępie około dwóch sekund. Przy błędzie odczytu odpowiednie pola pokazują `--`.

**Zgłoszenie problemu:** podaj numer wersji, LCD ID, rzeczywiste HW/BL sprawdzone niezależnie oraz okoliczności wystąpienia błędu. Nie traktuj danych baterii jako pomiaru laboratoryjnego.
