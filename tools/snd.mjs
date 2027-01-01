// snd.mjs -- текст нот (ФАЙЛ.mus) -> данные модуля SND: мелодии для rke_play, эффекты для rke_sfx.
//
//   node tools/rke.mjs snd ФАЙЛ.mus [--wav]   -> ФАЙЛ.INC (ассемблер и Small C), ФАЙЛ.h (x80cc),
//                                                 с --wav -- ИМЯ.wav на каждую мелодию и эффект
//
// Формат (регистр букв не важен, ; -- комментарий до конца строки):
//   song ИМЯ        начало мелодии (имя -- латиница, цифры, _); до следующего song/sfx или конца файла
//     t120          темп: четвертей в минуту (по умолчанию 120), можно дробный: t187.5
//     {c e}8        два голоса по очереди через кадр (арпеджио, как музыка BD на РК); внутри -- ноты и o > <
//     l8            длительность по умолчанию: 1 2 4 8 16 32 64, можно с точкой (l4.)
//     o4            октава 0..8 (по умолчанию 4: a = 440 Гц); > -- выше, < -- ниже
//     c d e f g a b нота; потом # или + -- диез, - -- бемоль; потом длительность и точки: c#8. e16
//     r             пауза (тоже с длительностью)
//     &             лига: c4&c16 -- одна нота без разрыва
//     q7            нота звучит 7/8 длительности, остальное -- тишина (по умолчанию q8 -- целиком)
//     [ ... ]3      повторить 3 раза (можно вложенно)
//     |             петля: после конца мелодия идёт отсюда снова (нет | -- кончается)
//   sfx ИМЯ КУСОК, КУСОК ...   эффект; кусок -- "F1-F2 МС" (тон скользит от F1 до F2 Гц за МС мс),
//                               "F МС" (ровный тон) или "~ МС" (шум)
//
// Мелодия: один голос (или два через кадр в { }), до 32 разных нот, от 30 Гц до 4 кГц. Время -- кадрами 50 Гц.
// Одинаковые ноты подряд без разрыва сливаются в одно событие.
import fs from 'fs';
import path from 'path';

export const CLOCK = 1777777;                 // такты процессора РК в секунду
export const FRAME = 35540;                   // тактов в кадре ВГ75 (50 Гц)
export const SFX_FIX = 170, SFX_STEP = 15;    // полуволна rke_sfx: 170 + 15 * шаги
export const MUS_FIX = 203, MUS_STEP = 24;    // полуволна rke_mus: 203 + 24 * шаги

const SEMI = { c: 0, d: 2, e: 4, f: 5, g: 7, a: 9, b: 11 };
export const noteHz = (oct, semi) => 440 * 2 ** ((12 * (oct + 1) + semi - 69) / 12);

// [ ... ]n -> повторы
function expand(s) {
  let prev;
  do {
    prev = s;
    s = s.replace(/\[([^\[\]]*)\]\s*(\d*)/g, (_, body, n) => body.repeat(n === '' ? 2 : Number(n)) + ' ');
  } while (s !== prev);
  if (/[\[\]]/.test(s)) throw new Error('непарные [ ]');
  return s;
}

