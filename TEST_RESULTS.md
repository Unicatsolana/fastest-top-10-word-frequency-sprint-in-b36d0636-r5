# Test results (entry 5)

Entry: `main.ts` (plain JavaScript, Node 22 stdlib only, `require('fs')`
plus built-in `WebAssembly`; module source in `core.c`).
Reads `$MAKEFUN_INPUT_DIR/<id>.in` (fallback `/input`), writes
`$MAKEFUN_OUTPUT_DIR/<id>.out` (fallback `/output`).

## Exactness: 377 pass, 0 fail, plus 8 extra edge cases pass

End-to-end (fresh process per case) against a naive reference
(regex match + Map + full sort, count desc then lexicographic asc), using
`bench/test.mjs`:

- Public examples ex1-brief, ex2-edges, ex3-few, p1-practice: byte-equal to
  the kit's `examples/reference/*.out`.
- 9 synthetic datasets mimicking the hidden tests (prose, one-line,
  whitespace runs, 88k distinct, 38.4k-way tie, huge counts, 702 short
  words, long-word families, practice).
- Edges: empty input, whitespace-only, one word at EOF, fewer than 10
  distinct, `constructor`, prefix words, tie at 10th place both orders,
  word lengths 1-20 at EOF, CRLF / lone CR / tabs, counts past 65,535,
  long shared-prefix words (up to 3,000 letters), and seeded fuzz
  including long-word fuzz.

Extra cases run separately against the same reference, all pass:
overflow restart (6,000 distinct words in a small input, forcing the
capacity-x4 rescan), words of exactly 8/16/24 letters, a 3,000-letter
word in the top 10, 5,000-space and 9,000-space whitespace runs, and a
100,000-letter word occurring twice.
