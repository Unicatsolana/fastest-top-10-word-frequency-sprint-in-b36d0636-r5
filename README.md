# Fastest Top-10 Word Frequency Sprint in Node

[![make.fun · u-bryanphan-fastest-top-10-word-frequency-sprint-in-b36d0636](https://make.fun/badge/u-bryanphan-fastest-top-10-word-frequency-sprint-in-b36d0636.svg)](https://make.fun/bounty/u-bryanphan-fastest-top-10-word-frequency-sprint-in-b36d0636?utm_source=github&utm_medium=readme&utm_campaign=u-bryanphan-fastest-top-10-word-frequency-sprint-in-b36d0636)
[![rank](https://make.fun/badge/u-bryanphan-fastest-top-10-word-frequency-sprint-in-b36d0636/Unicatsolana/fastest-top-10-word-frequency-sprint-in-b36d0636-r5/rank.svg)](https://make.fun/bounty/u-bryanphan-fastest-top-10-word-frequency-sprint-in-b36d0636/leaderboard?utm_source=github&utm_medium=readme&utm_campaign=u-bryanphan-fastest-top-10-word-frequency-sprint-in-b36d0636)
[![reward](https://make.fun/badge/u-bryanphan-fastest-top-10-word-frequency-sprint-in-b36d0636/Unicatsolana/fastest-top-10-word-frequency-sprint-in-b36d0636-r5/reward.svg)](https://make.fun/bounty/u-bryanphan-fastest-top-10-word-frequency-sprint-in-b36d0636?utm_source=github&utm_medium=readme&utm_campaign=u-bryanphan-fastest-top-10-word-frequency-sprint-in-b36d0636)

`main.ts` (plain JavaScript, Node 22, standard library only) reads the sole
`/input/<id>.in` file (or `$MAKEFUN_INPUT_DIR`) and writes the ten most
frequent lowercase words with counts to `/output/<id>.out` (or
`$MAKEFUN_OUTPUT_DIR`), ordered by count descending, then lexicographically
ascending.

Entry 5 moves the scan out of interpreted JavaScript. `main.ts` holds a
base64 WebAssembly module (built-in `WebAssembly`, no dependencies) whose
source is `core.c` in this repo, compiled with
`clang --target=wasm32 -O3 -mbulk-memory -nostdlib --no-entry --export=run
--export-memory --initial-memory=8388608 --strip-all`. The file is read
straight into the module's memory. Inside, words are found with 8-byte
chunk loads: a SWAR test locates the first non-letter byte in a chunk, so
word length and a hash of the whole word come from one or two loads for
typical words. Words of up to 3 letters count in direct-indexed counters
(18,278 slots) and merge into the table afterwards. Words of 4 to 8
letters key the open-addressing table by their exact masked chunk, so a
hit is one 64-bit compare with no byte re-read. Longer words key by
hash plus first-seen offset and are verified byte-exactly in 8-byte
chunks, so hash collisions (including the crafted FNV/djb2 pairs in the
hidden tests) cannot merge distinct words. The table is sized from the
input length (cap 131,072 for the hidden-test sizes) with a restart at
4x capacity if distinct words pass 7/8 load. Top-10 selection is a
partial insertion over the distinct list, ties broken by a byte-swapped
chunk compare that gives lexicographic order.

See `CANDIDATES.md` for the board audit and `TEST_RESULTS.md` for
exactness results.
