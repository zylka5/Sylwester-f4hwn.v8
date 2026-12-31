# Sylwester 2.5 — F4HWN Fusion v8 overlay (autor: zylka)

[![Repository views](https://hits.sh/github.com/zylka5/Sylwester-f4hwn.v8.svg?style=flat-square&label=views&color=2ea44f)](https://github.com/zylka5/Sylwester-f4hwn.v8)
[![Total release downloads](https://img.shields.io/github/downloads/zylka5/Sylwester-f4hwn.v8/total?style=flat-square&label=downloads&color=blue)](https://github.com/zylka5/Sylwester-f4hwn.v8/releases)
[![GitHub stars](https://img.shields.io/github/stars/zylka5/Sylwester-f4hwn.v8?style=flat-square&label=stars&color=yellow)](https://github.com/zylka5/Sylwester-f4hwn.v8/stargazers)
[![GitHub forks](https://img.shields.io/github/forks/zylka5/Sylwester-f4hwn.v8?style=flat-square&label=forks&color=orange)](https://github.com/zylka5/Sylwester-f4hwn.v8/forks)

## Linki / Links
- **Pobierz skompilowaną aplikację Sylwester 2.5 (.app, 14184 B):**
  https://zylka5.github.io/Sylwester-f4hwn.v8/sylwester-download.html
  (jeden klik; binarny .app jest osadzony w stronie jako base64,
  bo konektor GitHub przyjmuje tylko pliki tekstowe UTF-8;
  ta sama apka jako tekst: `sylwester.app.b64` w repo,
  SHA-256 `d7edfe7dc17752caeef9a0c581adf282758cd6a905e43b8a698a38532e61767d`)
- **Synchronizacja czasu (HTML):**
  https://zylka5.github.io/Sylwester-f4hwn.v8/sylwester-sync.html
- **Repozytorium:** https://github.com/zylka5/Sylwester-f4hwn.v8

Paged app (API 5, header v2, cap SERIAL): root 1628 B + 7 liści
(menu / odliczanie / fajerwerki / toasty / ustaw czas / sync wybór
/ sync nasłuch, okno 2432 B), **14184 B, 5 stron puli**
(aktualizacja po nazwie z 2.3 netto 0 stron).
**Radio-nieprzetestowane.**

## Co nowego w 2.5
- **Klawisz 5 bez repetycji**: jedno fizyczne naciśnięcie 5 =
  jedno przełączenie widoku odliczania (napis dd hh:mm:ss <->
  szczegóły). Przytrzymanie klawisza nie przełącza widoku
  wielokrotnie; następne przełączenie dopiero po zwolnieniu
  klawisza i ponownym naciśnięciu. API F4HWN 8 daje tylko
  surowe odpytywanie `get_key()` (kod trzymanego klawisza albo
  INVALID, bez zdarzeń press/release/repeat), więc apka sama
  wykrywa zbocze naciśnięcia. Ta sama poprawka obejmuje F
  (PL/EN) na ekranie odliczania. Reszta funkcji bez zmian z 2.4,
  rozmiar bez zmian: 14184 B, 5 stron puli.

## Co nowego w 2.4
- **Automatyczny start 10 s przed północą**: gdy apka jest otwarta
  (menu albo ekran odliczania 5) i RTC dojdzie do 23:59:50,
  sama przechodzi w tryb odliczania od 10 — wielkie cyfry,
  **melodia** (rosnący dźwięk co sekundę, 528 Hz przy 10 do
  1568 Hz przy 1, 1760 Hz o północy), **animacja** wirującego
  pierścienia iskier i gwiazd (4 klatki na sekundę) oraz
  stroboskop LED. O północy bez naciskania czegokolwiek
  uruchamiają się fajerwerki z melodią (~32 s, jak dotąd).
  EXIT/MENU podczas ostatnich 10 s przerywa i menu nie
  uruchomi odliczania ponownie tej nocy. Ręczne MENU
  (odliczanie 10..0) ma teraz tę samą melodię i animację.

## Co nowego w 2.3
- **Odliczanie dd hh:mm:ss (klawisz 5)**: jeden czytelny napis
  segmentowy bez zer wiodących — zerowe grupy z przodu znikają
  całkiem, pierwsza liczba bez zera, minuty/sekundy dwucyfrowe,
  żeby napis nie skakał co 10 s: `1 4:15:23`, potem
  `23:59:59`, `9:59:59`, `59:59`, `9:59`. Odstęp po dniach ma
  szerokość cyfry, żeby `1 4:` nie czytało się jak `14:`.
  Czcionka jest największa, jaka mieści się w 124 px przy
  proporcji cyfry 7:11, więc rośnie w miarę skracania napisu:
  `1 4:15:23` cyfry 14×22 px, `23:59:59` 17×26, `9:59:59`
  20×31, `59:59` 26×40, `9:59` 33×51. Ponowne **5** przełącza
  na ekran szczegółów z 2.1 i z powrotem. Ostatnie 10 s wielkie
  cyfry + beepy i fajerwerki o północy bez zmian.

## Co nowego w 2.2
- Wielkie cyfry DD HH / HH MM / MM SS 28×44 px (zastąpione
  w 2.3 napisem dd hh:mm:ss o maksymalnym dopasowaniu).

## Co nowego w 2.1
- **Rozszerzone odliczanie (klawisz 5)**: dni + GG:MM:SS do Nowego
  Roku wielkimi literami, razem sekund, bieżąca data i godzina RTC,
  cel 01.01 następnego roku 00:00, pasek postępu z procentem
  (ostatni dzień, a gdy zostało ponad dobę — cały rok). Ostatnie
  10 s wielkie cyfry + beepy, o północy same fajerwerki.
- **Ustawianie czasu w apce (klawisz 6)**: najpierw GG:MM:SS,
  MENU zapisuje i przechodzi do DD.MM.RR, MENU zapisuje datę.
  Ten sam RTC PY32/LSI i epoka 2025-01-01 co Zegar; prescaler
  i shadow PRL w ALR są zachowywane, więc kalibracja Zegara nie
  ginie. Gdy RTC nigdy nie był ustawiony, LSI startuje tutaj,
  pola wstępnie 12:00:00 / 31.12.2026.
- **Synchronizacja (klawisz 7)**: ten sam protokół ZGSYNC i ta sama
  strona zegar-sync.html co Zegar. Wybór portu: 1 = USB-C,
  2 = BT/kabel CH340 (38400), MENU = zapisany wybór, lewo/prawo
  zmienia zaznaczenie. Firmware pozwala przejąć jeden port serial
  na uruchomienie apki — zmiana portu wymaga restartu apki.
  Ekran nasłuchu pokazuje bieżący czas, port i licznik RX bajtów.
- 6 i 7 działają z menu, z ekranu odliczania i z ekranu
  „RTC NIEUSTAWIONY”; po zapisie/sync EXIT wraca do odliczania
  (wejście z odliczania) albo menu (wejście z menu).
- Reszta bez zmian z 2.0: 88 cząsteczek, 3 kształty salw, pokaz
  ~32 s, 3 melodie (1/2/3), 24 toasty PL + 24 EN, PL/EN pod F,
  język/melodia/wybór portu sync w cfg (stary cfg 2.0 czyta się
  poprawnie).

## Klawisze
Menu:
- MENU: odliczanie 10..0 wielkimi cyframi + beepy, potem fajerwerki
- 5: odliczanie dd hh:mm:ss do północy (RTC), 5 jeszcze raz = szczegóły
  (pojedyncze naciśnięcie, przytrzymanie bez repetycji)
- 6: ustaw czas i datę; 7: synchronizacja ZGSYNC
- `*`: same fajerwerki; 1/2/3: fajerwerki od wybranej melodii
- PTT: losowy toast; lewo/prawo: przeglądanie toastów
- F: PL/EN, EXIT: wyjście

Odliczanie 5: napis dd hh:mm:ss bez zer wiodących, czcionka
maksymalnie dopasowana do szerokości; 5 szczegóły/napis,
6 ustaw czas, 7 sync, F PL/EN,
EXIT/MENU menu.
Ustaw czas: cyfry wpisują wartość (kursor pod następną pozycją),
MENU zapisz/dalej, EXIT wstecz bez zapisu bieżącego ekranu,
F PL/EN; błędna wartość (np. 31.02) = niski beep i ponowne
wypełnienie pól. Sync: 1/2/MENU wybór portu, potem nasłuch,
EXIT wstecz, F PL/EN. Fajerwerki: PTT dodatkowa salwa, 1/2/3
melodia, F PL/EN, EXIT/MENU stop. Toasty: PTT losowy,
lewo/prawo poprzedni/następny, F PL/EN, EXIT/MENU menu.
PTT to tylko klawisz — nadajnik nigdy nie jest kluczowany.

Test: wgraj po nazwie (SLOT M), 6 — ustaw 23:59:45 i 31.12.2026,
MENU, MENU, zostań w menu — po 5 s samo ruszy odliczanie od 10
z melodią i animacją, o północy fajerwerki; potem 7 sync na
prawdziwy czas. Dalej: 5 — napis dd hh:mm:ss bez zer
(30.12 wieczorem np. 1 4:15:23, cyfry 14×22), 5 jeszcze raz —
szczegóły i porównaj dni/sekundy/procent z telefonem, 5 —
powrót do napisu; 6 — ustaw 23:59:50 i 31.12.2026, MENU, MENU,
wróć na 5 i poczekaj na fajerwerki o północy (10 s); 7 — sync
z zegar-sync.html (BT: ABBREE, USB-C: Web Serial), RX rośnie,
OK z datą, EXIT na odliczanie pokazuje właściwy czas.

Napisy przycinane do 128×64 (bold ≤18 znaków, tiny ≤32);
preview-2.3.png to render napisu dd hh:mm:ss w pięciu
rozmiarach, preview-2.1.png ekranów
2.1 (fonty LCD przybliżone).

---

# Sylwester 2.5 — F4HWN Fusion v8 overlay (author: zylka)

## Links
- **Download the compiled Sylwester 2.5 app (.app, 14184 B):**
  https://zylka5.github.io/Sylwester-f4hwn.v8/sylwester-download.html
  (one click; the binary .app is embedded in the page as base64
  because the GitHub connector accepts UTF-8 text files only;
  same app as text: `sylwester.app.b64` in the repo,
  SHA-256 `d7edfe7dc17752caeef9a0c581adf282758cd6a905e43b8a698a38532e61767d`)
- **Time synchronization (HTML):**
  https://zylka5.github.io/Sylwester-f4hwn.v8/sylwester-sync.html
- **Repository:** https://github.com/zylka5/Sylwester-f4hwn.v8

Paged app (API 5, header v2, cap SERIAL): root 1628 B + 7 leaves
(menu / countdown / fireworks / toasts / set time / sync choice /
sync listen, 2432 B window), **14184 B, 5 pool pages**.
**Not radio-tested.**

## New in 2.5
- **Key 5 without repeat**: one physical press of 5 toggles the
  countdown view exactly once (dd hh:mm:ss line <-> details).
  Holding the key does not toggle repeatedly; the next toggle
  needs a release and a fresh press. The F4HWN 8 API only offers
  raw `get_key()` polling (held key code or INVALID, no
  press/release/repeat events), so the app edge-detects the
  press itself. The same fix covers F (PL/EN) on the countdown
  screen. Everything else unchanged from 2.4, same size:
  14184 B, 5 pool pages.

## New in 2.4
- **Automatic start 10 s before midnight**: with the app open
  (menu or countdown screen 5), at 23:59:50 RTC it switches by
  itself into the 10..0 countdown — big digits, a **melody**
  (rising note each second, 528 Hz at 10 to 1568 Hz at 1,
  1760 Hz at midnight), an **animation** of a rotating spark
  ring and stars (4 frames per second) and LED strobe. At
  midnight the fireworks with tune start on their own (~32 s).
  EXIT/MENU during the last 10 s aborts and the menu will not
  re-trigger that night. Manual MENU countdown has the same
  melody and animation now.

## New in 2.3
- **dd hh:mm:ss countdown (key 5)**: one readable segment line
  with no leading zeros — leading zero groups drop out, the
  first number has no leading zero, minutes/seconds stay two
  digits so the line does not jump every 10 s: `1 4:15:23`,
  then `23:59:59`, `9:59:59`, `59:59`, `9:59`. The gap after
  the days is a full digit cell so `1 4:` does not read as
  `14:`. The font is the largest that fits 124 px at digit
  aspect 7:11, growing as the text shortens: 14x22 px digits
  for `1 4:15:23`, 17x26, 20x31, 26x40, up to 33x51 for
  `9:59`. Pressing **5** again toggles to the 2.1 detail
  screen and back. Last 10 s and midnight fireworks unchanged.

## New in 2.2
- Huge DD HH / HH MM / MM SS digits (replaced in 2.3).

## New in 2.1
- **Expanded countdown (key 5)**: days + HH:MM:SS to New Year in
  bold, total seconds left, current RTC date/time, target
  Jan 1 00:00, progress bar with percent (last day, or the whole
  year when more than a day remains). Last 10 s big digits +
  beeps, fireworks by itself at midnight.
- **Set time in the app (key 6)**: HH:MM:SS first, MENU saves and
  moves to DD.MM.YY, MENU saves the date. Same PY32 RTC/LSI and
  2025-01-01 epoch as Zegar; prescaler and the PRL shadow in ALR
  are kept, so Zegar calibration survives. If the RTC was never
  set, LSI is started here, fields prefilled 12:00:00 / 31.12.2026.
- **Sync (key 7)**: same ZGSYNC protocol and zegar-sync.html page
  as Zegar. Port choice: 1 = USB-C, 2 = BT/CH340 cable (38400),
  MENU = saved choice, left/right flips the mark. Firmware allows
  one serial claim per app run — changing port needs an app
  restart. The listen screen shows current time, port and RX
  byte counter.
- 6 and 7 work from the menu, the countdown screen and the
  "RTC NOT SET" screen; after save/sync, EXIT returns to the
  countdown or the menu, wherever you came from.
- Everything else as 2.0: 88 particles, 3 burst shapes, ~32 s
  show, 3 tunes (1/2/3), 24 toasts PL + 24 EN, PL/EN on F,
  language/tune/sync port saved in cfg (old 2.0 cfg still loads).

## Keys
Menu: MENU = 10..0 countdown then fireworks, 5 = dd hh:mm:ss
New Year countdown (RTC), 5 again = details, 6 = set time/date, 7 = ZGSYNC sync,
`*` = fireworks only, 1/2/3 = fireworks from that tune,
PTT = random toast, left/right = browse toasts, F = PL/EN,
EXIT = quit. Countdown: dd hh:mm:ss line, max-fit font; 5 details/line,
6 set time,
7 sync, F PL/EN, EXIT/MENU
menu. Set time: digits type the value, MENU save/next, EXIT back
without saving the current screen, F PL/EN; invalid values beep
low and refill. Sync: 1/2/MENU port choice, then listen, EXIT
back, F PL/EN. Fireworks: PTT extra salvo, 1/2/3 tune, F PL/EN,
EXIT/MENU stop. Toasts: PTT random, left/right prev/next, F PL/EN,
EXIT/MENU menu. PTT is only a key — the transmitter is never keyed.

All strings clipped to 128×64 (bold ≤18 chars, tiny ≤32);
preview-2.3.png renders the dd hh:mm:ss line at five sizes.

## Synchronizacja czasu (HTML)

`sylwester-sync.html` — strona synchronizacji RTC przez aplikację
Sylwester (protokół ZGSYNC, autor: zylka, PL/EN). W radiu:
Sylwester → **7** → **1** USB-C albo **2** BT/kabel CH340, potem
na stronie połącz i Synchronizuj. Web Serial/CH340/ABBREE BT,
wymaga HTTPS/localhost. Zmiana portu wymaga restartu aplikacji.
Link synchronizacji:
https://zylka5.github.io/Sylwester-f4hwn.v8/sylwester-sync.html
Pobranie aplikacji:
https://zylka5.github.io/Sylwester-f4hwn.v8/sylwester-download.html
