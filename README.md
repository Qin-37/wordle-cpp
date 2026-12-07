# Wordle (C++)

A terminal Wordle clone written in C++ for a first-year programming course,
kept together with its four iterations so the evolution of the design is
visible.

| version | size | what changed |
|---|---|---|
| V1 | 29 kB | fixed 5-letter loop, hard-coded answer list |
| V2 | 31 kB | input validation, duplicate-letter colouring |
| V3 | 33 kB | guess pool + answer pool, statistics |
| V3.1 | 35 kB | bug fixes, cleaner game loop |

## Layout

```
versions/   WordleGame.h + V1 / V2 / V3 / V3.1 sources
data/       poem.txt (word bank), possible_answer.txt, possible_guess.txt
docs/       original assignment brief
```

## Build

```bash
g++ -std=c++17 -O2 versions/WordleGameV3.1.cpp -o wordle
./wordle
```

The data files are opened by relative path; run from the repository root or
copy `data/` next to the binary.
