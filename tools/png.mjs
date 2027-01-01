// png.mjs -- чтение и запись PNG без сторонних пакетов (zlib -- встроенный в node).
//   decode(buf) -> { w, h, rgba: Uint8Array(w*h*4) }   типы цвета 0, 2, 3, 4, 6; глубина 1, 2, 4, 8 (16 -- старший байт)
//   encode(w, h, rgba) -> Buffer                       RGBA 8 бит, без фильтров
import zlib from 'zlib';

const SIG = Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]);

export function decode(buf) {
  if (!buf.subarray(0, 8).equals(SIG)) throw new Error('не PNG');
  let p = 8, w = 0, h = 0, depth = 0, ctype = 0, inter = 0, pal = null, trns = null;
  const idat = [];
  while (p < buf.length) {
    const len = buf.readUInt32BE(p), type = buf.toString('latin1', p + 4, p + 8), d = buf.subarray(p + 8, p + 8 + len);
    if (type === 'IHDR') { w = d.readUInt32BE(0); h = d.readUInt32BE(4); depth = d[8]; ctype = d[9]; inter = d[12]; }
    else if (type === 'PLTE') pal = d;
    else if (type === 'tRNS') trns = d;
    else if (type === 'IDAT') idat.push(d);
    else if (type === 'IEND') break;
    p += 12 + len;
  }
  if (inter) throw new Error('PNG с чересстрочной развёрткой (interlace) не поддерживается -- сохраните без неё');
  const ch = { 0: 1, 2: 3, 3: 1, 4: 2, 6: 4 }[ctype];
  if (!ch) throw new Error('PNG: тип цвета ' + ctype);
  const raw = zlib.inflateSync(Buffer.concat(idat));
  const bpp = Math.max(1, (ch * depth) >> 3), stride = (w * ch * depth + 7) >> 3;
  const img = Buffer.alloc(stride * h);
  let prev = Buffer.alloc(stride);
  for (let y = 0; y < h; y++) {
    const f = raw[y * (stride + 1)], src = raw.subarray(y * (stride + 1) + 1, (y + 1) * (stride + 1)), row = img.subarray(y * stride, (y + 1) * stride);
    for (let i = 0; i < stride; i++) {
      const a = i >= bpp ? row[i - bpp] : 0, b = prev[i], c = i >= bpp ? prev[i - bpp] : 0;
      let v = src[i];
      if (f === 1) v += a; else if (f === 2) v += b; else if (f === 3) v += (a + b) >> 1;
      else if (f === 4) { const pp = a + b - c, pa = Math.abs(pp - a), pb = Math.abs(pp - b), pc = Math.abs(pp - c); v += pa <= pb && pa <= pc ? a : pb <= pc ? b : c; }
      row[i] = v & 255;
    }
    prev = row;
  }
  const rgba = new Uint8Array(w * h * 4);
  const sample = (row, x, k) => {                 // k-й канал пикселя x, к 8 битам
    if (depth === 8) return row[x * ch + k];
    if (depth === 16) return row[(x * ch + k) * 2];
    const bit = (x * ch + k) * depth, v = (row[bit >> 3] >> (8 - depth - (bit & 7))) & ((1 << depth) - 1);
    return ctype === 3 ? v : Math.round(v * 255 / ((1 << depth) - 1));
  };
  for (let y = 0; y < h; y++) {
    const row = img.subarray(y * stride, (y + 1) * stride);
    for (let x = 0; x < w; x++) {
      const o = (y * w + x) * 4;
      if (ctype === 3) {
        const i = sample(row, x, 0);
        rgba[o] = pal[i * 3]; rgba[o + 1] = pal[i * 3 + 1]; rgba[o + 2] = pal[i * 3 + 2];
        rgba[o + 3] = trns && i < trns.length ? trns[i] : 255;
      } else if (ctype === 0 || ctype === 4) {
        const g = sample(row, x, 0);
        rgba[o] = rgba[o + 1] = rgba[o + 2] = g; rgba[o + 3] = ctype === 4 ? sample(row, x, 1) : 255;
      } else {
        rgba[o] = sample(row, x, 0); rgba[o + 1] = sample(row, x, 1); rgba[o + 2] = sample(row, x, 2);
        rgba[o + 3] = ctype === 6 ? sample(row, x, 3) : 255;
      }
    }
  }
  return { w, h, rgba };
}

const CRC = new Int32Array(256).map((_, n) => { let c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320 ^ (c >>> 1) : c >>> 1; return c; });
const crc32 = (b) => { let c = -1; for (const v of b) c = CRC[(c ^ v) & 255] ^ (c >>> 8); return (c ^ -1) >>> 0; };
const chunk = (type, d) => {
  const t = Buffer.concat([Buffer.from(type, 'latin1'), d]), len = Buffer.alloc(4), crc = Buffer.alloc(4);
  len.writeUInt32BE(d.length); crc.writeUInt32BE(crc32(t));
  return Buffer.concat([len, t, crc]);
};
export function encode(w, h, rgba) {
  const hd = Buffer.alloc(13);
  hd.writeUInt32BE(w, 0); hd.writeUInt32BE(h, 4); hd[8] = 8; hd[9] = 6;
  const raw = Buffer.alloc((w * 4 + 1) * h);
  for (let y = 0; y < h; y++) Buffer.from(rgba.buffer, rgba.byteOffset + y * w * 4, w * 4).copy(raw, y * (w * 4 + 1) + 1);
  return Buffer.concat([SIG, chunk('IHDR', hd), chunk('IDAT', zlib.deflateSync(raw)), chunk('IEND', Buffer.alloc(0))]);
}
