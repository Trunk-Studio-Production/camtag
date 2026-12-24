// Genera device/test/filters_fixture.zip per filters_test.cpp e camera_test.cpp: i pezzi
// della schermata filtri e della pagina Camera come li esporta il configuratore web, le
// anteprime di riferimento (le stesse del simulatore) e le regole degli stadi calcolate
// dal configuratore web.
//
// Uso: servi la radice del repo (python3 -m http.server 8766), apri
// http://localhost:8766/companion/, incolla questo file nella console e salva lo
// zip scaricato in device/test/. Lo stato del configuratore web non viene toccato.
// makeFiltersFixture(false) restituisce lo zip invece di scaricarlo.
async function makeFiltersFixture(save = true) {
  const keep = state, keepSim = { ...sim };
  try {
    state = migrate(JSON.parse(JSON.stringify(keep)));
    state.lenses = []; state.cards = [];
    state.auto = { lenschart: false, filters: true, filterlist: false };
    // Coppie di ND, una diottria da uno stadio e una split, un vetro da due stadi.
    state.filters = {
      ndFormat: 'density', ndTypes: ['IRND'], nd: [0.3, 0.6, 0.9, 1.2, 1.8].map(v => ({ v, t: 'IRND' })), ndCombos: ['IRND 1.5', 'IRND 2.1'],
      dio: [{ v: 1, split: false }, { v: 0.5, split: false, slots: 1 }, { v: 2, split: true }],
      effects: [
        { id: 'bpm', name: 'Black Pro-Mist', strengths: [{ s: '1/8' }, { s: '1/4' }] },
        { id: null, name: 'Pola', strengths: [{ s: '' }] },
        { id: null, name: 'Grad ND 0.6', slots: 2, strengths: [{ s: '' }] },
      ],
      stages: [null, null, null, null, null], previewNd: 1, previewDio: 2,
    };
    const kit = kitGlasses(), key = i => (i < 0 ? null : kit[i].key), idx = k => (k ? kit.findIndex(g => g.key === k) : -1);
    const toKeys = a => a.map(key), list = a => a.map(idx).join(',');
    if (await document.fonts.load(`800 40px "Inter"`).then(f => !f.length)) throw new Error('font Inter non caricato');

    const zip = await buildZip(), lines = [];
    // Anteprime: ND, diottria, stadi (indici nel kit, -1 = nessuno) e stadio selezionato.
    const cases = [
      { name: 'grad-sel', nd: 1, dio: 1, stages: [-1, 3, -1, -1, -1], sel: 1 },  // vetro da due stadi selezionato
      { name: 'coppia', nd: 5, dio: 2, stages: [-1, -1, 2, -1, -1], sel: 2 },     // coppia di ND e diottria da due
      { name: 'dio-sel', nd: 0, dio: 3, stages: [0, -1, -1, -1, -1], sel: 1 },   // posto della diottria selezionato
      { name: 'pieno', nd: 0, dio: 0, stages: [3, -1, 2, 0, 1], sel: -1 },
      { name: 'grad-fondo', nd: 7, dio: 0, stages: [-1, -1, 0, 3, -1], sel: 3 },
    ];
    for (const c of cases) {
      for (const layout of ['land', 'port']) {
        const r = renderScreen({ kind: 'filters' }, layout, { preview: true, noHints: true, nd: c.nd, dio: c.dio, stages: toKeys(c.stages), sel: c.sel });
        zip.file(`ref/${c.name}.${layout}.bmp`, encodeBmp(r.bits, r.w, r.h));
      }
      lines.push(`case ${c.name} ${c.nd} ${c.dio} ${c.sel} ${list(toKeys(c.stages))}`);
    }

    // Tasti per verso, come li vede il simulatore.
    for (const rot of [0, 90, 180, 270]) {
      lines.push(`keys ${rot / 90} ${['A', 'B', 'C', 'D'].map(k => { const a = rockerAction(k, true, rot); return `${a.role || '-'}${a.role ? (a.dir > 0 ? '+' : '-') : ''}`; }).join(' ')}`);
      lines.push(`change ${rot / 90} ${[...'ABCD'].map(k => { const a = changeNav(k, rot); return `${a}${a === 'grade' ? (keyDir(k, rot) > 0 ? '+' : '-') : ''}:${changeHint(k, rot).replace('−', '-')}`; }).join(' ')}`);
    }

    // Regole degli stadi su stati a caso (generatore fisso, così lo zip non cambia).
    let seed = 12345;
    const rnd = n => { seed = (seed * 1103515245 + 12345) & 0x7fffffff; return seed % n; };
    const nNd = ndSteps().length, nDio = dioSteps().length, n = state.filters.stages.length;
    for (let t = 0; t < 400; t++) {
      // Stadi validi: un vetro in un posto solo, quelli da due con lo stadio dopo libero.
      const st = Array(n).fill(null), free = kit.map(g => g.key);
      for (let i = 0; i < n; i++) {
        if (st[i] !== null || rnd(3) === 0 || !free.length) continue;
        const k = free.splice(rnd(free.length), 1)[0], g = kit.find(x => x.key === k);
        if (g.slots === 2) { if (i + 1 < n && st[i + 1] === null) { st[i] = k; st[i + 1] = undefined; } else free.push(k); }
        else st[i] = k;
      }
      for (let i = 0; i < n; i++) if (st[i] === undefined) st[i] = null;
      const nd0 = rnd(nNd), dio0 = rnd(nDio), nd1 = rnd(nNd), dio1 = rnd(nDio);
      // Prima gli stadi a posto per (nd0, dio0), come sul dispositivo; poi il riordino verso (nd1, dio1).
      const r0 = stageRange(n, nd0, dio0); fitStages(st, r0.lo, r0.hi);
      const before = list(st), was = ndUsed(nd0), now = ndUsed(nd1), r1 = stageRange(n, nd1, dio1);
      fitStages(st, r1.lo, r1.hi, Math.max(0, was - now));
      lines.push(`settle ${nd0} ${dio0} ${nd1} ${dio1} ${before} ${list(st)}`);
      const cells = stageCells(st, nd1, dio1);
      const kinds = { nd: 0, dio: 1, glass: 2, empty: 3, front: 4, cont: 5 };
      lines.push(`cells ${nd1} ${dio1} ${list(st)} ${cells.map(c => `${kinds[c.kind]}:${c.span || 1}:${c.kind === 'glass' ? idx(c.key) : -1}:${c.insert ? 1 : 0}`).join(' ')}`);
    }
    zip.file('cases.txt', lines.join('\n') + '\n');

    // Cambio filtri (chg0/…): kit diversi, pressioni a caso sul simulatore; il firmware deve
    // arrivare ogni volta agli stessi stadi, alla stessa diottria e alla stessa selezione.
    const rich = [
      { id: null, name: 'Uno', strengths: ['1/8', '1/4', '1/2', '1', '2'].map(s => ({ s })) },
      { id: null, name: 'Due', strengths: ['1/16', '1/4', '3/4', '3'].map(s => ({ s })) },
      { id: null, name: 'Pola', strengths: [{ s: '' }] },
      { id: null, name: 'Grad', slots: 2, strengths: ['0.3', '0.6', '0.9'].map(s => ({ s })) },
      { id: null, name: 'Colore', strengths: ['85', '85N3', 'Coral'].map(s => ({ s })) },
    ];
    const full = JSON.stringify(state.filters), noNd = { nd: [], ndTypes: [], ndCombos: [], previewNd: 0 }, noDio = { dio: [], previewDio: 0 };
    const kits = [
      { effects: rich, stages: Array(5).fill(null) },
      { effects: rich, stages: Array(3).fill(null) },
      { effects: rich.slice(0, 3), stages: Array(2).fill(null), ...noNd },
      { effects: rich, stages: Array(6).fill(null), ...noDio },
      { effects: rich.slice(1, 4), stages: [null] },
      { effects: [] },
    ];
    // Dai bit alti: quelli bassi di rnd si ripetono (con rnd(4) uscirebbe sempre lo stesso tasto).
    const pick = n => { rnd(1); return (seed >>> 16) % n; };
    for (const [v, over] of kits.entries()) {
      state.filters = { ...JSON.parse(full), ...structuredClone(over) };
      const kit = kitGlasses(), idx = k => (k ? kit.findIndex(g => g.key === k) : -1), out = [], n = stageCount();
      const now = () => `${sim.edit ? (sim.edit.i < 0 ? 6 : sim.edit.i) : -1} ${sim.dio} ${n ? sim.stages.map(idx).join(',') : '-'}`;
      for (let run = 0; run < 80; run++) {
        const st = Array(state.filters.stages.length).fill(null), free = kit.filter(g => g.slots < 2).map(g => g.key);
        for (let i = 0; i < n; i++) if (pick(2) && free.length) st[i] = free.splice(pick(free.length), 1)[0];
        const nd = pick(ndSteps().length), dio = pick(dioSteps().length);
        if (n) { const r = stageRange(n, nd, dio); fitStages(st, r.lo, r.hi); }
        const before = n ? st.map(idx).join(',') : '-';
        Object.assign(sim, { nd, ndShown: nd, dio, dioShown: dio, stages: st, edit: null, locked: false, rot: 0 });
        changeOpen();
        out.push(`open ${nd} ${dio} ${before} ${now()}`);
        for (let j = 0; sim.edit && j < 40; j++) {
          const q = pick(4), k = 'ABCD'[pick(4)];
          sim.rot = q * 90; changePress(k, false);
          out.push(`press ${q} ${k} ${now()}`);
        }
      }
      zip.file(`chg${v}/screen.ini`, filtersIni()); zip.file(`chg${v}/cases.txt`, out.join('\n') + '\n');
      // Le card di prima della 0.9.0 non hanno queste righe.
      if (!v) zip.file('old/screen.ini', filtersIni().split('\n').filter(l => !/^(change\.|kit\.(family|grade))/.test(l)).join('\n'));
    }
    state.filters = JSON.parse(full);

    // Pagina Camera, tre varianti con tre lenti a mano (docs/camera.md):
    // cam/  stadi con i pezzi della schermata filtri, mostrati come saranno dopo il riordino;
    // camt/ kit senza altri vetri: riquadri grandi di ND e diottria;
    // camn/ kit senza ND né diottrie: in orizzontale l'elenco dei filtri è largo tutta
    //       la pagina e la pagina Camera ne disegna i pezzi tagliati.
    const lens = (uid, o) => ({ uid, dbId: null, brand: 'Test', series: 'Serie', seriesCode: 'TS', type: 'prime', focal: null, focalMin: null, focalMax: null,
      tstopLong: null, filterThread: null, squeeze: null, mount: null, highlight: 'auto', ...o });
    const camState = () => {
      state.lenses = [lens('t-50', { focal: 50, tstop: 2, mod_m: 0.5, front_mm: 110 }), lens('t-135', { focal: 135, tstop: 2, mod_m: 0.85, front_mm: 110 }),
        lens('t-zoom', { type: 'zoom', focalMin: 45, focalMax: 120, tstop: 2.8, mod_m: 0.94, front_mm: 114 })];
      Object.assign(state, { lensByMount: false, lensSplit: false, lensSeries: 'mix', zoomsLast: true, lensFront: true, lensMount: false, distUnit: 'm' });
      state.auto.camera = true; state.camera = { name: 'CAM A', lens: 't-zoom', after: 'lens' };
    };
    const camVariant = async (dir, setup, cases) => {
      const keepState = JSON.stringify(state);
      camState(); setup(); fitStart();
      const kit = kitGlasses(), key = i => (i < 0 ? null : kit[i].key), idx = k => (k ? kit.findIndex(g => g.key === k) : -1);
      const z = await buildZip(), lines = [], n = stageCount() ? state.filters.stages.length : 0;
      for (const [name, file] of Object.entries(z.files)) if (!file.dir && /^camtag\/\d+_(camera|filters)/.test(name)) zip.file(`${dir}/${name}`, await file.async('uint8array'));
      // lens, nd (appena scelto), ndShown (già applicato agli stadi), dio, stadi confermati,
      // sel (cambio filtri: stadio scelto, 6 = riquadro della diottria).
      for (const c of cases) {
        const st = c.stages.slice(0, n).map(key);
        if (n) { const r0 = stageRange(n, c.ndShown, c.dio); fitStages(st, r0.lo, r0.hi); }
        for (const layout of ['land', 'port']) {
          const r = renderScreen({ kind: 'camera' }, layout, { preview: true, noHints: true, lens: c.lens, nd: c.nd, dio: c.dio, stages: stagesPreview(st, c.ndShown, c.nd, c.dio), sel: c.sel < 6 ? c.sel : -1, selDio: c.sel === 6 });
          zip.file(`${dir}/ref/${c.name}.${layout}.bmp`, encodeBmp(r.bits, r.w, r.h));
        }
        lines.push(`case ${c.name} ${c.lens} ${c.nd} ${c.ndShown} ${c.dio} ${c.sel ?? -1} ${n ? st.map(idx).join(',') : '-'}`);
      }
      for (const rot of [0, 90, 180, 270])
        lines.push(`keys ${rot / 90} ${['A', 'B', 'C', 'D'].map(k => { const a = cameraAction(k, rot); return `${a.role || '-'}${a.role ? (a.dir > 0 ? '+' : '-') : ''}`; }).join(' ')}`);
      zip.file(`${dir}/cases.txt`, lines.join('\n') + '\n');
      state = JSON.parse(keepState);
    };
    await camVariant('cam', () => {}, [
      { name: 'fermo', lens: 0, nd: 1, ndShown: 1, dio: 2, stages: [-1, 2, -1, -1, -1] },
      { name: 'coppia', lens: 2, nd: 5, ndShown: 1, dio: 0, stages: [-1, 0, 1, 2, -1] },   // l'ND diventa una coppia: i vetri scalano subito
      { name: 'tolto', lens: 1, nd: 0, ndShown: 5, dio: 1, stages: [-1, -1, 0, 2, -1] },    // ND tolto: tornano verso la lente
      { name: 'pieno', lens: 0, nd: 5, ndShown: 0, dio: 0, stages: [3, -1, 2, 0, 1] },      // non c'è posto: un vetro esce già nell'anteprima
      { name: 'cambio', lens: 1, nd: 1, ndShown: 1, dio: 2, stages: [-1, 2, 0, -1, -1], sel: 1 },
      { name: 'cambio-dio', lens: 1, nd: 1, ndShown: 1, dio: 1, stages: [-1, 2, -1, -1, -1], sel: 2 },
    ]);
    await camVariant('camt', () => { state.filters.effects = []; }, [
      { name: 'riquadri', lens: 1, nd: 3, ndShown: 3, dio: 2, stages: [] },
      { name: 'nessuno', lens: 2, nd: 0, ndShown: 0, dio: 0, stages: [] },
      { name: 'cambio', lens: 1, nd: 3, ndShown: 3, dio: 2, stages: [], sel: 6 },
    ]);
    // La schermata filtri con lo stesso kit: la diottria scelta va in negativo anche lì.
    { const all = state.filters.effects; state.filters.effects = [];
      for (const layout of ['land', 'port']) { const r = renderScreen({ kind: 'filters' }, layout, { preview: true, noHints: true, nd: 3, dio: 2, selDio: true }); zip.file(`camt/ref/filtri.${layout}.bmp`, encodeBmp(r.bits, r.w, r.h)); }
      state.filters.effects = all; }
    await camVariant('camn', () => { state.filters.nd = []; state.filters.ndTypes = []; state.filters.ndCombos = []; state.filters.previewNd = 0; state.filters.dio = []; state.filters.previewDio = 0; }, [
      { name: 'tagliati', lens: 0, nd: 0, ndShown: 0, dio: 0, stages: [0, 3, -1, 2, -1] },
    ]);

    // Kit senza ND (nond/): la schermata non ha il riquadro ND, C/D non fanno nulla.
    state.filters.nd = []; state.filters.ndTypes = []; state.filters.ndCombos = []; state.filters.previewNd = 0;
    const nond = await buildZip();
    for (const [name, file] of Object.entries(nond.files)) if (!file.dir && name.startsWith('camtag/') && name.includes('filters')) zip.file(`nond/${name}`, await file.async('uint8array'));
    for (const layout of ['land', 'port']) {
      const r = renderScreen({ kind: 'filters' }, layout, { preview: true, noHints: true, nd: 0, dio: 2, stages: toKeys([0, 3, -1, -1, -1]), sel: 1 });
      zip.file(`nond/ref/nond.${layout}.bmp`, encodeBmp(r.bits, r.w, r.h));
    }
    const blob = await zip.generateAsync({ type: 'blob', compression: 'DEFLATE', compressionOptions: { level: 9 } });
    if (save) download(blob, 'filters_fixture.zip');
    return blob;
  } finally {
    state = keep; Object.assign(sim, keepSim); clearTimeout(simEditTimer);
  }
}
