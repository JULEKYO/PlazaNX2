# Plaza-NX2 — eksperymentalny GPU, test na konsoli

To osobny test, nie wydanie V1. Zachowaj działający launcher i kopię zapasową.

1. Skopiuj dwa katalogi z switch/ do /switch/ na SD. Nie podmieniaj hbmenu.nro.
2. Najpierw otwórz Plaza-NX2-GPU-lab (syntetyczna biblioteka, bez zmian danych). Sprawdź rzeczywisty napis GL_RENDERER, FPS i stabilność przy fabrycznych zegarach.
3. Jeżeli lab działa, otwórz Plaza-NX2-GPU-experimental (pełny launcher). Używa dotychczasowych ustawień Plaza w /switch/Plaza-NX2/config. Jeśli GPU nie startuje lub zawiesza się, wróć do działającego programowego NRO R39/R40.
4. W Settings → Advanced włącz Developer performance overlay. Porównaj skan startowy, menu, zmianę stylów, obciążenie każdego rdzenia, GPU i temperatury. Testuj bez OC.
5. Foldery, wyszukiwanie, ustawienia, japońskie nazwy i okładki powinny działać tak samo jak w R39. Nie używaj wartości hostowych jako wyników konsoli.
6. Opcjonalna oryginalna muzyka: skopiuj `optional/builtin/quiet-orbit.opus` do `/switch/Plaza-NX2/builtin/quiet-orbit.opus` tylko jeśli tego pliku nie ma. Własne pliki muzyki mają pierwszeństwo.
7. Opcjonalny dźwięk optional/sfx/click.wav skopiuj do /switch/Plaza-NX2/sfx/click.wav **tylko jeśli nie masz własnego pliku o tej nazwie**.
8. Dla gier NUP użyj oficjalnie wygenerowanych skrótów BreRun 1.3. W Plaza wybierz grę → Y Options → Link existing BreRun shortcut → wybierz i jawnie potwierdź dokładny skrót. Potwierdzenie nie uruchamia gry. Następne A sprawdza aktualny skrót i dopiero prosi zwykły loader o start. Nie zmieniaj trybu, profilu ani slotu zapisu. Najpierw przetestuj bezpieczną grę; nie zapisuj w wartościowym save, jeśli coś się nie zgadza.

Nie ma deklaracji 60 FPS ani gotowości do wydania, dopóki rzeczywisty test na Switchu 2 tego nie potwierdzi.


Od R41 wspólne archiwum diagnostyczne zawiera także osobny
`switch/Plaza-NX2-CPU-diagnostic/PlazaNX2-CPU-diagnostic.nro` z tego samego
commitu. To wersja CPU do bezpośredniego porównania; nie zastępuje hbmenu.nro.


R42 dodaje pomiar zajętości dostępnych rdzeni na podstawie liczników systemu
oraz opcjonalny nieblokujący timer GPU (N/A, jeśli sterownik nie wspiera
EXT_disjoint_timer_query). To nie jest benchmark z urządzenia: porównaj te
same ekrany i tryby na stockowych zegarach, nie używaj OC do zaliczenia testu.

R46 ogranicza liczbę wywołań rysowania w rendererze GPU bez zmiany obrazu
w hostowym GLES. Testuj jednak fizycznie tab switching i idle; wynik
software Mesa nie jest deklaracją FPS konsoli. Jeżeli paczka zawiera
osobny GPU scale lab lub FTP diagnostic, są to osobne opcjonalne programy.
Nie uruchamiaj eksperymentalnego FTP poza zaufaną prywatną siecią;
nie tworzy ani nie udostępnia innych katalogów.
