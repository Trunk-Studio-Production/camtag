// Esporta un'animazione di scripts/anim/index.html in PNG, un fotogramma alla volta,
// con Chrome senza finestra (come companion/manuale/telefono.mjs).
// Uso, dalla radice del repo con il server acceso (python3 -m http.server 8766):
//   node scripts/anim/record.mjs <cartella dei fotogrammi> [scena] [lingua] [square|vertical]
// poi ffmpeg -framerate 25 -i <cartella>/%04d.png …
import { spawn } from 'node:child_process';
import { mkdtempSync, mkdirSync, readFileSync, writeFileSync, rmSync, existsSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';

const [dir, scene = 'filters', lang = 'en', fmt = 'square'] = process.argv.slice(2);
if (!dir) { console.error('uso: node scripts/anim/record.mjs <cartella> [scena] [lingua]'); process.exit(1); }
mkdirSync(dir, { recursive: true });
const url = 'http://localhost:8766/scripts/anim/index.html?rec';
const chrome = process.env.CHROME || '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome';
const profile = mkdtempSync(join(tmpdir(), 'camtag-anim-'));
const proc = spawn(chrome, ['--headless=new', '--remote-debugging-port=0', `--user-data-dir=${profile}`,
  '--no-first-run', '--no-default-browser-check', 'about:blank'], { stdio: 'ignore' });
const sleep = ms => new Promise(r => setTimeout(r, ms));

try {
  let port;
  for (let i = 0; i < 100 && !port; i++) {
    const f = join(profile, 'DevToolsActivePort');
    if (existsSync(f)) port = readFileSync(f, 'utf8').split('\n')[0]; else await sleep(100);
  }
  if (!port) throw new Error('Chrome non risponde');
  const page = (await (await fetch(`http://127.0.0.1:${port}/json/list`)).json()).find(t => t.type === 'page');
  const ws = new WebSocket(page.webSocketDebuggerUrl);
  await new Promise((res, rej) => { ws.onopen = res; ws.onerror = rej; });
  let id = 0; const wait = new Map();
  ws.onmessage = m => { const d = JSON.parse(m.data); if (d.id && wait.has(d.id)) { const [res, rej] = wait.get(d.id); wait.delete(d.id); d.error ? rej(new Error(d.error.message)) : res(d.result); } };
  const cdp = (method, params = {}) => new Promise((res, rej) => { const n = ++id; wait.set(n, [res, rej]); ws.send(JSON.stringify({ id: n, method, params })); });
  const js = async expr => {
    const r = await cdp('Runtime.evaluate', { expression: expr, awaitPromise: true, returnByValue: true });
    if (r.exceptionDetails) throw new Error(r.exceptionDetails.exception?.description || r.exceptionDetails.text);
    return r.result.value;
  };
  await cdp('Page.navigate', { url });
  await sleep(500);
  for (let i = 0; i < 100; i++) { if (await js('typeof setup === "function"').catch(() => false)) break; await sleep(100); }
  const n = await js(`setup(${JSON.stringify(scene)}, ${JSON.stringify(lang)}, ${JSON.stringify(fmt)})`);
  for (let f = 0; f < n; f++) {
    const png = await js(`renderFrame(${f})`);
    writeFileSync(join(dir, `${String(f).padStart(4, '0')}.png`), Buffer.from(png.split(',')[1], 'base64'));
  }
  console.log(`${n} fotogrammi in ${dir}`);
  ws.close();
} finally {
  proc.kill();
  await sleep(300);
  rmSync(profile, { recursive: true, force: true });
}
