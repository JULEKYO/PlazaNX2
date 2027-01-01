# Plaza-NX2 – test na konsoli (osobna aplikacja)

To jest kandydat do kolejnego testu na fizycznym Switchu 2, NIE finalny release
i NIE zamiennik hbmenu.nro na tym etapie.

## Instalacja (odwracalna)
1. Zrób kopię potrzebnych danych karty microSD własnym, sprawdzonym sposobem.
   W szczególności zachowaj obecny hbmenu.nro i zapisy gier. Nie importuj ani
   nie przenoś zapisów w ramach testu. Plaza nie wymaga ich modyfikacji.
2. Skopiuj `switch/Plaza-NX2/Plaza-NX2.nro` i dołączony `sfx/click.wav` z archiwum na kartę SD
   pod tą samą ścieżką. Jeżeli plik już istnieje, zachowaj jego kopię pod
   inną nazwą poza katalogiem switch. Pozostaw wszystkie inne pliki bez zmian.
3. Uruchom Plaza-NX2 z obecnego hbmenu, tak jak zwykłe homebrew.

## Krótki test
- [ ] Plaza startuje, wczytuje bibliotekę, nie zawiesza się.
- [ ] D-pad / analog, A, B, PLUS i Y działają; mysz USB, Joy-Con 2 pointer
  oraz dotyk sprawdź tylko wtedy, gdy masz je pod ręką.
- [ ] Obraz wypełnia ekran; ikony NRO i dostępne okładki zainstalowanych gier, tytuły i wolne miejsce microSD są poprawne.
- [ ] D-pad w dół wybiera dolny pasek; A otwiera Library, Folders, Themes, Audio lub Settings. B wraca, nie wychodzi do HOME.
- [ ] Themes: Original +, Original Grid +, pozostałe style, Custom theme; ikony i napisy nie nachodzą na siebie.
- [ ] Library: ulubione HBMenu, potem alfabet; Folders: Switch games / Switch 2 games według historii grania. Brak plików technicznych reload.nsp i exefs.nsp.
- [ ] Opcjonalny oryginalny utwór Quiet Orbit: skopiuj `optional/builtin/quiet-orbit.opus` do `/switch/Plaza-NX2/builtin/quiet-orbit.opus` tylko gdy nie istnieje; działa wyłącznie w trybie Default / theme, gdy własne pliki są nieobecne.
- [ ] Audio: własny menu.opus lub music.wav w switch/Plaza-NX2; opcja Homebrew Channel czyta własny homebrew-channel.opus/.wav. Wybór i głośność zapisują się.
- [ ] Zmień kolor lub kolejność ikon, zapisz, wyjdź w Settings → Exit,
  uruchom Plaza ponownie i sprawdź, czy ustawienie pozostało.
- [ ] Wyjdź i uruchom ponownie jeszcze raz (stary launcher miał problem z wyjściem).
- [ ] Opcjonalnie otwórz jedno nieszkodliwe, działające wcześniej NRO przez A.
  Nie używaj na razie do testu gry z ważnym zapisem.
- [ ] Dopiero po zaliczeniu poprzednich punktów, bez aktywnej gry lub ważnego zapisu, otwórz Settings → Reload kaiHEN → A. Najpierw sprawdź B (anuluj). Następnie, tylko na działającym kaiHEN 1.0.0, potwierdź A. HEN powinien się przeładować, a Plaza wrócić do HOME. Nie jest to automatyczna aktualizacja. Jeżeli wynik nie jest potwierdzony, nie ponawiaj bez diagnozy; może być potrzebny zwykły restart.
- [ ] Wyjdź i uruchom Plaza, trzymając L+R. Powinien pojawić się napis RECOVERY.
  To sesja tymczasowa bez muzyki, customów, gier i zmian konfiguracji.
  B lub PLUS kończy recovery. Ponowny normalny start przywraca ustawienia.

Jeżeli nastąpi crash lub nieoczekiwany ekran, przerwij test i podaj pierwszy
nieudany punkt. Zrzut ekranu lub kod błędu wystarczy. Nie uruchamiaj go
wielokrotnie, jeśli konsola zachowuje się nieprawidłowo. Oryginalny hbmenu.nro
pozostaje nietknięty.

