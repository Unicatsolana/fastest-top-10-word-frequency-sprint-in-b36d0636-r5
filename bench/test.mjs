// Exactness: run ../main.ts end-to-end (fresh process, MAKEFUN_*_DIR) on
// edge cases + fuzz, compare against a naive regex+Map+sort reference.
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { spawnSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';

const here = path.dirname(fileURLToPath(import.meta.url));
const main = path.join(here, '..', 'main.ts');
const kit = path.join(here, '..', '..', 'makefun-kit-word-freq',
  'u-bryanphan-fastest-top-10-word-frequency-sprint-in-b36d0636-kit');

function ref(buf) {
  const m = new Map();
  for (const w of buf.toString('latin1').match(/[a-z]+/g) || [])
    m.set(w, (m.get(w) || 0) + 1);
  return [...m.entries()]
    .sort((a, b) => b[1] - a[1] || (a[0] < b[0] ? -1 : 1))
    .slice(0, 10).map(([w, c]) => w + ' ' + c).join('\n') + (m.size ? '\n' : '');
}

const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'wfr3-test-'));
const inD = path.join(tmp, 'in'), outD = path.join(tmp, 'out');
fs.mkdirSync(inD); fs.mkdirSync(outD);
let pass = 0, fail = 0;
function check(name, buf, expected) {
  fs.writeFileSync(path.join(inD, 'case.in'), buf);
  const r = spawnSync('node', [main], {
    env: { ...process.env, MAKEFUN_INPUT_DIR: inD, MAKEFUN_OUTPUT_DIR: outD } });
  if (r.status !== 0) { fail++; console.log('FAIL(exit)', name, r.stderr.toString().slice(0, 300)); return; }
  const got = fs.readFileSync(path.join(outD, 'case.out'), 'utf8');
  const exp = expected !== undefined ? expected : ref(buf);
  if (got === exp) pass++;
  else { fail++; console.log('FAIL', name, JSON.stringify(got.slice(0,200)), '!=', JSON.stringify(exp.slice(0,200))); }
}

// public examples, byte-equal to kit reference
for (const id of ['ex1-brief', 'ex2-edges', 'ex3-few', 'p1-practice']) {
  check(id, fs.readFileSync(path.join(kit, 'examples/input', id + '.in')),
        fs.readFileSync(path.join(kit, 'examples/reference', id + '.out'), 'utf8'));
}
// synthetic bench sets
for (const f of fs.readdirSync(path.join(here, '..', '..', 'makefun-word-freq-r2', 'bench', 'data')).filter(f => f.endsWith('.in'))) {
  check(f, fs.readFileSync(path.join(here, '..', '..', 'makefun-word-freq-r2', 'bench', 'data', f)),
        fs.readFileSync(path.join(here, '..', '..', 'makefun-word-freq-r2', 'bench', 'data', f.replace(/\.in$/, '.out')), 'utf8'));
}
// edges
const B = s => Buffer.from(s);
check('empty', B(''));
check('ws-only', B(' \t\r\n \r  '));
check('one-eof', B('hello'));
check('constructor', B('constructor constructor constructor a a'));
check('prefix', B('ab aba abb b abc abcd ab aba b'));
check('tie10-fwd', B('a b c d e f g h i j k l '.repeat(3)));
check('tie10-rev', B('l k j i h g f e d c b a '.repeat(3)));
check('crlf-cr-tabs', B('\t alpha\r\nbeta\ralpha  \t beta\n\nalpha'));
for (let len = 1; len <= 20; len++)
  check('len-eof-' + len, B('x '.repeat(3) + 'y'.repeat(len)));
check('counts-big', B(('a '.repeat(65535)) + ('be '.repeat(65536)) +
                       ('cat '.repeat(98304)) + ('do '.repeat(131074))));
// long words: shared 2999 prefix, prefix-of, doubled
const p2999 = 'a'.repeat(2999);
check('long-prefix', B([p2999 + 'b', p2999 + 'a', p2999, p2999 + 'b', p2999 + 'a', p2999 + 'a'].join(' ')));
const p1500 = 'z'.repeat(1500);
check('long-1500', B([p1500, p1500 + 'z', p1500, p1500 + 'z', p1500 + 'z'].join(' ')));
const p600 = 'q'.repeat(600);
check('long-double', B([p600, p600 + p600, p600].join(' ')));
// hash-collision pairs (FNV-1a, djb2) counted exactly
check('fnv-collision', B('reatute '.repeat(5) + 'xuujdfz '.repeat(3)));
check('djb2-collision', B('cgpminn '.repeat(2) + 'mfxivhz '.repeat(7)));

// fuzz
function rng(seed) {
  let a = seed >>> 0;
  return () => { a |= 0; a = (a + 0x6D2B79F5) | 0;
    let t = Math.imul(a ^ (a >>> 15), 1 | a);
    t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t;
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
}
const seps = [' ', '  ', '\t', '\n', '\r\n', '\r', ' \t ', '\n\n'];
for (let trial = 0; trial < 300; trial++) {
  const r = rng(1000 + trial);
  const vocabSize = 1 + Math.floor(r() * 200);
  const vocab = [];
  for (let i = 0; i < vocabSize; i++) {
    const len = 1 + Math.floor(r() * 14);
    let w = ''; for (let k = 0; k < len; k++) w += String.fromCharCode(97 + Math.floor(r() * 26));
    vocab.push(w);
  }
  if (trial % 10 === 0) vocab.push('constructor', 'ab', 'aba', 'abb', 'b');
  const toks = [];
  const ntok = Math.floor(r() * 3000);
  for (let i = 0; i < ntok; i++) toks.push(vocab[Math.floor(vocab.length * Math.pow(r(), 2))]);
  let s = r() < 0.5 ? seps[Math.floor(r() * seps.length)] : '';
  for (const t of toks) s += t + seps[Math.floor(r() * seps.length)];
  if (r() < 0.5 && toks.length) s = s.slice(0, -1);
  check('fuzz-' + trial, B(s));
}
for (let trial = 0; trial < 30; trial++) {
  const r = rng(5000 + trial);
  const plen = 100 + Math.floor(r() * 2900);
  let prefix = ''; for (let i = 0; i < plen; i++) prefix += String.fromCharCode(97 + Math.floor(r() * 26));
  const fam = [prefix, prefix + 'a', prefix + 'b', prefix.slice(0, plen - 1),
               prefix + 'aa', 'short', 'constructor'];
  const toks = [];
  for (let i = 0; i < 200; i++) toks.push(fam[Math.floor(r() * fam.length)]);
  check('longfuzz-' + trial, B(toks.join(' ') + '\n'));
}
fs.rmSync(tmp, { recursive: true, force: true });
console.log(`\n${pass} pass, ${fail} fail`);
process.exit(fail ? 1 : 0);