export function parseSong(name, body) {
  const s = expand(body.toLowerCase());
  let i = 0, tempo = 120, deflen = 4, defdots = 0, oct = 4, q = 8, pos = 0, loopPos = null;
  const items = [];                             // { semi: абсолютный номер или null (пауза), start, sound, end }
  const num = () => { const m = s.slice(i).match(/^\d+/); if (!m) return null; i += m[0].length; return Number(m[0]); };
  const dots = () => { let d = 0; while (s[i] === '.') { d++; i++; } return d; };
  const frames = (len, d) => (FRAME_W(tempo) / len) * (2 - 1 / 2 ** d);
  const FRAME_W = (t) => 4 * 50 * 60 / t;      // кадров на целую ноту
  const err = (msg) => { throw new Error(`song ${name}: ${msg} (позиция ${i}: "${s.slice(i, i + 12)}")`); };
  // нота или пауза с длительностью
  const one = () => {
    const ch = s[i++];
    let semi = null;
    if (ch !== 'r') {
      semi = SEMI[ch] + 12 * oct;
      while (s[i] === '#' || s[i] === '+' || s[i] === '-') semi += s[i++] === '-' ? -1 : 1;
    }
    let len = num(), d;
    if (len === null) { len = deflen; d = dots() || defdots; } else d = dots();
    if (![1, 2, 4, 8, 16, 32, 64].includes(len)) err('длительность ' + len);
    return { semi, dur: frames(len, d) };
  };
  while (i < s.length) {
    const ch = s[i];
    if (/\s/.test(ch)) { i++; continue; }
    if (ch === 't') {
      i++;
      const m = s.slice(i).match(/^\d+(\.\d+)?/);
      if (!m || !+m[0]) err('темп');
      i += m[0].length; tempo = +m[0];
      continue;
    }
    if (ch === '{') {                            // два голоса через кадр: {c e}8, внутри можно o > <
      i++;
      const two = [];
      while (s[i] !== '}') {
        if (i >= s.length) err('нет }');
        const c = s[i];
        if (/\s/.test(c)) { i++; continue; }
        if (c === 'o') { i++; oct = num(); if (oct === null || oct > 8) err('октава'); continue; }
        if (c === '>') { i++; oct++; continue; }
        if (c === '<') { i++; oct--; continue; }
        if (!(c in SEMI)) err('в { } -- только ноты и o > <');
        i++;
        let semi = SEMI[c] + 12 * oct;
        while (s[i] === '#' || s[i] === '+' || s[i] === '-') semi += s[i++] === '-' ? -1 : 1;
        two.push(semi);
      }
      i++;
      if (two.length < 1 || two.length > 2) err('в { } -- одна или две ноты');
      let len = num(), d;
      if (len === null) { len = deflen; d = dots() || defdots; } else d = dots();
      if (![1, 2, 4, 8, 16, 32, 64].includes(len)) err('длительность ' + len);
      const dur = frames(len, d);
      items.push({ semi: two[0], semi2: two[1] ?? two[0], start: pos, sound: dur * q / 8, end: pos + dur });
      pos += dur;
      continue;
    }
    if (ch === 'l') { i++; deflen = num(); defdots = dots(); if (![1, 2, 4, 8, 16, 32, 64].includes(deflen)) err('l'); continue; }
    if (ch === 'o') { i++; oct = num(); if (oct === null || oct > 8) err('октава'); continue; }
    if (ch === 'q') { i++; q = num(); if (!q || q > 8) err('q 1..8'); continue; }
    if (ch === '>') { i++; oct++; continue; }
    if (ch === '<') { i++; oct--; continue; }
    if (ch === '|') { i++; if (loopPos !== null) err('вторая |'); loopPos = pos; continue; }
    if (ch in SEMI || ch === 'r') {
      const n = one();
      while (s[i] === '&') {
        i++;
        while (/\s/.test(s[i])) i++;
        if (!(s[i] in SEMI) && s[i] !== 'r') err('после & нужна нота');
        n.dur += one().dur;
      }
      const sound = n.semi === null ? 0 : n.dur * q / 8;
      items.push({ semi: n.semi, semi2: n.semi, start: pos, sound, end: pos + n.dur });
      pos += n.dur;
      continue;
    }
    err('непонятный знак');
  }
  // события {нота, кадров}: границы -- по округлённому общему времени, чтобы темп не плыл
  const R = Math.round;
  const raw = [];                               // {semi, n} и {mark} -- место петли
  for (const it of items) {
    if (loopPos !== null && !raw.some((e) => e.mark) && it.start >= loopPos - 1e-9) raw.push({ mark: true });
    if (it.semi !== null) raw.push({ semi: it.semi, semi2: it.semi2, n: R(it.start + it.sound) - R(it.start) });
    raw.push({ semi: null, semi2: null, n: R(it.end) - R(it.start + it.sound) });
  }
  // нулевые -- выбросить; одинаковые подряд (паузы, ноты без разрыва) -- слить, не через петлю;
  // больше 255 кадров -- разбить
  const out = [];
  let loopOut = null;
  for (const e of raw) {
    if (e.mark) { loopOut = out.length; continue; }
    let n = e.n;
    if (!n) continue;
    const last = out[out.length - 1];
    if (last && last.semi === e.semi && last.semi2 === e.semi2 && loopOut !== out.length) {
      const add = Math.min(n, 255 - last.n);
      last.n += add; n -= add;
    }
    for (; n > 0; n -= 255) out.push({ semi: e.semi, semi2: e.semi2, n: Math.min(n, 255) });
  }
  // таблица нот: полуволна в тактах
  const semis = [];
  for (const e of out) for (const sm of [e.semi, e.semi2]) if (sm !== null && !semis.includes(sm)) semis.push(sm);
  if (semis.length > 32) throw new Error(`song ${name}: разных нот ${semis.length}, можно до 32`);
  const half = semis.map((sm) => {
    const hz = noteHz(Math.floor(sm / 12), ((sm % 12) + 12) % 12);
    const T = Math.round(CLOCK / (2 * hz));
    if (T > 30000 || T < MUS_FIX + MUS_STEP) throw new Error(`song ${name}: нота ${hz.toFixed(1)} Гц вне 30 Гц .. 4 кГц`);
    return T;
  });
  // событие [нота, кадров] или [нота, кадров, нота 2] -- два голоса через кадр
  const events = out.map((e) => e.semi === null ? [0, e.n]
    : e.semi2 === e.semi ? [semis.indexOf(e.semi) + 1, e.n] : [semis.indexOf(e.semi) + 1, e.n, semis.indexOf(e.semi2) + 1]);
  if ((loopPos !== null && loopOut === null) || (loopOut !== null && loopOut >= events.length))
    throw new Error(`song ${name}: после | нет нот`);
  return { kind: 'song', name, half, events, loop: loopOut, frames: events.reduce((a, e) => a + e[1], 0) };
}