## Znane ograniczenia
- Otwarcie NRO korzysta z dostępnego standardowego mechanizmu loadera.
  Samo żądanie uruchomienia nie dowodzi sukcesu w realnej konsoli.
- Rozpoznane archiwa gier są inwentarzem; Plaza nie instaluje ani nie uruchamia
  ich bezpośrednio. Obsługa zainstalowanych tytułów zależy od systemu.
- Integracja z posiadanym BreRun korzysta ze zwykłego NRO. Nie zmieniamy jego
  zapisów, profili, pakietów, ani nie obiecujemy niezależnego overlay.
- Natychmiastowy powrót z gry, urządzenia wejściowe, dźwięk i wydajność
  wymagają urządzenia. Obsługa aktualizacji nie instaluje automatycznie.
- Paczka nie zawiera muzyki objętej prawami autorskimi, firmware ani gier.

Podmiana root hbmenu.nro dopiero po zaakceptowaniu testu. Do jej wykonania
potrzebna będzie kopia oryginalnego hbmenu.nro i osobna instrukcja recovery.

## Test regresji po R34
- [ ] Muzyka i efekty nie przerywają podczas szybkiego przewijania i zmiany stron; okładki pojawiają się bez zatrzymania nawigacji.
- [ ] Zmień głośność, motyw oraz ulubione kilka razy i uruchom Plaza ponownie: ostatni stan musi zostać odtworzony.
- [ ] Na Home widać aplikacje i ikony folderów. Gry pojawiają się we właściwych folderach, rozpoznane NUP-y w Games lub Unknown games, a przypięta gra jest dostępna na Home.
- [ ] Nie testuj jeszcze uruchomienia gry z ważnym zapisem; Plaza nie modyfikuje zapisów i nie potwierdza zgodności przed rzeczywistym testem sprawdzonego backendu.

## R36: UX i dostępność
- [ ] Pierwszy start: pomiń samouczek; uruchom ponownie i otwórz go z Settings → About.
- [ ] L/R zmieniają strony (nie styl); DS: przejrzyj więcej niż cztery wpisy, sprawdź obie strzałki i wskaźnik stron.
- [ ] MINUS: wyszukaj fragment nazwy, użyj klawiatury, filtrów i przewijania. B wraca; A otwiera wybrany wynik.
- [ ] Na Home otwórz folder, wróć na poprzednią pozycję, przenieś kilka aplikacji naraz. Usuń tylko wirtualny folder testowy; pliki na SD mają pozostać bez zmian.
- [ ] Settings → Accessibility: większy tekst, mocny kontur, wysoki kontrast, reduced motion; Settings → Controls: zmień przypisanie, zapisz, uruchom ponownie.
- [ ] Settings → Advanced → Developer performance overlay: obserwuj stabilność frame/present/scan/paint podczas szybkiej nawigacji z muzyką. GPU N/A oznacza brak dostępnego pomiaru GPU, nie zero.
- [ ] Nie testuj ważnego zapisu na podstawie samego wykrycia pliku; uruchamiaj przez znany działający BreRun i zachowaj zapisy.

### R41 — dodatkowe próby

- Otwórz osobny NRO (nie zastępuj hbmenu.nro). Sprawdź szybki start i poczekaj
  na zakończenie tle indeksowania. W Diagnostics → Discovery audit znajdziesz
  przyczyny i liczniki; X pokazuje lokalne nazwy, nie udostępniaj ich publicznie.
- W Settings → Toolbar zmień kolejność i ikonę, dodaj skrót do znanej
  aplikacji, zrestartuj Plaza i sprawdź zapis. Ustawienia i wyszukiwanie nadal
  mają skróty z pada. Sprawdź sześć stylów osobno.
- Przytrzymaj Open na kaflu w Home przez około pół sekundy, przesuń go,
  zwolnij, wybierz Move/Swap albo Cancel. Sprawdź Undo w Home placement.
  Zwyczajne krótkie kliknięcie musi nadal otwierać aplikację.
- Settings → kaiHEN: sprawdź jedynie odczyt stanu. Nie uruchamiaj ani nie
  zatrzymuj ważnych pluginów podczas gry lub transferu. Potwierdzone akcje
  mogą przerwać działanie narzędzi; nie są wymagane do pierwszego testu.
