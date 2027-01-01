// tiled.mjs -- карты редактора Tiled (.tmx, .tmj) -> данные модуля MAP: карта, тайлы, палитра, объекты, анимации.
//
//   node tools/rke.mjs tiled ФАЙЛ.tmx      -> ФАЙЛ.INC (ассемблер, Small C) и ФАЙЛ.h (x80cc) рядом
//   asm, cc, sc и disk переводят .tmx / .tmj рядом с исходником сами (как .map).
//
// Как рисовать в Tiled (подробно -- doc/05_MAP.md):
//   * набор тайлов -- картинка PNG, 1 пиксель = 1 точка экрана РК (знак -- 2x2 точки). Тайл 4x4 пикселя = 2x2
//     знака, 8x8 = 4x4 (как SimCity), 12x8 = 6x4 (как Boulder Dash); до 16x16. Ширина и высота тайла -- чётные;
//   * простой РК: точка горит, если пиксель не чёрный (и не прозрачный);
//   * цветной РК (КР1802ИР1): цвета -- к ближайшим 16 цветам РК; в знаке (2x2 точки) -- не больше 2 цветов,
//     а пар цветов на всю карту -- не больше 8 (группы палитры). Конвертер раскладывает сам и говорит, где не так;
//   * цвет или нет -- сам: в картинке только чёрный, серый, белый -> простой РК, иначе -- цвет. Свойство карты
//     rkfont (Map > Map Properties, строка): rom -- всегда без цвета, own -- всегда цвет;
//   * слои тайлов -- в одну карту (верхний непустой тайл закрывает нижний); слои объектов -- в таблицу объектов;
//     анимация тайлов (Tile Animation Editor) -- в таблицу анимаций. Повороты и отражения тайлов -- нельзя.
// Выход (ИМЯ -- имя файла): ИМЯ -- карта (W, H, TW, TH, клетки; тайл 0 -- пустая клетка), ИМЯ_T -- тайлы,
// ИМЯ_P -- палитра (16 байт, для rke_pal_all; только цвет), ИМЯ_O -- объекты, ИМЯ_A -- анимации.
import fs from 'fs';
import path from 'path';
import zlib from 'zlib';
import { fileURLToPath } from 'url';
import { decode } from './png.mjs';

// ------------------------------------------------------------------------------ цвета РК (I B G R)
export const RK = Array.from({ length: 16 }, (_, i) => {
  if ((i & 7) === 0) return [0, 0, 0];
  const v = i & 8 ? 255 : 128;
  return [i & 1 ? v : 0, i & 2 ? v : 0, i & 4 ? v : 0];
});
export const RK_NAMES = ['чёрный', 'т.-красный', 'т.-зелёный', 'оливковый', 'т.-синий', 'фиолетовый', 'бирюзовый', 'серый',
  'чёрный', 'красный', 'салатовый', 'жёлтый', 'синий', 'малиновый', 'голубой', 'белый'];
export function nearest(r, g, b, a = 255) {
  if (a < 128) return 0;
  let best = 0, bd = 1e9;
  for (let i = 0; i < 16; i++) {
    if (i === 8) continue;
    const [R, G, B] = RK[i], d = (r - R) ** 2 + (g - G) ** 2 + (b - B) ** 2;
    if (d < bd) { bd = d; best = i; }
  }
  return best;
}
export const romCode = (p) => (p & 3) | (p & 4 ? 0x10 : 0) | (p & 8 ? 4 : 0);