// байты мелодии (как ждёт rke_play): нот, полуволны (слова), события {нота, кадров} или
// {$40 + нота, нота 2, кадров} (два голоса через кадр), в конце $FE смещение (петля) | $FF
export function songBytes(sg) {
  const b = [sg.half.length];
  for (const T of sg.half) b.push(T & 255, T >> 8);
  const ev0 = b.length;
  let loopOff = null;
  sg.events.forEach(([n, f, n2], k) => {
    if (k === sg.loop) loopOff = b.length - ev0;
    if (n2) b.push(0x40 | n, n2, f); else b.push(n, f);
  });
  if (sg.loop === null) b.push(0xFF);
  else b.push(0xFE, loopOff & 255, loopOff >> 8);
  return b;
}
// нота кадра k (с 0) события [n, f, n2]: как rke_mus -- осталось нечётно -- нота 1, чётно -- нота 2
export const frameNote = ([n, f, n2], k) => (n2 && ((f - 1 - k) & 1) === 0 ? n2 : n);

export const sfxSteps = (hz) => Math.max(1, Math.min(255, Math.round((CLOCK / (2 * hz) - SFX_FIX) / SFX_STEP)));
const sfxHalf = (st) => SFX_FIX + SFX_STEP * st;

export function parseSfx(name, body) {
  const segs = [];
  for (const part of body.split(',').map((x) => x.trim()).filter(Boolean)) {
    let m = part.match(/^~\s+(\d+(?:\.\d+)?)$/);
    if (m) {                                       // шум: шаги прыгают по всем 256 значениям
      const ms = Number(m[1]);
      let n = Math.round(ms * CLOCK / 1000 / sfxHalf(128));
      for (; n > 0; n -= 255) segs.push([1, 97 * 256, Math.min(n, 255)]);
      continue;
    }
    m = part.match(/^(\d+(?:\.\d+)?)(?:\s*-\s*(\d+(?:\.\d+)?))?\s+(\d+(?:\.\d+)?)$/);
    if (!m) throw new Error(`sfx ${name}: не понял кусок "${part}"`);
    const s1 = sfxSteps(Number(m[1])), s2 = m[2] ? sfxSteps(Number(m[2])) : s1, ms = Number(m[3]);
    const total = Math.max(1, Math.round(ms * CLOCK / 1000 / ((sfxHalf(s1) + sfxHalf(s2)) / 2)));
    // прибавка 8.8: за n полуволн шаги проходят от s1 до s2 (куски по 255 полуволн)
    const d = Math.max(-32767, Math.min(32767, Math.round((s2 - s1) / total * 256)));
    let st = s1 * 256, left = total;
    while (left > 0) {
      const n = Math.min(left, 255);
      segs.push([Math.round(st / 256), d, n]);
      st += d * n;
      left -= n;
    }
  }
  if (!segs.length) throw new Error(`sfx ${name}: пусто`);
  return { kind: 'sfx', name, segs };
}
// кусок: шаги, прибавка 8.8 (доля, целое), полуволн
export const sfxBytes = (fx) => [...fx.segs.flatMap(([s, d, n]) => [s & 255, d & 255, (d >> 8) & 255, n]), 0];

