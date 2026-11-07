Testy lexikalneho analyzatora (zakladne zadanie, bez rozsireni)

ok/   programy, ktore musi skener spracovat bez chyby (exit 0)
err/  programy s lexikalnou chybou (exit 1)

Spustenie (scanner_test vracia navratovy kod chyby):
  gcc -Wall -Wextra -std=c11 -g scanner_test.c scanner.c str.c -o scanner_test
  ./lextests/run.sh ./scanner_test

Skript kontroluje len navratovy kod. Pri ok/ testoch si raz pozri aj vystup
tokenov (./scanner_test < lextests/ok/xxx.ifj), ci sedia hodnoty a INDENT/DEDENT.

Prehlad:
  ok01-03  identifikatory, klucove slova, identifikatory zacinajuce klucovym slovom
  ok04     Int literaly vratane podciarkovnikov
  ok05     Double literaly (bodka, exponent, pripona d/D, podciarkovniky)
  ok06-07  retazce, escape sekvencie, viacriadkove retazce
  ok08-11  operatory, bodkociarky, Unit literal, tokeny bez medzier
  ok12-16  riadkove, blokove a vnorene komentare, komentar pred prologom a na konci
  ok17-18  prolog s medzerami, @main na samostatnom riadku
  ok19-26  odsadenie: vnorenie, viac DEDENTov, prazdne riadky, bez \n na konci,
           zatvorky cez viac riadkov, nepravidelne velkosti odsadenia
  err_char_XX  neznamy znak (XX = hex kod znaku)
  err01-07 osamote _, Int literaly
  err08-16 Double literaly
  err17-23 retazce a escape sekvencie
  err24-25 neukonceny (vnoreny) komentar
  err26-29 tabulator a chybny navrat odsadenia
  err30-32 chybna anotacia @main
