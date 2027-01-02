
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import os from 'node:os';
import { ROOT, gen, libFor, rkr } from './rke.mjs';

const out = path.join(ROOT, 'out');
const stackTop = 0x71f3;
const shipped = [
  ['RKEDEMO', ['examples/demo.c', 'src/game.c']],
  ['VIDEO', ['examples/video.c']],
  ['GFX', ['examples/gfx.c']],
  ['SPRITES', ['examples/sprites.c']],
  ['MAP', ['examples/map.c']],
  ['SOUND', ['examples/sound.c']],
  ['RANDOM', ['examples/random.c']],
  ['PROFILE', ['examples/profile.c']],
  ['SDFILE', ['examples/sdfile.c', 'src/game.c']],
];
function executable(name) {
  const file = process.platform === 'win32' ? name + '.exe' : name;
  return process.env.X80CC ? path.join(process.env.X80CC, 'bin', file) : file;
}
function compile(name, files, folder, minStack=512) {
  const sources = files.map(file => path.resolve(ROOT, file));
  fs.mkdirSync(folder,{recursive:true});
  const target = path.join(folder, name + '.RKR');
  const { asm, ox } = libFor(sources, { tag: '_' + name });
  const env = { ...process.env };
  delete env.X80CC_LIB;
  execFileSync(executable('x80cc'), [
    '--target=rk86', '--stack-top=0x71F3', '--lst', '-Os',
    '-I', ox, '-I', path.join(ROOT, 'include'), ...sources, ...asm, '-o', target,
  ], { cwd: ROOT, stdio: ['ignore', 'inherit', 'inherit'], env });
  const bytes = fs.readFileSync(target);
  const symbols = fs.readFileSync(path.join(folder,name+'.sym'),'utf8');
  const value = symbol => parseInt(symbols.match(new RegExp('^'+symbol+': EQU 0x([0-9a-f]+)','im'))?.[1],16);
  const image = bytes.readUInt16BE(2)+1, bss=value('__x80_bss_size');
  const free = stackTop - image - bss;
  if (bytes.readUInt16BE(0) !== 0 || value('__x80_bss_top') !== stackTop || !Number.isFinite(free) || free < minStack)
    throw Error('Unexpected memory layout in ' + name + ' (stack room: ' + free + ')');
  fs.copyFileSync(target,path.join(folder,name+'.RK'));
  console.log(name+'.RK: image '+image+', BSS '+bss+', stack room '+free+' bytes');
  return { image, bss, free };
}
function asmBuild(folder) {
  const { ox } = gen();
  const source = path.join(ROOT,'examples','hello.asm').replaceAll(path.sep,'/'), raw=path.join(folder,'HELLO.bin');
  execFileSync(process.env.SJASMPLUS || executable('sjasmplus'),[
    '--i8080','--nologo','--inc='+ox,'--raw='+raw,source,
  ],{cwd:ROOT,stdio:['ignore','inherit','inherit']});
  const data=fs.readFileSync(raw);
  if (data.length>0x7000) throw Error('HELLO overlaps its stack');
  fs.writeFileSync(path.join(folder,'HELLO.RK'),rkr(data));
  console.log('HELLO.RK: '+data.length+' bytes');
}
function buildPalmira() {
  const sourceDir = path.join(ROOT, 'examples', 'palmira');
  const tempDir = fs.mkdtempSync(path.join(os.tmpdir(), 'rke-palmira-'));
  const folder = path.join(out, 'palmira');
  const raw = path.join(tempDir, 'PALTEST.bin');
  const target = path.join(folder, 'PALTEST.RKL');

  try {
    execFileSync(process.env.SJASMPLUS || executable('sjasmplus'), [
      '--i8080', '--nologo', '--msg=war', '--raw=' + raw, 'paltest.asm',
    ], { cwd: sourceDir, stdio: 'inherit' });
    const tape = rkr(fs.readFileSync(raw), 0x1000);
    // The Palmira RKL trailer has three zero bytes before E6.
    const trailer = tape.length - 5;
    const image = Buffer.concat([tape.subarray(0, trailer), Buffer.alloc(1), tape.subarray(trailer)]);
    fs.mkdirSync(folder, { recursive: true });
    fs.writeFileSync(target, image);
    console.log('PALTEST.RKL: ' + image.length + ' bytes, load address $1000');
  } finally {
    fs.rmSync(tempDir, { recursive: true, force: true });
  }
}
const [command,...args]=process.argv.slice(2);
if(command==='gen') gen();
else if(command==='palmira') buildPalmira();
else if(command==='cc'){
  const [name,...files]=args;
  if(!/^[A-Z0-9_]{1,8}$/i.test(name)||!files.length) throw Error('Usage: node tools/build.mjs cc NAME FILE.c [...]');
  compile(name.toUpperCase(),files,path.join(out,'sd'));
}else if(!command||command==='all'){
  const folder=path.join(out,'sd');
  const sizes=Object.fromEntries(shipped.map(([name,files])=>[name,compile(name,files,folder)]));
  asmBuild(folder);
  fs.writeFileSync(path.join(out,'memory.json'),JSON.stringify(sizes,null,2)+'\n');
}else throw Error('Usage: node tools/build.mjs [all|gen|palmira|cc NAME FILE.c ...]');