export function parseMus(text) {
  const items = [];
  let cur = null;
  const flush = () => { if (cur) items.push(cur.kind === 'song' ? parseSong(cur.name, cur.body) : parseSfx(cur.name, cur.body)); cur = null; };
  for (const raw of text.replace(/\r/g, '').split('\n')) {
    const ln = raw.replace(/;.*$/, '');
    const m = ln.match(/^\s*(song|sfx)\s+([A-Za-z_]\w*)\s*(.*)$/i);
    if (m) {
      flush();
      cur = { kind: m[1].toLowerCase(), name: m[2].toLowerCase(), body: m[3] + ' ' };
      continue;
    }
    if (ln.trim()) {
      if (!cur) throw new Error('до первого song/sfx: ' + ln.trim());
      cur.body += (cur.kind === 'sfx' && /\S/.test(cur.body) && !/,\s*$/.test(cur.body.trim()) ? ', ' : ' ') + ln;
    }
  }
  flush();
  const names = items.map((x) => x.name);
  const dup = names.find((n, k) => names.indexOf(n) !== k);
  if (dup) throw new Error('имя дважды: ' + dup);
  return items;
}

const bytesOf = (it) => (it.kind === 'song' ? songBytes(it) : sfxBytes(it));

// ассемблер (РК и ПК) и Small C: метка ИМЯ и _ИМЯ (так её видит Си)
export function toInc(items, src) {
  const L = [`; ${src} -> rke.mjs snd (не править: правится ${src})`];
  for (const it of items) {
    const b = bytesOf(it);
    L.push(`; ${it.kind} ${it.name}: ${b.length} байт` + (it.kind === 'song' ? `, ${it.frames} кадров${it.loop !== null ? ', по кругу' : ''}` : ''));
    for (let k = 0; k < b.length; k += 16) L.push((k ? '' : it.name + ':').padEnd(16) + 'db ' + b.slice(k, k + 16).join(','));
    L.push(`_${it.name}`.padEnd(16) + 'equ ' + it.name);
  }
  return L.join('\n') + '\n';
}
// x80cc
export function toH(items, src) {
  const L = [`/* ${src} -> rke.mjs snd (не править: правится ${src}) */`, '#include <stdint.h>'];
  for (const it of items) {
    const b = bytesOf(it);
    L.push(`static const uint8_t ${it.name}[${b.length}] = {`);
    for (let k = 0; k < b.length; k += 16) L.push('    ' + b.slice(k, k + 16).join(', ') + ',');
    L.push('};');
  }
  return L.join('\n') + '\n';
}

// WAV для прослушивания: как звучит на РК без ПДП (такты -> время), 22 050 Гц, 8 бит
export function render(it, rate = 22050, loops = 1) {
  const edges = [];                                 // [такт, уровень]
  let t = 0;
  if (it.kind === 'sfx') {
    let lvl = 0;
    for (const [s0, d, n] of it.segs) {                // как rke_sfx: шаги (целое) и доля 0x80 в начале куска
      let acc = ((s0 & 255) << 8) | 0x80;
      for (let k = 0; k < n; k++) { lvl ^= 1; edges.push([t, lvl]); t += sfxHalf((acc >> 8) || 256); acc = (acc + (d & 0xFFFF)) & 0xFFFF; }
    }
    edges.push([t, 0]);
  } else {
    const ev = it.events;
    const order = [...ev];
    for (let l = 1; l < loops && it.loop !== null; l++) order.push(...ev.slice(it.loop));
    for (const e of order) {
      for (let k = 0; k < e[1]; k++) {
        const end = t + FRAME, n = frameNote(e, k);
        if (n) { const T = it.half[n - 1]; let lvl = 0; for (let x = t; x < end; x += T) { lvl ^= 1; edges.push([x, lvl]); } }
        edges.push([end, 0]);
        t = end;
      }
    }
  }
  const len = Math.ceil(t / CLOCK * rate) + 1;
  const pcm = Buffer.alloc(len, 128);
  for (let k = 0; k < edges.length; k++) {
    const a = Math.floor(edges[k][0] / CLOCK * rate), b = k + 1 < edges.length ? Math.floor(edges[k + 1][0] / CLOCK * rate) : len;
    pcm.fill(edges[k][1] ? 128 + 60 : 128 - 60, a, b);
  }
  const h = Buffer.alloc(44);
  h.write('RIFF', 0); h.writeUInt32LE(36 + len, 4); h.write('WAVE', 8); h.write('fmt ', 12);
  h.writeUInt32LE(16, 16); h.writeUInt16LE(1, 20); h.writeUInt16LE(1, 22); h.writeUInt32LE(rate, 24);
  h.writeUInt32LE(rate, 28); h.writeUInt16LE(1, 32); h.writeUInt16LE(8, 34); h.write('data', 36); h.writeUInt32LE(len, 40);
  return Buffer.concat([h, pcm]);
}

// ФАЙЛ.mus -> { inc, h, items }
export function convert(file) {
  const items = parseMus(fs.readFileSync(file, 'utf8'));
  const src = path.basename(file);
  return { items, inc: toInc(items, src), h: toH(items, src) };
}