- Porównaj CPU i GPU NRO w identycznych warunkach, bez OC. Zapisz FPS,
  czasy klatek i temperaturę po starcie, przełączaniu kategorii i stron.
  Jeśli GPU NRO nie startuje lub się zawiesza, wróć do osobnego CPU NRO.


### R42
- Settings → Audio → Local Music Player: dodaj własny testowy WAV/Opus w
  /Music, sprawdź pauzę, następny utwór, seek, shuffle, repeat, zmianę stylu i Stop.
- Storage → Browse SD otwiera tryb odczytu. Do testu Y File actions użyj
  wyłącznie małego pliku tekstowego utworzonego do testów w /Documents; sprawdź
  kopię, anulowanie, Kosz i przywrócenie. Nie testuj na jedynych kopiach danych.
- Przytrzymaj aplikację we własnym wirtualnym folderze, wybierz strefę Home,
  zwolnij i potwierdź. Sprawdź anulowanie i Undo po przeniesieniu.

## Dodatkowa bramka V1 — biblioteka, wydajność i bezpieczeństwo

Wykonuj na osobnym NRO, przy fabrycznych zegarach. Po pierwszym starcie
zanotuj czas do pierwszego używalnego menu i czas do zakończenia skanu;
po restarcie sprawdź, czy cache przyspieszył start. W ustawieniach
włącz nakładkę wydajności, utrzymując jej czytelność (domyślnie 50%).
Dla każdego z sześciu stylów wykonaj 30 sekund zwykłej nawigacji,
zmiany stron L/R, otwarcie ustawień i powrót. Zapisz obserwowane FPS,
p95 czasu klatki (jeżeli jest widoczne), maksymalny procent pojedynczego
rdzenia, GPU i temperaturę po około 2 minutach. Brak danych zanotuj jako N/A.
Nie używaj OC do zaliczenia celu 60 FPS oraz docelowo 40% na rdzeń,
z krótkimi skokami najwyżej 60%; pomiar hosta nie zalicza tych kryteriów.

- [ ] DS wyświetla wszystkie aplikacje, także na kolejnych stronach.
- [ ] L/R zmieniają strony, nie style; każda pozycja toolbar dostępna.
- [ ] Ulubione, foldery i ręczny układ przetrwały restart; B wraca w menu.
- [ ] Japońskie nazwy są czytelne; NUP używa dostępnych lokalnych metadanych.
- [ ] Brak karty gry pokazuje komunikat Retry/Cancel bez wyjścia do HOME.
- [ ] Własna muzyka nie przerywa płynności przy przełączaniu ekranów.
- [ ] Jeżeli wcześniej utworzono link BreRun i metadane zmieniły się,
  Plaza może wymagać jawnego ponownego potwierdzenia dokładnie tego samego
  skrótu. Nigdy nie zmieniaj profilu gry, ścieżki ani slotu zapisu.
- [ ] Test Home ROM pin wykonuj tylko na legalnym, własnym materiale
  testowym i kompatybilnym zainstalowanym backendzie.
- [ ] Klient aktualizacji lokalnej może wyłącznie przygotować staging;
  nie wykonuj automatycznej podmiany hbmenu ani plików zapisów.

Osobne eksperymenty (FTP, GPU scale, MTP, HTTPS, desktop companion) nie są
wymagane do testu podstawowego launchera. MTP i nowe HTTPS nie mają jeszcze
potwierdzonego natywnego transportu; nie szukaj ich jako działających
funkcji w zwykłym menu.

Od R47 raport diagnostyczny zamraża 1024 ostatnie poprawne odstępy klatek.
Zobacz [procedurę pomiarową](HARDWARE-ACCEPTANCE.md); po eksporcie wystarczy
podesłać plik diagnostyczny (nie zawiera nazw aplikacji ani zapisów).
Czysta paczka SD-ready umieszcza niezbędne informacje i licencje w
`switch/Plaza-NX2/notices/`, a oryginalną opcjonalną muzykę w
`switch/Plaza-NX2/builtin/`. Nie dotyka root hbmenu ani konfiguracji gry.
