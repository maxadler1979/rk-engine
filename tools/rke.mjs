// rke.mjs -- сборщик библиотеки RKE из исходников src/*.inc (мнемоники 8080, синтаксис ассемблера РК).
//
//   node tools/rke.mjs gen        -> out/x80cc/  (для x80cc: МОДУЛЬ.asm в мнемониках Z80 + rke.h)
//                                    out/RKE/    (для диска РК: .INC в кодировке РК, SC_*.INC -- Small C,
//                                                 RKE.H, шаблоны tmpl/)
//
// Метки в исходнике: строка ";@ прототип" перед меткой -- функция или переменная для Си;
// "ИМЯ equ ЧИСЛО ;# пояснение" -- константа для Си.
import fs from 'fs';
import os from 'os';
import path from 'path';
import { fileURLToPath } from 'url';
import { convert as sndConvert, render as sndRender } from './snd.mjs';
import { convert as sprConvert } from './spr.mjs';
import { convert as mapConvert } from './map.mjs';
import { convert as tiledConvert } from './tiled.mjs';

const HERE = path.dirname(fileURLToPath(import.meta.url));
export const ROOT = path.join(HERE, '..');
export const SRC = path.join(ROOT, 'src');
export const MODULES = ['plat', 'text', 'snd', 'gfx', 'spr', 'map', 'file', 'rnd', 'prof'];     // порядок подключения
// На диске РК у каждого модуля своя папка /RKE/МОДУЛЬ/: МОДУЛЬ.INC, SC_МОДУЛЬ.INC, МОДУЛЬ.H и его шаблоны.
// У каждого модуля три примера, одинаковые по поведению: ассемблер, Си x80cc (t_*.c), Small C (sc_*.c).
export const TMPL = {
  plat: ['t_rk.asm', 't_game.c', 'sc_game.c', 't_view.asm', 't_view.c', 'sc_view.c'],
  text: ['t_text.asm', 't_text.c', 'sc_text.c'],
  snd: ['demo.mus', 't_snd.asm', 't_snd.c', 'sc_snd.c'],         // demo.mus -> DEMO.INC, demo.h
  gfx: ['t_gfx.asm', 't_gfx.c', 'sc_gfx.c'],
  spr: ['sprites.spr', 't_spr.asm', 't_spr.c', 'sc_spr.c'],
  map: ['world.map', 't_map.asm', 't_map.c', 'sc_map.c'],
  rnd: ['t_rnd.asm', 't_rnd.c', 'sc_rnd.c'],
  prof: ['t_prof.asm', 't_prof.c', 'sc_prof.c'],
  file: [],                                                               // примеры -- карточные игры (cards/src/players.c)
};

// данные текстом рядом с исходником: ноты ФАЙЛ.mus и картинки ФАЙЛ.spr
const DATA = { mus: (f) => sndConvert(f), spr: (f) => sprConvert(f), map: (f) => mapConvert(f),
  tmx: (f) => tiledConvert(f), tmj: (f) => tiledConvert(f) };                   // .tmx, .tmj -- карты Tiled
const dataOf = (f) => DATA[(f.match(/\.(mus|spr|map|tmx|tmj)$/i) || [])[1]?.toLowerCase()];
// каждый ФАЙЛ.mus / ФАЙЛ.spr в папке -> { 'ФАЙЛ.INC': текст } (для ассемблера и Small C: .include ФАЙЛ.INC)
export function musIncs(dir) {
  const out = {};
  for (const f of fs.readdirSync(dir)) if (dataOf(f)) out[UP(f.replace(/\.\w+$/, '.INC'))] = dataOf(f)(path.join(dir, f)).inc;
  return out;
}
export const modOf = (f) => Object.keys(TMPL).find((m) => TMPL[m].includes(path.basename(f).toLowerCase()));
const UP = (s) => s.toUpperCase();

