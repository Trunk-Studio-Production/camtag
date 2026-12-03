// Cattura il configuratore web visto da telefono negli stati dell'invio via Bluetooth,
// per la scena "bluetooth" di scripts/anim/index.html. Stesso progetto di prova del
// manuale; il Bluetooth non serve: la finestra si disegna con bleUi(), con i file veri
// dello zip e le loro misure.
// Uso, dalla radice del repo con il server acceso (python3 -m http.server 8766):
//   node scripts/anim/phone.mjs [lingua]   → scripts/anim/phone/<lingua>/*.png + states.json
import { spawn } from 'node:child_process';
import { mkdtempSync, mkdirSync, readFileSync, writeFileSync, rmSync, existsSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join, dirname } from 'node:path';
import { fileURLToPath } from 'node:url';
import { execSync } from 'node:child_process';

const here = dirname(fileURLToPath(import.meta.url));
const lang = process.argv[2] || 'en';
const OUT = join(here, 'phone', lang);
mkdirSync(OUT, { recursive: true });
const url = 'http://localhost:8766/companion/?sito';
const chrome = process.env.CHROME || '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome';
const PHONE = { width: 390, height: 844, deviceScaleFactor: 2, mobile: true };
const SEND_STEPS = 12;  // fotogrammi della barra durante l'invio
let commit = ''; try { commit = execSync('git rev-parse --short HEAD', { cwd: here }).toString().trim(); } catch {}

const profile = mkdtempSync(join(tmpdir(), 'camtag-phone-'));
const proc = spawn(chrome, ['--headless=new', '--remote-debugging-port=0', `--user-data-dir=${profile}`,
  '--no-first-run', '--no-default-browser-check', '--hide-scrollbars', 'about:blank'], { stdio: 'ignore' });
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
  let id = 0; const wait = new Map(), events = [];
  ws.onmessage = m => { const d = JSON.parse(m.data); if (d.id && wait.has(d.id)) { const [res, rej] = wait.get(d.id); wait.delete(d.id); d.error ? rej(new Error(d.error.message)) : res(d.result); } else if (d.method) events.push(d.method); };
  const cdp = (method, params = {}) => new Promise((res, rej) => { const n = ++id; wait.set(n, [res, rej]); ws.send(JSON.stringify({ id: n, method, params })); });
  const js = async expr => {
    const r = await cdp('Runtime.evaluate', { expression: expr, awaitPromise: true, returnByValue: true });
    if (r.exceptionDetails) throw new Error(r.exceptionDetails.exception?.description || r.exceptionDetails.text);
    return r.result.value;
  };
  const load = async u => { events.length = 0; await cdp('Page.navigate', { url: u }); for (let i = 0; i < 200 && !events.includes('Page.loadEventFired'); i++) await sleep(50); };
  const shot = async name => { await sleep(120); const { data } = await cdp('Page.captureScreenshot', { format: 'png' }); writeFileSync(join(OUT, `${name}.png`), Buffer.from(data, 'base64')); return name; };

  await cdp('Page.enable');
  await cdp('Emulation.setDeviceMetricsOverride', PHONE);
  await cdp('Emulation.setTouchEmulationEnabled', { enabled: true });
  const demo = readFileSync(join(here, '..', '..', 'companion', 'manuale', 'schermate.js'), 'utf8');
  await load(url);
  await js(`localStorage.clear(); localStorage.setItem('camtag.ui.v1', JSON.stringify({ lang: '${lang}' })); true`);
  await load(url);
  const files = await js(`(async () => {
    await document.fonts.load('800 40px "Inter"'); await document.fonts.load('600 16px "Inter"');
    for (let i = 0; i < 100 && !lensDb; i++) await new Promise(r => setTimeout(r, 100));
    if (!lensDb) throw new Error('database lenti non caricato');
    ${demo}
    state = manualDemoState('${lang}'); state.cards.push(DEFAULTS.notes()); sel = { kind: 'lenschart' }; renderLangMenu(); refresh();
    $('#buildId').textContent = 'web ${commit}';
    // L'aggiornamento del firmware non c'entra con l'invio (e in locale offre il .bin di prova).
    document.head.append(Object.assign(document.createElement('style'), { textContent: '#bleFwRow { display: none !important; }' }));
    scrollTo(0, 0);
    const zip = await buildZip(), out = [];
    for (const [name, e] of Object.entries(zip.files)) if (!e.dir && name.startsWith('camtag/')) out.push({ path: name.slice(7), size: (await e.async('uint8array')).length });
    return out;
  })()`);

  const states = [];
  const add = async (name, extra = {}) => states.push({ name: await shot(name), ...extra });
  // Finestra aperta, con la posizione di "Invia le card" per il tocco dell'animazione.
  await js(`$('#bleBtn').click(); document.activeElement?.blur(); true`);
  const r = await js(`(() => { const b = $('#bleStart').getBoundingClientRect(); return { x: b.x + b.width / 2, y: b.y + b.height / 2, w: b.width, h: b.height }; })()`);
  await add('idle', { tap: r });
  await js(`bleUi(t('Mi collego a {}…', 'CAMTAG-1A2B'), { busy: true, progress: 0 }); true`);
  await add('connect');
  const total = files.reduce((s, f) => s + f.size, 0), kb = n => Math.round(n / 1024);
  for (let k = 0; k <= SEND_STEPS; k++) {
    const done = total * k / SEND_STEPS;
    let acc = 0, i = 0; while (i < files.length - 1 && acc + files[i].size <= done) acc += files[i++].size;
    await js(`bleUi(t('Invio {} di {}…', ${i + 1}, ${files.length}), { busy: true, progress: ${done / total},
      detail: t('{} · {} di {} KB{}', ${JSON.stringify('/camtag/' + files[i].path)}, ${kb(done)}, ${kb(total)}, '') }); true`);
    await add(`send-${String(k).padStart(2, '0')}`, { file: i + 1, of: files.length });
  }
  await js(`bleUi(t('Salvo sul dispositivo…'), { busy: true, progress: 1 }); true`);
  await add('save');
  await js(`bleUi(t("Fatto: le card e il progetto sono sull'X3."), { progress: 1, detail: t('{} file, {} KB in {} s.', ${files.length}, ${kb(total)}, 9) }); true`);
  await add('done');
  writeFileSync(join(OUT, 'states.json'), JSON.stringify({ size: [PHONE.width, PHONE.height], files: files.length, states }, null, 1));
  console.log(`${states.length} stati in ${OUT} (${files.length} file, ${kb(total)} KB)`);
  ws.close();
} finally {
  proc.kill();
  await sleep(300);
  rmSync(profile, { recursive: true, force: true });
}
