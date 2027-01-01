// spr.mjs -- картинки спрайтов текстом (ФАЙЛ.spr) -> данные для rke_spr / rke_sput (GFX, SPR).
//
//   node tools/rke.mjs spr ФАЙЛ.spr      -> ФАЙЛ.INC (ассемблер и Small C) и ФАЙЛ.h (x80cc) рядом
//   asm, cc и sc переводят .spr рядом с исходником сами (как ноты .mus).
//
// Формат: строка "= имя" начинает спрайт (имя -- латиница и цифры, оно же метка и имя массива), дальше
// строки картинки, по знаку на точку:
//   #  (или X, O, *)  точка горит            -- маска и узор
//   .                 чёрная точка           -- маска без узора: закрывает фон
//   пробел (или -, _) прозрачно              -- фон виден
// Ширина -- самая длинная строка, высота -- число строк; нечётные дополняются прозрачным до чётных
// (клетка -- 2x2 точки). "= имя outline" -- вокруг горящих точек сама добавляется чёрная обводка в точку
// (там, где прозрачно): спрайт виден на любом фоне. Строки с ";" в начале -- комментарии.
import fs from 'fs';
import path from 'path';
import { fileURLToPath } from 'url';

const LIT = '#XO*', BLACK = '.', CLEAR = ' -_';

export function parse(text, file = '?') {
  const sprites = [];
  let cur = null;
  text.replace(/\r/g, '').split('\n').forEach((ln, i) => {
    if (/^\s*;/.test(ln)) return;
    const h = ln.match(/^=\s*([A-Za-z_]\w*)\s*(\w+)?\s*$/);
    if (h) {
      if (h[2] && h[2] !== 'outline') throw new Error(`${file}:${i + 1}: не понял "${h[2]}" (можно: outline)`);
      cur = { name: h[1], outline: h[2] === 'outline', rows: [], line: i + 1 };
      sprites.push(cur);
      return;
    }
    if (!cur) { if (ln.trim()) throw new Error(`${file}:${i + 1}: картинка до "= имя"`); return; }
    for (const ch of ln) if (!LIT.includes(ch.toUpperCase()) && !BLACK.includes(ch) && !CLEAR.includes(ch))
      throw new Error(`${file}:${i + 1}: знак "${ch}" (можно: # . пробел)`);
    cur.rows.push(ln.replace(/\s+$/, ''));
  });
  for (const s of sprites) {                    // пустые строки в конце картинки -- не в счёт
    while (s.rows.length && !s.rows[s.rows.length - 1]) s.rows.pop();
    if (!s.rows.length) throw new Error(`${file}:${s.line}: у "${s.name}" нет картинки`);
  }
  return sprites.map(build);
}

// точки -> клетки: маска << 4 | узор (1 -- левая верхняя, 2 -- правая верхняя, 4 -- левая нижняя, 8 -- правая нижняя)
function build(s) {
  const W = Math.max(...s.rows.map((r) => r.length)), H = s.rows.length;
  const pw = W + (W & 1), ph = H + (H & 1);
  const at = (x, y) => (y < H && x < s.rows[y].length ? s.rows[y][x] : ' ');
  const lit = (x, y) => x >= 0 && y >= 0 && LIT.includes(at(x, y).toUpperCase());
  const mask = [], pat = [];
  for (let y = 0; y < ph; y++) for (let x = 0; x < pw; x++) {
    const c = at(x, y);
    let m = LIT.includes(c.toUpperCase()) || c === BLACK, p = LIT.includes(c.toUpperCase());
    if (s.outline && !m) for (let dy = -1; dy <= 1 && !m; dy++) for (let dx = -1; dx <= 1; dx++) if (lit(x + dx, y + dy)) { m = true; break; }
    mask.push(m); pat.push(p);
  }
  const w = pw / 2, h = ph / 2, bytes = [w, h];
  for (let cy = 0; cy < h; cy++) for (let cx = 0; cx < w; cx++) {
    let m = 0, p = 0;
    [[0, 0, 1], [1, 0, 2], [0, 1, 4], [1, 1, 8]].forEach(([dx, dy, bit]) => {
      const i = (2 * cy + dy) * pw + 2 * cx + dx;
      if (mask[i]) m |= bit; if (pat[i]) p |= bit;
    });
    bytes.push((m << 4) | p);
  }
  return { name: s.name, w, h, bytes };
}

export function convert(file) {
  const items = parse(fs.readFileSync(file, 'utf8'), path.basename(file));
  const base = path.basename(file).replace(/\.spr$/i, '');
  const hex = (b) => '$' + b.toString(16).toUpperCase().padStart(2, '0');
  const inc = [`; ${base.toUpperCase()}.SPR -> RKE.MJS SPR (ne prawitx: prawitsq ${base.toUpperCase()}.SPR)`];
  const h = [`/* ${base}.spr -> rke.mjs spr (не править: правится ${base}.spr) */`, '#include <stdint.h>'];
  for (const it of items) {
    inc.push(`; ${it.name}: ${it.w}x${it.h} kletok`);
    for (let i = 0; i < it.bytes.length; i += 12) {
      const part = it.bytes.slice(i, i + 12).map((b, j) => (i + j < 2 ? String(b) : hex(b))).join(',');
      inc.push((i ? ''.padEnd(16) : (it.name.toUpperCase() + ':').padEnd(16)) + 'DB ' + part);
    }
    inc.push(('_' + it.name.toUpperCase()).padEnd(16) + 'EQU ' + it.name.toUpperCase());   // имя для Small C
    h.push(`static const uint8_t ${it.name}[${it.bytes.length}] = { ${it.bytes.map((b) => '0x' + b.toString(16).toUpperCase().padStart(2, '0')).join(', ')} };   /* ${it.w}x${it.h} клеток */`);
  }
  return { items, inc: inc.join('\n') + '\n', h: h.join('\n') + '\n' };
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  const f = process.argv[2];
  if (!f) { console.log('node tools/spr.mjs ФАЙЛ.spr   (или node tools/rke.mjs spr ФАЙЛ.spr)'); process.exit(0); }
  try {
    const c = convert(f);
    for (const it of c.items) console.log(`${it.name}: ${it.w}x${it.h} клеток, ${it.bytes.length} байт`);
  } catch (e) { console.error(e.message); process.exit(1); }
}
