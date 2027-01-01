// map.mjs -- карта и тайлы текстом (ФАЙЛ.map) -> данные модуля MAP (rke_mmap).
//
//   node tools/rke.mjs map ФАЙЛ.map      -> ФАЙЛ.INC (ассемблер и Small C) и ФАЙЛ.h (x80cc) рядом
//   asm, cc, sc и disk переводят .map рядом с исходником сами (как .spr и .mus).
//
// Формат:
//   = имя TWxTH [rom|own]      начало: имя карты, клетка TW x TH знаков (1..8; 2x2 -- 4x4 точки, 6x4 -- 12x8), шрифт:
//                              rom -- мозаика шрифта ПЗУ (по умолчанию), own -- свой шрифт (код = группа << 4 | узор)
//   tile З [группа]            тайл с обозначением З (один знак; пробел -- tile ' '), дальше картинка: 2*TH строк по 2*TW точек
//   ####                         (# -- точка горит, . или пробел -- нет); группа -- цвет для own (0..7)
//   tile З codes К1 К2 ...     или коды знаков прямо (TW*TH чисел: 65, $41, 'A')
//   map                        дальше -- карта: строка -- ряд клеток, знак -- обозначение тайла;
//   #..~~..#                     короче самой длинной строки -- тайлом 0 (первым)
// Строки с ";" в начале -- комментарии. Номер тайла -- порядок в файле (первый -- 0).
// Выход: ИМЯ -- карта (W, H, TW, TH, клетки; в ОЗУ: rke_mset её меняет), ИМЯ_T -- тайлы (коды знаков).
import fs from 'fs';
import path from 'path';
import { fileURLToPath } from 'url';

const LIT = '#XO*';
// узор клетки 2x2 -> код знака: шрифт ПЗУ (мозаика $00-$07, $10-$17) или свой (группа << 4 | узор)
export const romCode = (p) => (p & 3) | (p & 4 ? 0x10 : 0) | (p & 8 ? 4 : 0);

export function parse(text, file = '?') {
  const lines = text.replace(/\r/g, '').split('\n');
  const maps = [];
  let cur = null, tile = null, mode = null;
  const err = (i, s) => { throw new Error(`${file}:${i + 1}: ${s}`); };
  const num = (s, i) => {
    let m;
    if ((m = s.match(/^'(.)'$/))) return m[1].charCodeAt(0);
    if ((m = s.match(/^\$([0-9a-f]+)$/i))) return parseInt(m[1], 16);
    if (/^\d+$/.test(s)) return +s;
    return err(i, `не число: ${s}`);
  };
  const endTile = (i) => {
    if (!tile || tile.codes) return;
    const { tw, th } = cur, rows = tile.rows;
    while (rows.length && !rows[rows.length - 1].trim()) rows.pop();        // пустые строки после картинки
    if (rows.length > 2 * th) err(i, `у тайла "${tile.sym}" ${rows.length} строк, а надо ${2 * th}`);
    tile.codes = [];
    for (let cy = 0; cy < th; cy++) for (let cx = 0; cx < tw; cx++) {
      let p = 0;
      [[0, 0, 1], [1, 0, 2], [0, 1, 4], [1, 1, 8]].forEach(([dx, dy, bit]) => {
        const ch = (rows[2 * cy + dy] || '')[2 * cx + dx] || ' ';
        if (LIT.includes(ch.toUpperCase())) p |= bit;
      });
      tile.codes.push(cur.font === 'own' ? (tile.group << 4) | p : romCode(p));
    }
  };
  lines.forEach((ln, i) => {
    if (/^\s*;/.test(ln)) return;
    let m;
    if ((m = ln.match(/^=\s*([A-Za-z_]\w*)\s+(\d)x(\d)\s*(rom|own)?\s*$/))) {
      endTile(i);
      const tw = +m[2], th = +m[3];
      if (tw < 1 || tw > 8 || th < 1 || th > 8) err(i, 'клетка: от 1 до 8 знаков по каждой оси');
      cur = { name: m[1], tw, th, font: m[4] || 'rom', tiles: [], rows: [] };
      maps.push(cur); tile = null; mode = 'tiles';
      return;
    }
    if (!cur) { if (ln.trim()) err(i, 'сначала "= имя TWxTH"'); return; }
    if ((m = ln.match(/^tile\s+'(.)'\s*(.*)$/) || ln.match(/^tile\s+(\S)\s*(.*)$/))) {
      endTile(i);
      if (cur.tiles.some((t) => t.sym === m[1])) err(i, `тайл "${m[1]}" уже есть`);
      tile = { sym: m[1], group: 0, rows: [] };
      const rest = m[2].trim();
      if ((m = rest.match(/^codes\s+(.+)$/))) {
        tile.codes = m[1].trim().split(/[\s,]+/).map((s) => num(s, i));
        if (tile.codes.length !== cur.tw * cur.th) err(i, `кодов ${tile.codes.length}, а надо ${cur.tw * cur.th}`);
      } else if (rest) {
        tile.group = num(rest, i);
        if (tile.group > 7) err(i, 'группа 0..7');
      }
      cur.tiles.push(tile); mode = 'tile';
      return;
    }
    if (/^map\s*$/.test(ln)) { endTile(i); tile = null; mode = 'map'; return; }
    if (mode === 'tile') { if (tile.codes && ln.trim()) err(i, 'у тайла с codes картинки нет'); if (!tile.codes) tile.rows.push(ln); return; }
    if (mode === 'map') { cur.rows.push({ s: ln.replace(/\s+$/, ''), i }); return; }
    if (ln.trim()) err(i, 'не понял строку');
  });
  endTile(lines.length);
  return maps.map((mp) => {
    while (mp.rows.length && !mp.rows[mp.rows.length - 1].s) mp.rows.pop();
    if (!mp.tiles.length) throw new Error(`${file}: у карты "${mp.name}" нет тайлов`);
    if (!mp.rows.length) throw new Error(`${file}: у карты "${mp.name}" нет строк map`);
    const w = Math.max(...mp.rows.map((r) => r.s.length)), h = mp.rows.length;
    if (w > 255 || h > 255) throw new Error(`${file}: карта "${mp.name}" ${w}x${h}, можно до 255x255`);
    if (mp.tiles.length > 256) throw new Error(`${file}: тайлов больше 256`);
    const idx = new Map(mp.tiles.map((t, k) => [t.sym, k]));
    const cells = [];
    for (const r of mp.rows) for (let x = 0; x < w; x++) {
      const ch = r.s[x];
      if (ch === undefined) { cells.push(0); continue; }
      if (!idx.has(ch)) err(r.i, `нет тайла "${ch}"`);
      cells.push(idx.get(ch));
    }
    return { name: mp.name, w, h, tw: mp.tw, th: mp.th, font: mp.font, cells, tiles: mp.tiles.flatMap((t) => t.codes), ntiles: mp.tiles.length };
  });
}