// ------------------------------------------------------------------------------------------ разбор
const BYTE_T = /^(const\s+)?(volatile\s+)?(uint8_t|int8_t|char|signed char|unsigned char|bool|_Bool)$/;
export function parseLib(text) {
  const protos = [], consts = [];
  const lines = text.replace(/\r/g, '').split('\n');
  for (let i = 0; i < lines.length; i++) {
    const ln = lines[i];
    let m = ln.match(/^\s*;@\s*(.+?)\s*$/);
    if (m) {
      const proto = m[1].replace(/;$/, '');
      const f = proto.match(/^(.*?)\b(\w+)\s*\((.*)\)$/);
      if (f) {
        const ret = f[1].trim();
        const args = f[3].trim() === 'void' || !f[3].trim() ? [] : splitArgs(f[3]).map((a) => {
          const am = a.trim().match(/^(.*?)(\w+)$/);
          let type = am ? am[1].trim() : a.trim();
          if (/\(\s*\*/.test(a)) type = 'fnptr';
          return { type, word: type === 'fnptr' || type.includes('*') || !BYTE_T.test(type) };
        });
        protos.push({ kind: 'fn', name: f[2], ret, retByte: BYTE_T.test(ret), args, proto });
      } else {
        const v = proto.match(/^extern\s+(.*?)(\w+)$/);
        if (!v) throw new Error('не понял прототип: ' + proto);
        protos.push({ kind: 'var', name: v[2], type: v[1].trim(), proto });
      }
      continue;
    }
    m = ln.match(/^\s*([A-Za-z_]\w*)\s+equ\s+([^;]+?)\s*;#\s*(.*)$/i);
    if (m) consts.push({ name: m[1], value: m[2], note: m[3] });
  }
  return { protos, consts };
}
function splitArgs(s) {
  const out = []; let depth = 0, cur = '';
  for (const ch of s) {
    if (ch === '(') depth++;
    if (ch === ')') depth--;
    if (ch === ',' && !depth) { out.push(cur); cur = ''; } else cur += ch;
  }
  if (cur.trim()) out.push(cur);
  return out;
}

// регистры аргументов по соглашению x80cc
export function argRegs(args) {
  const pairs = ['HL', 'DE', 'BC']; let aFree = true;
  return args.map((a) => {
    if (a.word) { const p = pairs.shift(); if (!p) return 'STACK'; return p; }
    if (aFree) { aFree = false; return 'A'; }
    const p = pairs.shift(); if (!p) return 'STACK';
    return p[1];                                      // L, E, C
  });
}

// ------------------------------------------------------------------------- 8080 -> Z80 (sjasmplus)
const R8 = { B: 'b', C: 'c', D: 'd', E: 'e', H: 'h', L: 'l', M: '(hl)', A: 'a' };
const RP = { B: 'bc', D: 'de', H: 'hl', SP: 'sp', PSW: 'af' };
const CC = { NZ: 'nz', Z: 'z', NC: 'nc', C: 'c', PO: 'po', PE: 'pe', P: 'p', M: 'm' };
const ALU_R = { ADD: 'add a,', ADC: 'adc a,', SUB: 'sub ', SBB: 'sbc a,', ANA: 'and ', XRA: 'xor ', ORA: 'or ', CMP: 'cp ' };
const ALU_I = { ADI: 'add a,', ACI: 'adc a,', SUI: 'sub ', SBI: 'sbc a,', ANI: 'and ', XRI: 'xor ', ORI: 'or ', CPI: 'cp ' };
const SIMPLE = { XCHG: 'ex de,hl', XTHL: 'ex (sp),hl', SPHL: 'ld sp,hl', PCHL: 'jp (hl)', RLC: 'rlca', RRC: 'rrca',
  RAL: 'rla', RAR: 'rra', CMA: 'cpl', STC: 'scf', CMC: 'ccf', DAA: 'daa', NOP: 'nop', HLT: 'halt', EI: 'ei', DI: 'di', RET: 'ret' };

function z80op(op, a) {
  const U = op.toUpperCase(); const A = a.map((x) => x.trim()); const r = (x) => R8[x.toUpperCase()]; const rp = (x) => RP[x.toUpperCase()];
  const need = (ok) => { if (!ok) throw new Error(`плохие операнды: ${op} ${a.join(',')}`); };
  if (SIMPLE[U]) return SIMPLE[U];
  switch (U) {
    case 'MOV': need(r(A[0]) && r(A[1])); return `ld ${r(A[0])},${r(A[1])}`;
    case 'MVI': need(r(A[0])); return `ld ${r(A[0])},${A[1]}`;
    case 'LXI': need(rp(A[0])); return `ld ${rp(A[0])},${A[1]}`;
    case 'LDA': return `ld a,(${A[0]})`;
    case 'STA': return `ld (${A[0]}),a`;
    case 'LHLD': return `ld hl,(${A[0]})`;
    case 'SHLD': return `ld (${A[0]}),hl`;
    case 'LDAX': need(/^[BD]$/i.test(A[0])); return `ld a,(${rp(A[0])})`;
    case 'STAX': need(/^[BD]$/i.test(A[0])); return `ld (${rp(A[0])}),a`;
    case 'PUSH': case 'POP': need(rp(A[0]) && rp(A[0]) !== 'sp'); return `${U.toLowerCase()} ${rp(A[0])}`;
    case 'INR': need(r(A[0])); return `inc ${r(A[0])}`;
    case 'DCR': need(r(A[0])); return `dec ${r(A[0])}`;
    case 'INX': need(rp(A[0])); return `inc ${rp(A[0])}`;
    case 'DCX': need(rp(A[0])); return `dec ${rp(A[0])}`;
    case 'DAD': need(rp(A[0])); return `add hl,${rp(A[0])}`;
    case 'JMP': return `jp ${A[0]}`;
    case 'CALL': return `call ${A[0]}`;
    case 'RST': return `rst ${Number(A[0]) * 8}`;
    case 'IN': return `in a,(${A[0]})`;
    case 'OUT': return `out (${A[0]}),a`;
  }
  if (ALU_R[U]) { need(r(A[0])); return ALU_R[U] + r(A[0]); }
  if (ALU_I[U]) return ALU_I[U] + A[0];
  let m = U.match(/^J(NZ|Z|NC|C|PO|PE|P|M)$/); if (m) return `jp ${CC[m[1]]},${A[0]}`;
  m = U.match(/^C(NZ|Z|NC|C|PO|PE|P|M)$/); if (m) return `call ${CC[m[1]]},${A[0]}`;
  m = U.match(/^R(NZ|Z|NC|C|PO|PE|P|M)$/); if (m) return `ret ${CC[m[1]]}`;
  return null;
}

// строка -> [код, комментарий] с учётом кавычек
function splitComment(ln) {
  let q = null;
  for (let i = 0; i < ln.length; i++) {
    const ch = ln[i];
    if (q) { if (ch === q) q = null; continue; }
    if (ch === '"' || ch === "'") { q = ch; continue; }
    if (ch === ';') return [ln.slice(0, i), ln.slice(i)];
  }
  return [ln, ''];
}
// нижний регистр вне кавычек; строки "..." -- в КОИ-7
function lowerOutside(s) {
  let out = '', q = null;
  for (const ch of s) {
    if (q) { out += q === '"' ? koiChar(ch) : ch; if (ch === q) q = null; continue; }
    if (ch === '"' || ch === "'") { q = ch; out += ch; continue; }
    out += ch.toLowerCase();
  }
  return out;
}
const KOI7 = 'ЮАБЦДЕФГХИЙКЛМНОПЯРСТУЖВЬЫЗШЭЩЧЪ';
function koiChar(ch) {
  if (!/[Ѐ-ӿ]/.test(ch)) return ch;
  const i = KOI7.indexOf(ch === 'ё' || ch === 'Ё' ? 'Е' : ch.toUpperCase());
  return i < 0 ? '?' : String.fromCharCode(0x60 + i);
}

export function toZ80(text, file = '?') {
  const out = [];
  text.replace(/\r/g, '').split('\n').forEach((ln, i) => {
    const [code, com] = splitComment(ln);
    const comment = com ? ' ' + com : '';
    if (/^\s*\.include\b/i.test(code)) { out.push(';' + ln); return; }
    if (!code.trim()) { out.push(ln); return; }
    try {
      const parts = code.split('\\\\');
      const res = [];
      parts.forEach((p, k) => {
        let s = p.trim();
        let label = '';
        const lm = s.match(/^([A-Za-z_]\w*):\s*(.*)$/);
        if (lm) { label = lm[1].toLowerCase() + ':'; s = lm[2]; }
        const em = s.match(/^([A-Za-z_]\w*)\s+(equ|=)\s+(.+)$/i);
        if (em) { res.push(`${em[1].toLowerCase()} EQU ${lowerOutside(em[3])}`); return; }
        if (!s) { res.push(label); return; }
        const om = s.match(/^(\w+)\s*(.*)$/);
        const op = om[1], rest = om[2];
        const U = op.toUpperCase();
        let z;
        if (['DB', 'DW', 'DS', 'ORG'].includes(U)) z = `${U} ${lowerOutside(rest)}`;
        else if (U === 'END') z = '';
        else {
          const args = rest ? splitArgs(rest) : [];
          z = z80op(op, args.map((x) => lowerOutside(x)));
          if (z === null) throw new Error('неизвестная команда ' + op);
        }
        res.push((label ? label + (k === 0 ? '\t' : ' ') : '\t') + z);
      });
      out.push(res.join('\n') + comment);
    } catch (e) {
      throw new Error(`${file}:${i + 1}: ${e.message}\n  ${ln}`);
    }
  });
  return out.join('\n');
}

// ------------------------------------------------------------------------------- Си: заголовок
export function cHeader(mods) {
  const h = ['/* rke.h -- библиотека RKE для x80cc. Сделано tools/rke.mjs из src/МОДУЛЬ.inc, не править. */',
    '#ifndef RKE_H', '#define RKE_H', '#include <stdint.h>', ''];
  for (const { name, lib } of mods) {
    h.push(`/* ---- ${name.toUpperCase()} (src/${name}.inc) ---- */`);
    for (const c of lib.consts) h.push(`#define ${c.name.padEnd(14)} ${c.value.replace(/^\$/, '0x').padEnd(6)} /* ${c.note} */`);
    for (const p of lib.protos) h.push(p.proto + ';');
    h.push('');
  }
  h.push('#endif', '');
  return h.join('\n');
}
// алиасы _имя для x80cc в конце МОДУЛЬ.asm
function cAliases(lib) {
  return lib.protos.map((p) => `_${p.name} EQU ${p.name.toLowerCase()}`).join('\n');
}

// ---------------------------------------------------------------------------- Small C: переходники
// Small C кладёт аргументы в стек слева направо (последний -- ближе к вершине), результат ждёт в HL.
export function scShims(lib, modName) {
  const L = [`; SC${modName.toUpperCase()}.INC -- переходники Small C к ${modName.toUpperCase()}.INC (сделано tools/rke.mjs)`,
    `; В конце программы на Си:  #asm / .include /RKE/${UP(modName)}/SC${UP(modName)}.INC / #endasm`, ''];
  for (const p of lib.protos) {
    const n = p.name.toLowerCase();
    if (p.kind === 'var') { L.push(`_${n} equ ${n}`); continue; }
    const regs = argRegs(p.args);
    if (regs.includes('STACK')) throw new Error(`${p.name}: аргументов больше, чем регистров`);
    const cnt = p.args.length;
    const off = (i) => 2 + 2 * (cnt - 1 - i);
    if (!cnt && !p.retByte) { L.push(`_${n} equ ${n}`); continue; }
    const body = [];
    const at = (i) => `lxi h,${off(i)} \\\\ dad sp`;
    regs.forEach((r, i) => {
      if (r === 'DE') body.push(`${at(i)} \\\\ mov e,m \\\\ inx h \\\\ mov d,m`);
      if (r === 'BC') body.push(`${at(i)} \\\\ mov c,m \\\\ inx h \\\\ mov b,m`);
      if (r === 'E') body.push(`${at(i)} \\\\ mov e,m`);
      if (r === 'C') body.push(`${at(i)} \\\\ mov c,m`);
    });
    const ia = regs.indexOf('A');
    if (ia >= 0) body.push(`${at(ia)} \\\\ mov a,m`);
    regs.forEach((r, i) => {
      if (r === 'L') body.push(`${at(i)} \\\\ mov l,m \\\\ mvi h,0`);
      if (r === 'HL') body.push(ia >= 0
        ? `${at(i)} \\\\ push d \\\\ mov e,m \\\\ inx h \\\\ mov d,m \\\\ xchg \\\\ pop d`
        : `${at(i)} \\\\ mov a,m \\\\ inx h \\\\ mov h,m \\\\ mov l,a`);
    });
    // push d сдвигает стек, но адрес уже посчитан до него
    if (p.retByte) body.push(`call ${n} \\\\ mov l,a \\\\ mvi h,0 \\\\ ret`);
    else body.push(`jmp ${n}`);
    // ассемблер РК: строка не длиннее 120 знаков -- команды по строкам, сколько влезет (до ~90)
    const parts = body.join(' \\\\ ').split(' \\\\ ');
    let line = `_${n}:`.padEnd(16);
    let first = true;
    for (const p of parts) {
      const add = (first ? '' : ' \\\\ ') + p;
      if (!first && line.length + add.length > 90) { L.push(line); line = '\t\t' + p; }
      else line += add;
      first = false;
    }
    L.push(line);
  }
  L.push('', `\t.include /RKE/${UP(modName)}/${UP(modName)}.INC`, '');
  return L.join('\n');
}
export function scHeader(mods) {
  const h = [`/* ${mods.map((m) => UP(m.name) + '.H').join(', ')} -- RKE для Small C на РК: константы и переменные. Функции -- без объявлений. */`];
  for (const { lib } of mods) {
    for (const c of lib.consts) h.push(`#define ${c.name} ${c.value.replace(/^\$/, '0x')}`);
    for (const p of lib.protos) if (p.kind === 'var')
      h.push(`extern ${/uint16_t|\*/.test(p.type) ? 'int' : 'char'} ${p.name};`);
  }
  return h.join('\n') + '\n';
}

// -------------------------------------------------------------------------- текст для диска РК
// ассемблер: всё прописными (строчная латиница на РК -- это кириллица), кириллица -> КОИ-7, CR LF
export function rkText(text, { upper = true } = {}) {
  let t = text.replace(/\r/g, '').replace(/[—–]/g, '-').replace(/[«»„“”]/g, '"').replace(/…/g, '...')
    .replace(/×/g, 'x').replace(/→/g, '->');
  if (upper) t = t.replace(/[a-z]/g, (c) => c.toUpperCase());
  t = t.replace(/[Ѐ-ӿ]/g, koiChar).replace(/[^\x00-\x7F]/g, '?');
  return Buffer.from(t.replace(/\n/g, '\r\n'), 'latin1');
}

// Короткие имена внутренних меток для диска РК: ассемблер РК держит в ОЗУ и тексты, и таблицу меток, длинные
// rket_nl, rkpf_cpath... съедали место. Внутренняя -- метка или EQU модуля, не rke_* и не константа ";#", и не
// встречается в примерах (tmpl). Одна таблица на все модули: ссылки между модулями сохраняются. Код -- тот же.
export function shortNames(mods) {
  const defs = new Set(), all = new Set();
  const consts = new Set(mods.flatMap((m) => m.lib.consts.map((c) => c.name.toLowerCase())));
  for (const m of mods) for (const l of m.text.replace(/\r/g, '').split('\n')) {
    const [code] = splitComment(l);
    for (const id of code.replace(/"[^"]*"|'[^']*'/g, '').match(IDENT) || []) all.add(id.toLowerCase());
    const d = code.match(/^([A-Za-z_]\w*):/) || code.match(/^([A-Za-z_]\w*)\s+equ\b/i);
    if (d) defs.add(d[1].toLowerCase());
  }
  const tmpl = fs.readdirSync(path.join(ROOT, 'tmpl')).map((f) => fs.readFileSync(path.join(ROOT, 'tmpl', f), 'utf8')).join('\n').toLowerCase();
  const map = new Map();
  let n = 0;
  for (const d of [...defs].sort()) {
    if (d.startsWith('rke_') || consts.has(d) || d.length <= 3 || new RegExp('\\b' + d + '\\b').test(tmpl)) continue;
    let s;
    do s = 'Q' + (n++).toString(36).toUpperCase(); while (all.has(s.toLowerCase()));
    map.set(d, s);
  }
  return map;
}
// без комментариев и лишних пробелов (кавычки учитываются); в начале -- одна строка-заголовок; names -- shortNames
export function stripAsm(text, name, names = null) {
  const body = text.replace(/\r/g, '').split('\n').map((l) => {
    let [code] = splitComment(l);
    if (names) code = code.split(/("[^"]*"|'[^']*')/).map((p, i) => (i & 1 ? p
      : p.replace(/[A-Za-z_]\w*/g, (id) => names.get(id.toLowerCase()) || id))).join('');
    return code.replace(/^\s+(?=\S)/, '\t').replace(/[ \t]+/g, (s, i) => (i === 0 ? '\t' : ' ')).replace(/\s+$/, '')
      .replace(/ \\\\ (?=(?:[^'"]|'[^']*'|"[^"]*")*$)/g, '\\\\');     // "A \\ B" -> "A\\B": ОЗУ ассемблера РК
  }).filter(Boolean);
  return `; ${name.toUpperCase()}.INC -- RKE (описание -- doc, полный текст -- SRC)\n` + body.join('\n') + '\n';
}

// ------------------------------------------------------------------------------ сборка на ПК
// файл ленты РК (.RKR): начало, конец (старшим вперёд), данные, $E6, контрольная сумма
export function rkr(bin, org = 0) {
  const end = org + bin.length - 1;
  let cs = 0;
  for (let i = 0; i < bin.length - 1; i++) cs = (cs + bin[i] + (bin[i] << 8)) & 0xFFFF;
  cs = (cs & 0xFF00) | ((cs + bin[bin.length - 1]) & 0xFF);
  return Buffer.concat([Buffer.from([org >> 8, org & 255, end >> 8, end & 255]), bin,
    Buffer.from([0, 0, 0xE6, cs >> 8, cs & 255])]);
}

// ---------------------------------------------------------------------------------------- gen
export function loadMods() {
  return MODULES.map((name) => {
    const text = fs.readFileSync(path.join(SRC, name + '.inc'), 'utf8');
    return { name, text, lib: parseLib(text) };
  });
}
export function gen() {
  const mods = loadMods();
  const ox = path.join(ROOT, 'out', 'x80cc'), ok = path.join(ROOT, 'out', 'RKE');
  fs.mkdirSync(ox, { recursive: true });
  fs.mkdirSync(ok, { recursive: true });
  const names = shortNames(mods);
  for (const m of mods) {
    const head = `; ${m.name}.asm -- src/${m.name}.inc для x80cc (sjasmplus). Сделано tools/rke.mjs, не править.\n`;
    // строки db уже в КОИ-7 (ASCII), кириллица осталась только в комментариях -- файл в UTF-8
    fs.writeFileSync(path.join(ox, m.name + '.asm'), head + toZ80(m.text, m.name + '.inc') + '\n\n' + cAliases(m.lib) + '\n');
    // на диск РК, в папку модуля -- без комментариев: ассемблер РК держит все тексты в ОЗУ (около 17 КБ)
    const md = path.join(ok, UP(m.name));
    fs.mkdirSync(md, { recursive: true });
    fs.writeFileSync(path.join(md, UP(m.name) + '.INC'), rkText(stripAsm(m.text, m.name, names)));
    fs.writeFileSync(path.join(md, 'SC' + UP(m.name) + '.INC'), rkText(scShims(m.lib, m.name)));
    fs.writeFileSync(path.join(md, UP(m.name) + '.H'), rkText(scHeader([m]), { upper: false }));
    for (const f of TMPL[m.name] || []) {
      const t = fs.readFileSync(path.join(ROOT, 'tmpl', f), 'utf8');
      if (dataOf(f)) {
        const c = dataOf(f)(path.join(ROOT, 'tmpl', f));
        fs.writeFileSync(path.join(md, UP(f).replace(/\.\w+$/, '.INC')), rkText(c.inc));
        fs.writeFileSync(path.join(ox, f.replace(/\.\w+$/, '.h')), c.h);
      } else if (/\.(asm|inc)$/i.test(f)) fs.writeFileSync(path.join(md, UP(f)), rkText(t));
      else if (/^sc_.*\.c$/i.test(f)) fs.writeFileSync(path.join(md, UP(f)), rkText(t, { upper: false }));
    }
  }
  fs.writeFileSync(path.join(ox, 'rke.h'), cHeader(mods));
  // описание папок -- текстом РК (КОИ-7, CR LF), читать в шелле Ф3
  fs.writeFileSync(path.join(ok, 'README.TXT'), rkText(fs.readFileSync(path.join(SRC, 'readme_rk.txt'), 'utf8')));
  return { mods, ox, ok };
}

// ------------------------------------------------------------------------------- Си x80cc
// модули, имена которых встречаются в тексте (PLAT -- всегда)
export function usedMods(mods, text) {
  // модули по именам в тексте программы, и дальше -- те, на чьи имена ссылаются уже взятые (PROF -> FILE)
  const has = (m, t) => [...m.lib.protos, ...m.lib.consts].some((p) => new RegExp('\\b' + p.name + '\\b').test(t));
  const used = new Set(mods.filter((m) => m.name === 'plat' || has(m, text)));
  for (let grew = true; grew;) {
    grew = false;
    const src = [...used].map((m) => fs.readFileSync(path.join(SRC, m.name + '.inc'), 'utf8')).join('\n')
      .replace(/;.*$/gm, '');                                   // без комментариев
    for (const m of mods) if (!used.has(m) && has(m, src)) { used.add(m); grew = true; }
  }
  return mods.filter((m) => used.has(m));
}
// ---------------------------------------------------------------- только нужные процедуры (x80cc)
// Модуль режется на куски по строкам ";@" (процедура или переменная; до первой -- шапка, она остаётся всегда).
// Корни -- имена rke_*, встреченные в тексте программы; дальше -- по ссылкам на метки внутри оставшихся кусков.
// Кусок, который не кончается переходом (ret, jmp, pchl, данные), «проваливается» в следующий -- тот тоже остаётся.
const IDENT = /[A-Za-z_]\w*/g;
function codeParts(ln) {
  const [code] = splitComment(ln);
  return code.replace(/"[^"]*"|'[^']*'/g, '""').split('\\\\').map((p) => p.trim()).filter(Boolean);
}
export function shake(mods, progText) {
  const blocks = [];
  for (const m of mods) {
    const lines = m.text.replace(/\r/g, '').split('\n');
    let cur = { mod: m.name, lines: [], head: true };
    blocks.push(cur);
    for (const ln of lines) {
      if (/^;@/.test(ln)) { cur = { mod: m.name, lines: [], head: false }; blocks.push(cur); }
      cur.lines.push(ln);
    }
  }
  const owner = new Map();
  blocks.forEach((b, i) => {
    b.defs = []; b.refs = new Set(); b.last = '';
    for (const ln of b.lines) for (const p of codeParts(ln)) {
      let s = p;
      const lm = s.match(/^([A-Za-z_]\w*):\s*(.*)$/);
      if (lm) { b.defs.push(lm[1].toLowerCase()); s = lm[2]; }
      const em = s.match(/^([A-Za-z_]\w*)\s+(equ|=)\s+(.*)$/i);
      if (em) { b.defs.push(em[1].toLowerCase()); s = em[3]; }
      for (const id of s.match(IDENT) || []) b.refs.add(id.toLowerCase());
      if (s) b.last = s.split(/\s+/)[0].toUpperCase();
    }
    for (const d of b.defs) owner.set(d, i);
  });
  const keep = new Set(), todo = [];
  const want = (i) => { if (i !== undefined && !keep.has(i)) { keep.add(i); todo.push(i); } };
  blocks.forEach((b, i) => { if (b.head) want(i); });
  for (const id of progText.match(IDENT) || []) want(owner.get(id.toLowerCase()));
  while (todo.length) {
    const i = todo.pop(), b = blocks[i];
    for (const r of b.refs) want(owner.get(r));
    const next = blocks[i + 1];
    const ends = ['RET', 'JMP', 'PCHL', 'DB', 'DW', 'DS', 'END', ''].includes(b.last);
    if (!ends && next && next.mod === b.mod) want(i + 1);
  }
  const res = {};
  let all = 0, kept = 0;
  for (const m of mods) {
    const bs = blocks.map((b, i) => [b, i]).filter(([b]) => b.mod === m.name);
    const text = bs.map(([b, i]) => (keep.has(i) ? b.lines.join('\n') : b.lines.map((l) => ';-- ' + l).join('\n'))).join('\n');
    all += bs.length; kept += bs.filter(([, i]) => keep.has(i)).length;
    const keptNames = new Set(bs.filter(([, i]) => keep.has(i)).flatMap(([b]) => b.defs));
    const aliases = m.lib.protos.filter((p) => keptNames.has(p.name.toLowerCase())).map((p) => `_${p.name} EQU ${p.name.toLowerCase()}`).join('\n');
    res[m.name] = `; ${m.name}.asm -- src/${m.name}.inc для x80cc, только нужные процедуры (rke.mjs shake)\n` + toZ80(text, m.name + '.inc') + '\n\n' + aliases + '\n';
  }
  return { res, all, kept };
}

// opts.mon -- для Монитора (штатная библиотека x80cc), иначе для PeaceDOS (x80/build.mjs)
// opts.shake (по умолчанию да) -- только нужные процедуры библиотеки
// Модули библиотеки для программы на Си: srcs -- исходники (и их свои #include "..."). Ответ: { asm -- файлы .asm
// для x80cc (только нужные процедуры, если shake), ox -- папка rke.h }. Для своих сборок (оверлеи Dazzle).
export function libFor(srcs, { shake: doShake = true, tag = '' } = {}) {
  const { mods, ox } = gen();
  // ноты и картинки рядом с исходником: ФАЙЛ.mus, ФАЙЛ.spr -> out/x80cc/ФАЙЛ.h (#include "ФАЙЛ.h")
  for (const dir of new Set(srcs.map((s) => path.dirname(s))))
    for (const f of fs.readdirSync(dir)) if (dataOf(f))
      fs.writeFileSync(path.join(ox, f.replace(/\.\w+$/, '.h').toLowerCase()), dataOf(f)(path.join(dir, f)).h);
  // текст программы -- исходники и их свои заголовки (#include "..." рядом), чтобы видеть rke_* в макросах
  const seen = new Set(), parts = [];
  const add = (f) => {
    const k = path.resolve(f).toLowerCase();
    if (seen.has(k) || !fs.existsSync(f)) return;
    seen.add(k);
    const t = fs.readFileSync(f, 'utf8');
    parts.push(t);
    for (const m of t.matchAll(/^\s*#\s*include\s+"([^"]+)"/gm)) add(path.join(path.dirname(f), m[1]));
  };
  srcs.forEach(add);
  const text = parts.join('\n');
  let asm = usedMods(mods, text).map((m) => path.join(ox, m.name + '.asm'));
  if (doShake) {
    const { res } = shake(usedMods(mods, text), text);
    const dir = path.join(os.tmpdir(), 'rke_shake_' + process.pid + tag);
    fs.mkdirSync(dir, { recursive: true });
    asm = Object.entries(res).map(([n, t]) => { const f = path.join(dir, n + '.asm'); fs.writeFileSync(f, t); return f; });
  }
  return { asm, ox };
}
if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  const [cmd, ...rest] = process.argv.slice(2);
  const oi = rest.indexOf('-o');
  const outArg = oi >= 0 ? rest[oi + 1] : undefined;
  const files = rest.filter((a, i) => !a.startsWith('-') && rest[i - 1] !== '-o');
  try {
    if (cmd === 'gen') {
      const { mods, ox, ok } = gen();
      for (const m of mods) console.log(`${m.name}: ${m.lib.protos.length} имён, ${m.lib.consts.length} констант`);
      console.log('-> ' + ox + '\n-> ' + ok);
    } else if (cmd === 'snd') {
      const src = files[0];
      const c = sndConvert(src);
      const base = src.replace(/\.mus$/i, '');
      fs.writeFileSync(base + '.INC', c.inc);
      fs.writeFileSync(base + '.h', c.h);
      for (const it of c.items) {
        const info = it.kind === 'song' ? `${it.half.length} нот, ${it.events.length} событий, ${(it.frames / 50).toFixed(1)} с${it.loop !== null ? ', по кругу' : ''}`
          : `${it.segs.length} кусков`;
        console.log(`${it.kind} ${it.name}: ${info}`);
        if (rest.includes('--wav')) fs.writeFileSync(path.join(path.dirname(src), it.name + '.wav'), sndRender(it, 22050, 2));
      }
      console.log(`-> ${path.basename(base)}.INC, ${path.basename(base)}.h` + (rest.includes('--wav') ? ', ИМЯ.wav' : ''));
    } else if (cmd === 'spr') {
      const src = files[0];
      const c = sprConvert(src);
      const base = src.replace(/\.spr$/i, '');
      fs.writeFileSync(base + '.INC', c.inc);
      fs.writeFileSync(base + '.h', c.h);
      for (const it of c.items) console.log(`${it.name}: ${it.w}x${it.h} клеток, ${it.bytes.length} байт`);
      console.log(`-> ${path.basename(base)}.INC, ${path.basename(base)}.h`);
    } else if (cmd === 'map') {
      const src = files[0];
      const c = mapConvert(src);
      const base = src.replace(/\.map$/i, '');
      fs.writeFileSync(base + '.INC', c.inc);
      fs.writeFileSync(base + '.h', c.h);
      for (const it of c.items) console.log(`${it.name}: ${it.w}x${it.h} клеток по ${it.tw}x${it.th} знака, ${it.ntiles} тайлов`);
      console.log(`-> ${path.basename(base)}.INC, ${path.basename(base)}.h`);
    } else if (cmd === 'tiled') {
      const src = files[0];
      const c = tiledConvert(src);
      const base = src.replace(/\.\w+$/, '');
      fs.writeFileSync(base + '.INC', c.inc);
      fs.writeFileSync(base + '.h', c.h);
      const it = c.items[0];
      console.log(`${it.name}: ${it.w}x${it.h} клеток по ${it.tw}x${it.th} знака, ${it.ntiles} тайлов, ${it.mode === 'own' ? 'цвет' : 'без цвета'}, ` +
        `объектов ${it.objs.length}, анимаций ${it.anims.length}`);
      console.log(`-> ${path.basename(base)}.INC, ${path.basename(base)}.h`);
    } else {
      console.log(`node tools/rke.mjs gen                         библиотека -> out/x80cc, out/RKE
node tools/rke.mjs snd ФАЙЛ.mus [--wav]            ноты -> ФАЙЛ.INC, ФАЙЛ.h (+ ИМЯ.wav)
node tools/rke.mjs spr ФАЙЛ.spr                    картинки спрайтов -> ФАЙЛ.INC, ФАЙЛ.h
node tools/rke.mjs map ФАЙЛ.map                    карта и тайлы -> ФАЙЛ.INC, ФАЙЛ.h
node tools/rke.mjs tiled ФАЙЛ.tmx|.tmj             карта Tiled -> ФАЙЛ.INC, ФАЙЛ.h`);
    }
  } catch (e) { console.error(e.message); process.exit(1); }
}