// ---------------------------------------------------------------------------------- чтение Tiled
const attrs = (s) => { const o = {}; for (const m of s.matchAll(/([\w:-]+)="([^"]*)"/g)) o[m[1]] = m[2]; return o; };
const num = (v, d = 0) => (v === undefined ? d : +v);
function gidsOf(data, enc, comp, n, file) {
  if (Array.isArray(data)) return data.map(Number);
  if (enc === 'csv') return data.split(/[\s,]+/).filter(Boolean).map(Number);
  if (enc === 'base64') {
    let b = Buffer.from(data.trim(), 'base64');
    if (comp === 'zlib') b = zlib.inflateSync(b); else if (comp === 'gzip') b = zlib.gunzipSync(b);
    else if (comp) throw new Error(`${file}: сжатие слоя ${comp} не поддерживается (выберите CSV или Base64 zlib)`);
    return Array.from({ length: n }, (_, i) => b.readUInt32LE(i * 4));
  }
  throw new Error(`${file}: формат слоя ${enc || 'XML'} не поддерживается (Map > Map Properties > Tile Layer Format: CSV)`);
}
function tilesetXml(x, dir, file) {
  const head = attrs(x.match(/<tileset\b([^>]*)>/)[1]);
  const img = x.match(/<image\b([^>]*)\/?>/);
  if (!img) throw new Error(`${file}: набор тайлов "${head.name}" -- без общей картинки (набор из отдельных картинок не поддерживается)`);
  const ia = attrs(img[1]);
  const tiles = [];
  for (const m of x.matchAll(/<tile\b([^>]*)>([\s\S]*?)<\/tile>/g)) {
    const ta = attrs(m[1]), frames = [...m[2].matchAll(/<frame\b([^>]*)\/>/g)].map((f) => { const a = attrs(f[1]); return { tileid: +a.tileid, duration: +a.duration }; });
    if (frames.length) tiles.push({ id: +ta.id, animation: frames });
  }
  return { name: head.name, tilewidth: +head.tilewidth, tileheight: +head.tileheight, columns: +head.columns, tilecount: +head.tilecount,
    margin: num(head.margin), spacing: num(head.spacing), image: path.resolve(dir, ia.source), tiles };
}
function tilesetJson(j, dir) {
  return { name: j.name, tilewidth: j.tilewidth, tileheight: j.tileheight, columns: j.columns, tilecount: j.tilecount,
    margin: j.margin || 0, spacing: j.spacing || 0, image: j.image ? path.resolve(dir, j.image) : null, tiles: (j.tiles || []).filter((t) => t.animation) };
}
function loadTileset(src, dir, file) {
  const p = path.resolve(dir, src), d = path.dirname(p), t = fs.readFileSync(p, 'utf8');
  return /\.tsx$/i.test(p) ? tilesetXml(t, d, file) : tilesetJson(JSON.parse(t), d);
}
export function loadMap(file) {
  const dir = path.dirname(file), text = fs.readFileSync(file, 'utf8'), base = path.basename(file);
  const M = { tilesets: [], layers: [], props: {} };
  if (/\.tmj$/i.test(file) || text.trimStart().startsWith('{')) {
    const j = JSON.parse(text);
    Object.assign(M, { width: j.width, height: j.height, tilewidth: j.tilewidth, tileheight: j.tileheight, infinite: j.infinite });
    for (const p of j.properties || []) M.props[p.name] = String(p.value);
    for (const ts of j.tilesets || []) M.tilesets.push({ firstgid: ts.firstgid, ...(ts.source ? loadTileset(ts.source, dir, base) : tilesetJson(ts, dir)) });
    const walk = (ls) => { for (const l of ls) {
      if (l.type === 'group') walk(l.layers || []);
      else if (l.type === 'tilelayer') M.layers.push({ type: 'tile', name: l.name, data: gidsOf(l.data, l.encoding, l.compression, l.width * l.height, base) });
      else if (l.type === 'objectgroup') M.layers.push({ type: 'objects', name: l.name, objects: l.objects || [] });
    } };
    walk(j.layers || []);
  } else {
    const ma = attrs(text.match(/<map\b([^>]*)>/)[1]);
    Object.assign(M, { width: +ma.width, height: +ma.height, tilewidth: +ma.tilewidth, tileheight: +ma.tileheight, infinite: ma.infinite === '1' });
    const mp = text.match(/<map\b[^>]*>\s*<properties>([\s\S]*?)<\/properties>/);
    if (mp) for (const m of mp[1].matchAll(/<property\b([^>]*)\/?>/g)) { const a = attrs(m[1]); M.props[a.name] = a.value; }
    for (const m of text.matchAll(/<tileset\b([^>]*?)(\/>|>([\s\S]*?)<\/tileset>)/g)) {
      const a = attrs(m[1]);
      M.tilesets.push({ firstgid: +a.firstgid, ...(a.source ? loadTileset(a.source, dir, base) : tilesetXml(m[0], dir, base)) });
    }
    for (const m of text.matchAll(/<(layer|objectgroup)\b([^>]*?)(\/>|>([\s\S]*?)<\/\1>)/g)) {
      const a = attrs(m[2]);
      if (m[1] === 'layer') {
        const d = (m[4] || '').match(/<data\b([^>]*)>([\s\S]*?)<\/data>/);
        if (!d) throw new Error(`${base}: слой "${a.name}" без данных`);
        const da = attrs(d[1]);
        M.layers.push({ type: 'tile', name: a.name, data: gidsOf(d[2], da.encoding, da.compression, +a.width * +a.height, base) });
      } else {
        const objects = [...(m[4] || '').matchAll(/<object\b([^>]*?)(\/>|>[\s\S]*?<\/object>)/g)].map((o) => {
          const oa = attrs(o[1]);
          return { id: +oa.id, name: oa.name || '', type: oa.type || oa.class || '', x: +oa.x, y: +oa.y, width: num(oa.width), height: num(oa.height), gid: oa.gid ? +oa.gid : 0 };
        });
        M.layers.push({ type: 'objects', name: a.name, objects });
      }
    }
  }
  if (M.infinite) throw new Error(`${base}: бесконечная карта (Infinite) -- снимите галочку в свойствах карты`);
  return M;
}

// ------------------------------------------------------------------------------------ перевод
const ID = (s) => s.toUpperCase().replace(/[^A-Z0-9_]/g, '_').replace(/^(\d)/, '_$1');
export function convertMap(file) {
  const base = path.basename(file), name = path.basename(file).replace(/\.\w+$/, '').toLowerCase().replace(/[^a-z0-9_]/g, '_');
  const M = loadMap(file);
  const err = (s) => { throw new Error(`${base}: ${s}`); };
  const tpx = M.tilewidth, tpy = M.tileheight;
  if (tpx % 2 || tpy % 2 || tpx < 2 || tpy < 2 || tpx > 16 || tpy > 16) err(`тайл ${tpx}x${tpy} пикселей: нужны чётные, от 2 до 16 (знак РК -- 2x2 пикселя)`);
  if (M.width > 255 || M.height > 255) err(`карта ${M.width}x${M.height} клеток, можно до 255x255`);
  for (const ts of M.tilesets) if (ts.tilewidth !== tpx || ts.tileheight !== tpy) err(`набор "${ts.name}": тайл ${ts.tilewidth}x${ts.tileheight}, а у карты ${tpx}x${tpy}`);
  const TW = tpx / 2, TH = tpy / 2, W = M.width, H = M.height;
  // слои тайлов -> одна карта: верхний непустой закрывает нижний
  const tl = M.layers.filter((l) => l.type === 'tile');
  if (!tl.length) err('нет слоя тайлов');
  const gids = new Array(W * H).fill(0);
  for (const l of tl) l.data.forEach((g, i) => {
    if (g >>> 29) err(`слой "${l.name}", клетка ${i % W},${Math.floor(i / W)}: тайл повёрнут или отражён -- так нельзя`);
    if (g) gids[i] = g;
  });
  const tsOf = (g) => { let t = null; for (const ts of M.tilesets) if (g >= ts.firstgid) t = ts; return t; };
  // используемые тайлы: из карты, тайловых объектов и кадров их анимаций; номер 0 -- пустая клетка
  const used = new Set(gids.filter(Boolean));
  for (const l of M.layers) if (l.type === 'objects') for (const o of l.objects) if (o.gid) used.add(o.gid & 0x1FFFFFFF);
  const animOf = (g) => { const ts = tsOf(g); return ts && ts.tiles.find((t) => t.id === g - ts.firstgid); };
  for (const g of [...used]) { const a = animOf(g); if (a) for (const f of a.animation) used.add(tsOf(g).firstgid + f.tileid); }
  const order = [...used].sort((a, b) => a - b);
  if (order.length > 255) err(`тайлов ${order.length}, можно до 255`);
  const index = new Map(order.map((g, i) => [g, i + 1]));
  // картинки тайлов -> цвета РК
  const imgs = new Map();
  const pix = (g) => {                                    // TW*2 x TH*2 цветов РК
    const ts = tsOf(g); if (!ts) err(`тайл ${g}: нет набора`);
    if (!imgs.has(ts.image)) { if (!fs.existsSync(ts.image)) err(`нет картинки ${ts.image}`); imgs.set(ts.image, decode(fs.readFileSync(ts.image))); }
    const im = imgs.get(ts.image), id = g - ts.firstgid;
    const x0 = ts.margin + (id % ts.columns) * (tpx + ts.spacing), y0 = ts.margin + Math.floor(id / ts.columns) * (tpy + ts.spacing);
    const out = [];
    for (let y = 0; y < tpy; y++) for (let x = 0; x < tpx; x++) {
      const o = ((y0 + y) * im.w + x0 + x) * 4;
      out.push(nearest(im.rgba[o], im.rgba[o + 1], im.rgba[o + 2], im.rgba[o + 3]));
    }
    return out;
  };
  const P = order.map(pix);
  const colors = new Set(P.flat());
  const mode = M.props.rkfont || ([...colors].every((c) => [0, 7, 15].includes(c)) ? 'rom' : 'own');
  if (!['rom', 'own'].includes(mode)) err(`свойство rkfont = "${mode}": можно rom или own`);
  // клетки 2x2 каждого тайла: цвета
  const cellsOf = (p) => { const r = [];
    for (let cy = 0; cy < TH; cy++) for (let cx = 0; cx < TW; cx++) r.push([0, 1, 2, 3].map((k) => p[(2 * cy + (k >> 1)) * tpx + 2 * cx + (k & 1)]));
    return r; };
  const where = (ti, c) => `тайл ${order[ti] - tsOf(order[ti]).firstgid} набора "${tsOf(order[ti]).name}", знак ${c % TW},${Math.floor(c / TW)}`;
  let pal = null;
  const codes = [new Array(TW * TH).fill(0)];             // тайл 0 -- пусто
  if (mode === 'rom') {
    P.forEach((p) => codes.push(cellsOf(p).map((c) => romCode(c.reduce((s, v, k) => s | (v ? 1 << k : 0), 0)))));
  } else {
    // пары цветов знаков -> группы палитры (до 8)
    const pairKey = (a, b) => (a < b ? `${a},${b}` : `${b},${a}`);
    const need = new Map(), single = new Map(), weight = new Array(16).fill(0);
    P.forEach((p, ti) => { p.forEach((c) => weight[c]++); cellsOf(p).forEach((c, ci) => {
      const s = [...new Set(c)];
      if (s.length > 2) err(`${where(ti, ci)}: в знаке ${s.length} цвета (${s.map((v) => RK_NAMES[v]).join(', ')}), можно 2`);
      if (s.length === 2) { const k = pairKey(s[0], s[1]); if (!need.has(k)) need.set(k, where(ti, ci)); }
      else if (!single.has(s[0])) single.set(s[0], where(ti, ci));
    }); });
    const groups = [...need.keys()].map((k) => k.split(',').map(Number));
    for (const [c] of single) if (!groups.some((g) => g.includes(c))) groups.push(c === 0 ? [0, 15] : [0, c]);
    if (!groups.some((g) => g.includes(0))) groups.push([0, 15]);
    if (groups.length > 8) err(`пар цветов ${groups.length}, а групп палитры 8:\n` +
      groups.map((g) => `  ${g.map((v) => RK_NAMES[v]).join(' + ')}${need.has(pairKey(g[0], g[1])) ? ' -- впервые: ' + need.get(pairKey(g[0], g[1])) : ''}`).join('\n'));
    // знак и фон группы: фон -- чёрный, если он в паре, иначе -- цвет, которого в картинках больше
    const G = groups.map(([a, b]) => (b === 0 || (a !== 0 && weight[a] < weight[b]) ? { ink: a, paper: b } : { ink: b, paper: a }));
    while (G.length < 8) G.push({ ink: 15, paper: 0 });
    pal = G.flatMap((g) => [g.ink, g.paper]);
    const black = G.findIndex((g) => g.paper === 0);
    codes[0] = new Array(TW * TH).fill(black << 4);
    P.forEach((p) => codes.push(cellsOf(p).map((c) => {
      const s = [...new Set(c)];
      let gi = s.length === 2 ? G.findIndex((g) => (g.ink === s[0] && g.paper === s[1]) || (g.ink === s[1] && g.paper === s[0]))
        : G.findIndex((g) => g.paper === s[0]);
      if (gi < 0) gi = G.findIndex((g) => g.ink === s[0]);
      const ink = G[gi].ink;
      return (gi << 4) | c.reduce((sum, v, k) => sum | (v === ink && (s.length === 2 || v !== G[gi].paper) ? 1 << k : 0), 0);
    })));
  }
  const cells = gids.map((g) => (g ? index.get(g) : 0));
  // объекты: тип (по имени класса, иначе по имени), x, y -- в знаках (левый верхний угол)
  const types = [], objs = [];
  for (const l of M.layers) if (l.type === 'objects') for (const o of l.objects) {
    const t = o.type || o.class || o.name || 'object';
    if (!types.includes(t)) types.push(t);
    const y = o.gid ? o.y - o.height : o.y;               // у тайлового объекта y -- низ
    objs.push({ type: types.indexOf(t), x: Math.round(o.x / 2), y: Math.round(y / 2), tile: o.gid ? index.get(o.gid & 0x1FFFFFFF) : 0, name: o.name });
  }
  if (objs.length > 255) err(`объектов ${objs.length}, можно до 255`);
  // анимации: тайл, кадров, потом кадры (тайл, длительность в кадрах РК -- 20 мс)
  const anims = [];
  for (const g of order) { const a = animOf(g); if (a) anims.push({ tile: index.get(g), frames: a.animation.map((f) => ({ tile: index.get(tsOf(g).firstgid + f.tileid), n: Math.max(1, Math.min(255, Math.round(f.duration / 20))) })) }); }
  return { name, w: W, h: H, tw: TW, th: TH, mode, cells, tiles: codes.flat(), ntiles: codes.length, pal, types, objs, anims, gidOf: order };
}

export function convert(file) {
  const it = convertMap(file);
  const N = it.name.toUpperCase();
  const B = path.basename(file).toUpperCase();
  const inc = [`; ${B} -> RKE.MJS TILED (ne prawitx: prawitsq w Tiled)`,
    `; ${it.name}: ${it.w}x${it.h} kletok po ${it.tw}x${it.th} znaka, ${it.ntiles} tajlow (0 -- pusto), ${it.mode === 'own' ? 'cwet (swoj shrift)' : 'mozaika PZU'}`];
  const h = [`/* ${path.basename(file)} -> rke.mjs tiled (не править: правится в Tiled) */`, '#include <stdint.h>'];
  const dbl = (label, a) => { if (!a.length) a = [0]; for (let i = 0; i < a.length; i += 16) inc.push((i ? '' : label + ':').padEnd(16) + 'DB ' + a.slice(i, i + 16).join(',')); inc.push(('_' + label).padEnd(16) + 'EQU ' + label); };
  const arr = (a) => a.reduce((s, v, i) => s + (i % 16 ? ' ' : '\n    ') + v + ',', '');
  const objB = [it.objs.length, ...it.objs.flatMap((o) => [o.type, o.x & 255, o.x >> 8, o.y & 255, o.y >> 8, o.tile])];
  const anB = [it.anims.length, ...it.anims.flatMap((a) => [a.tile, a.frames.length, ...a.frames.flatMap((f) => [f.tile, f.n])])];
  dbl(N, [it.w, it.h, it.tw, it.th, ...it.cells]);
  dbl(N + '_T', it.tiles);
  if (it.pal) dbl(N + '_P', it.pal);
  dbl(N + '_O', objB);
  dbl(N + '_A', anB);
  it.types.forEach((t, i) => inc.push(`${(N + '_' + ID(t)).padEnd(16)} EQU ${i}`));
  h.push(`/* ${it.name}: ${it.w}x${it.h} клеток по ${it.tw}x${it.th} знака, ${it.ntiles} тайлов (0 -- пусто), ${it.mode === 'own' ? 'цвет: свой шрифт rke_gfont(font, 8), палитра ' + it.name + '_p' : 'мозаика ПЗУ'} */`);
  h.push(`static uint8_t ${it.name}[${4 + it.cells.length}] = {${arr([it.w, it.h, it.tw, it.th, ...it.cells])}\n};`);
  h.push(`static const uint8_t ${it.name}_t[${it.tiles.length}] = {${arr(it.tiles)}\n};`);
  if (it.pal) h.push(`static const uint8_t ${it.name}_p[16] = {${arr(it.pal)}\n};`);
  h.push(`/* объекты: число, потом по 6 байт: тип, x (слово, знаки), y (слово), тайл */`);
  h.push(`static const uint8_t ${it.name}_o[${objB.length}] = {${arr(objB)}\n};`);
  h.push(`/* анимации: число, потом: тайл, кадров, кадры (тайл, длительность в кадрах по 20 мс) */`);
  h.push(`static const uint8_t ${it.name}_a[${anB.length}] = {${arr(anB)}\n};`);
  it.types.forEach((t, i) => h.push(`#define ${N}_${ID(t)} ${i}   /* тип объекта "${t}" */`));
  return { items: [it], inc: inc.join('\n') + '\n', h: h.join('\n') + '\n' };
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  const f = process.argv[2];
  if (!f) { console.log('node tools/tiled.mjs ФАЙЛ.tmx|.tmj   (или node tools/rke.mjs tiled ФАЙЛ)'); process.exit(0); }
  try {
    const it = convertMap(f);
    console.log(`${it.name}: ${it.w}x${it.h} клеток по ${it.tw}x${it.th} знака, ${it.ntiles} тайлов, ${it.mode === 'own' ? 'цвет' : 'без цвета'}, объектов ${it.objs.length}, анимаций ${it.anims.length}`);
    if (it.pal) console.log('палитра (знак, фон по группам):', it.pal.join(' '));
  } catch (e) { console.error(e.message); process.exit(1); }
}