export function convert(file) {
  const items = parse(fs.readFileSync(file, 'utf8'), path.basename(file));
  const base = path.basename(file).replace(/\.map$/i, '');
  const B = base.toUpperCase();
  const inc = [`; ${B}.MAP -> RKE.MJS MAP (ne prawitx: prawitsq ${B}.MAP)`];
  const h = [`/* ${base}.map -> rke.mjs map (не править: правится ${base}.map) */`, '#include <stdint.h>'];
  const dbl = (label, a) => {
    for (let i = 0; i < a.length; i += 16) inc.push((i ? '' : label + ':').padEnd(16) + 'DB ' + a.slice(i, i + 16).join(','));
  };
  for (const it of items) {
    const N = it.name.toUpperCase();
    inc.push(`; ${it.name}: ${it.w}x${it.h} kletok po ${it.tw}x${it.th} znaka, ${it.ntiles} tajlow`);
    dbl(N, [it.w, it.h, it.tw, it.th, ...it.cells]);
    dbl(N + '_T', it.tiles);
    inc.push(('_' + N).padEnd(16) + 'EQU ' + N, ('_' + N + '_T').padEnd(16) + 'EQU ' + N + '_T');
    const arr = (a) => a.reduce((s, v, i) => s + (i % 16 ? ' ' : '\n    ') + v + ',', '');
    h.push(`/* ${it.name}: ${it.w}x${it.h} клеток по ${it.tw}x${it.th} знака, ${it.ntiles} тайлов; карта -- в ОЗУ (rke_mset) */`);
    h.push(`static uint8_t ${it.name}[${4 + it.cells.length}] = {${arr([it.w, it.h, it.tw, it.th, ...it.cells])}\n};`);
    h.push(`static const uint8_t ${it.name}_t[${it.tiles.length}] = {${arr(it.tiles)}\n};`);
  }
  return { items, inc: inc.join('\n') + '\n', h: h.join('\n') + '\n' };
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  const f = process.argv[2];
  if (!f) { console.log('node tools/map.mjs ФАЙЛ.map   (или node tools/rke.mjs map ФАЙЛ.map)'); process.exit(0); }
  try {
    for (const it of convert(f).items) console.log(`${it.name}: ${it.w}x${it.h} клеток по ${it.tw}x${it.th}, ${it.ntiles} тайлов`);
  } catch (e) { console.error(e.message); process.exit(1); }
}
