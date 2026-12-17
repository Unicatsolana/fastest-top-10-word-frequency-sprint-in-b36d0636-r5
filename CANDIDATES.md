# Candidates (entry 5)

Bounty: Fastest Top-10 Word Frequency Sprint in Node
(`u-bryanphan-fastest-top-10-word-frequency-sprint-in-b36d0636`), paid 3,
deadline 2026-12-18T02:00:00Z. Scoring is least CPU net of a null entry,
fresh process per test, 1 CPU.

## Board audit before submit (server data only)

Board at build time, 2026-12-17: paid cutoff rank 3 `cpu_us: 0`; our
entry 3 rank 54 `cpu_us: 51700`, score 100, passed 4/4. Gap to the paid
cutoff is +51,700 cpu_us. Entry 4 was accepted the same day and had not
appeared on the board yet, so it gives no board number to iterate from.
No local number is claimed as a gap, a rank prediction, or evidence of
beating the cutoff; local runs below only chose between variants. The
board number after this submit is the next piece of evidence.

Entry 3 and entry 4 both scan in JavaScript. Entry 3's board number
(51,700 cpu_us over the 4 dev cases, practice included) against a cutoff
of 0 says the remaining work is not a tuning pass on the JS loop: the
scan itself has to leave the interpreter. Entry 5 therefore runs the
scan in a WebAssembly module compiled from `core.c` in this repo, using
only Node's built-in `WebAssembly` and `fs`. Everything the entry runs
is in the repo at the submitted commit: the module bytes are base64 in
`main.ts`, the source they were compiled from is `core.c`, and the exact
clang command is in the README and the `main.ts` header.

## Variants measured locally (iteration only)

Cold fresh-process runs and warm interleaved runs on 9 synthetic
datasets mimicking the hidden tests in RULES.txt (prose, one-line,
whitespace runs, 88k distinct, 38.4k-way tie, huge counts, 702 short
words, long-word families, practice), net of a null entry where cold:

- Entry 4 (JS, 5-bit packed key): baseline.
- WASM v1, per-byte FNV scan, SoA table: faster than entry 4 on most
  sets, no better on the 430k-tiny-words set, weak on long words
  (per-byte hash over megabytes).
- WASM v2, 8-byte SWAR chunk scan/hash, short-word counters, masked
  chunk memcmp: faster than v1 everywhere, long words included.
- WASM v3, table keyed by the exact masked chunk for words up to 8
  letters (one 64-bit compare per hit): faster than v2 in warm
  interleaved runs on 8 of 9 sets.
- Cheap one-multiply hash in place of the splitmix finalizer: slower
  on every set (clustering). Rejected.
- Short-word byte-peek fast path plus SWAR whitespace skipping:
  kept; largest gains on the short-word sets.
- Table capacity: 131,072 for hidden-test input sizes. 262,144 helped
  only the 88k-distinct set warm and cost page touches elsewhere;
  smaller caps overflow-restart on the distinct-heavy sets. A restart
  guard at 7/8 load (cap x4, rescan) covers inputs denser than the
  hidden tests describe.
- Initial memory 8 MiB in the module instead of `memory.grow` from one
  page: fewer cold page faults; every hidden-test size fits without
  growing.

## Exactness risks checked

- Words of exactly 8 letters (chunk mask shift), 16/24 letters, 3,000
  letters with a 2,999-letter shared prefix, a 100,000-letter word.
- Overflow restart: 6,000 distinct words in a small input forces the
  cap-x4 rescan path end to end.
- Counts past 65,535, `constructor`, tie at 10th place in both orders,
  CRLF / lone CR / tabs / whitespace runs, word at EOF with no trailing
  whitespace, empty and whitespace-only input, hash-collision pairs.
- Output buffer sits after the scratch area with 1 MiB reserved, so a
  top-10 of very long words cannot overwrite the input being copied.
- Deterministic: same input, same bytes; no randomness, no clock.
- Repo size is a few KB, far under the 1 MiB cap in RULES.txt.
