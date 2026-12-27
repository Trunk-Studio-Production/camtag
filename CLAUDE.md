# CamTag

Badge e-paper per il reparto camera: lens chart, filtri, crew, note e
immagini, montato sulla camera. MVP su **Xteink X3** con firmware nostro sopra
**FreeInk SDK**. Il proprietario parla italiano: rispondi in italiano. Il
prodotto è in inglese (lingua di partenza) e italiano: nel codice i testi si
scrivono in italiano e hanno sempre la loro traduzione inglese (vedi Lingue).

Il repo potrà diventare pubblico e open source: nel codice, nella
documentazione e nei commit non citare prodotti o produttori concorrenti.
Hardware, SDK e progetti da cui dipendiamo (Xteink, FreeInk, CrossPoint) e i
costruttori di lenti e filtri nei dati vanno bene.

## Struttura

- `device/` — firmware PlatformIO (C++/Arduino, ESP32-C3). È il nostro codice.
  `BleUpload.cpp` riceve le card via Bluetooth (NimBLE-Arduino, acceso solo in
  ricezione; i file uguali non viaggiano, li copia lui dalle card attuali: `KEEP`)
  e rimanda al telefono `project.json` (`GET`) e il registro della batteria (nome riservato `camtag-batteria.csv`, pulsante "Registro batteria", solo in modalità sviluppatore); `UploadProto.h` ha le parti provabili sull'host (`device/test/`).
  Riceve anche il firmware (`FIRMWARE`, dalla 0.4.0): conferma sui tasti dell'X3,
  scrittura nella partizione OTA libera, riavvio; il nuovo parte in prova e si
  conferma al primo giro di `loop()` (`markFirmwareValid`), se no il bootloader
  torna al vecchio. `HELLO` e `FIRMWARE` non cambiano più tra un protocollo e l'altro.
  `Version.h` ha la versione del firmware (`CAMTAG_FW_VERSION`), scritta sulla
  schermata Bluetooth con i credits e mandata nella risposta a `HELLO`: lo
  configuratore web la mostra accanto a `FW_VERSION`; si ferma solo se il protocollo è diverso. Si cambiano
  insieme, a ogni nuovo firmware: il workflow Pages compila il firmware, lo pubblica
  in `firmware/camtag.bin` del sito (per "Aggiorna firmware"), l'immagine completa
  in `camtag-factory.bin` (per `install/`) e si ferma se la
  versione nel binario (`CAMTAG_FW_TAG`) non è `FW_VERSION`.
  `Lang.h` ha le scritte del firmware in inglese e italiano (`tr()`): una frase
  nuova va lì con le due lingue, e se il simulatore la disegna anche in `DEV_TEXT`.
  `Filters.cpp` è la schermata filtri provabile sull'host (lettura di
  `screen.ini`, regole degli stadi portate dal simulatore con gli stessi nomi,
  composizione dei pezzi, indicazioni, cambio filtri `change*`); tasti, tempi e refresh sono in `main.cpp`,
  con riposo e spento (`rest`, `powerOff`). `Battery.cpp` legge il fuel gauge e
  scrive il registro dei consumi (`/camtag-batteria.csv`, specifica in `docs/batteria.md`).
  Problemi aperti dello schermo: `docs/schermo.md`.
  `Camera.cpp` è la pagina Camera (dalla 0.8.0, specifica in `docs/camera.md`): lettura
  dello `screen.ini` e composizione, provabili sull'host; tasti, lente montata (NVS
  `camLens`) e refresh in `main.cpp` (`cameraPress`, `cameraUpdate`). Il mattebox lo
  compone con stato e pezzi della schermata filtri (`filters::drawList`, `drawTile`,
  `preview`). `Ini.h` ha la lettura comune dei due `screen.ini`.
  Giochi nascosti (dalla 0.7.0), dalla schermata Bluetooth: A B C D in fila la
  Carrellata (`Dolly.cpp`: dolly sulla seconda casella, in testa il binario appena
  posato), D C B A Magliner Madness (`Magliner.cpp`: tre corsie, ostacoli che
  scendono); parti comuni in `Arcade.cpp`, tempi e tasti in `main.cpp` (`arcade*`).
  Pannello acceso durante la partita, uscita da soli dopo 30 s senza tasti: fuori
  dal gioco i consumi non devono cambiare. Per ora mostrano in alto passo e durata
  degli aggiornamenti e Y cambia la velocità (prove). Il simulatore non li ha.
- `companion/index.html` — configuratore web a file singolo: lens chart e filtri
  generati in automatico più schede manuali (lista, note, lente singola, immagine: tipo interno `patch`);
  esporta uno zip di BMP 1 bit o manda gli stessi file all'X3 via Web Bluetooth
  (`bleSend`; `bleGet` riprende il progetto dall'X3). Niente dipendenze esterne: JSZip
  3.10.1 e i font Inter sono nel repo (l'app iOS la usa offline). `i18n.js` ha il dizionario italiano→inglese (`I18N_EN`,
  chiave = frase italiana del sorgente): `h()` traduce da sé testi e attributi che
  sono una chiave esatta, le frasi con valori passano da `t('… {} …', x)`, le
  scritte sulle card da `tc()`; `?i18n=check` segnala in console le chiavi
  mancanti. Legge
  `../data/*.json`, quindi in locale va servito dalla radice del repo; su Pages
  `companion/` è la radice del sito, con `data/` accanto (il workflow toglie il `../`),
  e i vecchi indirizzi sotto `companion/` rimandano lì (il sito lo prepara
  `scripts/build-site.sh`, anche in locale). Ha un
  **simulatore** (`simPress`/`renderSim`, solo da computer: sotto 700 px è nascosto) con tasti, rotazione, blocco e power:
  è la specifica di comportamento per il firmware, e i due devono restare allineati.
  Un solo tema colore, scuro (variabili su `:root`); le copie non pubblicate
  (localhost o rete locale, anche `install/`) hanno l'accento blu invece del lime per non
  scambiarle con il sito (`:root.local`; `?sito` rimette il lime, e `telefono.mjs` lo usa). Il logo CAMTAG è sempre
  Inter 800 con spaziatura 0,08 em e la T nel verde `--accent` (`.logo-t`), come in `install/` (l'interfaccia resta nel font di sistema).
  Barra e anteprima restano fisse mentre l'editor scorre: tre colonne da 1100 px,
  due da 700 (striscia delle schermate e anteprima a sinistra), sotto i 700
  anteprima compatta in alto che si apre a tutto schermo e si richiude dalla
  freccia a sinistra della striscia (`#prevTog`, fuori dallo scorrimento come il + speculare a destra, `#addBtn`, che lo è da 1099 px in giù; `ui.prevHidden`, aperta di partenza; scorrendo giù l'editor si toglie da sola, `autoHid`, salvo sugli editor corti, e torna all'inizio dell'editor o dalla freccia), senza zoom con le dita né rimbalzo di iOS (`overscroll-behavior`); `fitStage` tiene
  anteprima e simulatore dentro lo schermo (il simulatore si scala). Nell'editor
  le sezioni richiudibili si fanno con `section()` e le spiegazioni stanno dietro
  una ⓘ (`info()`): in chiaro restano solo avvisi, stati vuoti e la riga della formattazione delle note. Le preferenze
  dell'interfaccia (sezioni aperte, orientamento, anteprima o simulatore) stanno
  nel localStorage `camtag.ui.v1`: sono del browser, non entrano in `project.json`.
  **Modalità sviluppatore**: `?dev` accende `ui.dev` (resta nel localStorage,
  `?dev=0` la spegne) e la classe `devmode` sul body mostra gli elementi
  `.dev-only`; oggi "Registro batteria", "Firmware da file…" (un `.bin`
  scelto dal computer, che poi "Aggiorna firmware" installa), Maiusc su "Scarica .bmp" (l'anteprima con quello che
  disegna l'X3, es. `off-overlay.p.bmp`) e le spunte sotto l'anteprima (`ui.devPrev`:
  capovolto, batteria scarica, in carica, USB, tasti bloccati; `drawStatusPreview`). Le funzioni che servono solo a chi prova il firmware
  vanno lì. Lo zip delle card si scarica dal menu Progetto. Il testo delle note
  accetta `*grassetto*` e `_corsivo_`, a bordo parola, spiegati in chiaro sotto il testo (`richRuns`;
  anche `**grassetto**`; il corsivo è l'Inter dritto inclinato dal browser, nel
  repo non c'è il file italic).
  Feedback: modulo Google (`FEEDBACK`, url per rispondere + campo `entry.NNN`
  "Dati tecnici" precompilato con versioni, lingue e tipo di schermo, mai dati
  personali); link discreto in fondo all'editor e nei credits, nascosto senza url.
  Contatore anonimo (`count.js`, `camtagCount`, GoatCounter in `COUNTER`, spento senza url):
  solo `install/<versione>` a installazione riuscita (USB), `update/<versione>` ad
  aggiornamento via Bluetooth riuscito, `x3/<versione>` al primo
  collegamento di un X3 per browser e le visite (`camtagVisit`: `visita/configuratore`,
  `visita/app` dall'app iOS, `visita/install`, con il solo host di provenienza);
  mai da copie locali né in modalità sviluppatore.
  Detto nei README ("Privacy"): un conteggio nuovo va scritto anche lì.
  Un progetto che arriva da fuori (localStorage, file, X3) passa sempre da `parseProject`,
  che lo controlla e lo porta alla versione di oggi prima di toccare `state`: se cambia la
  forma del progetto va aggiornata anche lei, o i progetti buoni vengono rifiutati. Uno
  salvato illeggibile resta in `camtag.project.bad` finché non lo si scarica o butta
  (`#badStore`). `save()` scrive dopo 300 ms (`flushSave` a pagina nascosta o ricaricata);
  se il localStorage è pieno lo dice `#saveFail`. Il kit ha i limiti del firmware
  (`MAX_KIT`, `MAX_ND`, da `Filters.h`): oltre, zip e invio si fermano.
  Niente `confirm()`/`alert()` del browser: alcuni browser per iPhone con Web
  Bluetooth non rendono la risposta. Si usano `ask(msg, sì)` e `say(msg)`
  (finestra `#askDlg`), e `bleAsk` dentro la finestra Bluetooth.
  La finestra Bluetooth ha in alto le azioni di tutti i giorni (importa, invia) e sotto,
  in blocchi a parte (`.usb`), "Aggiornamento" (`#bleFwRow`, via Bluetooth) e "Prima
  installazione" (USB): gli aggiornamenti non sono cosa di tutti i giorni.
  Chiudere la finestra Bluetooth (✕ o Esc) non ferma un trasferimento, lo ferma solo
  "Annulla": il pulsante Bluetooth mostra la percentuale (sul telefono al posto del
  nome, perché la barra è piena), poi ✓ o ⚠ se finisce a finestra chiusa, e la riapre
  com'è (`bleBtnLabel`, `bleUnseen`); una domanda o la conferma sui tasti dell'X3 la
  riaprono da sole (`bleShow`).
  BLE Link non apre nuove finestre: i link `target="_blank"` passano da un click
  globale che, se `window.open` non dà una finestra e la pagina resta in primo piano
  (Bluefy apre la scheda ma dà null), apre il link nella stessa scheda.
  Nei testi per l'utente si chiama sempre **configuratore web** (in inglese
  *web configurator*), mai "strumento" o "app".
- `companion/install/` — prima installazione e ripristino via USB dal browser
  (Web Serial, esptool-js 0.7.1 da jsdelivr; Chrome o Edge): i tre controlli,
  backup di 16 MB (una lettura + MD5 calcolato dal chip, `md5.js`), poi
  `firmware/camtag-factory.bin` scritto da 0x0 (è `firmware.factory.bin` della
  build: bootloader, partizioni, firmware; sovrascrive anche l'NVS) e riavvio.
  esptool-js 0.7.1 non spegne i watchdog del C3 via USB (lo fa la pagina, come
  esptool) e la sua `readFlash` è inservibile su 16 MB (c'è `readflash.js`).
  Chrome apre la porta con `PARMRK`: sul Mac ogni 0xFF in arrivo occupa due
  posti in una coda da 1024 byte che butta il resto senza errori. Per questo
  il backup va a blocchi da 64 KB, salta quelli cancellati (riconosciuti
  dall'MD5 che calcola l'X3) e legge gli altri a pacchetti da 384 byte, uno
  alla volta: non alzare questi numeri. Provato in Chrome e Brave sul Mac (22/11/2026):
  backup in 43 s, installazione in 4 s, ripristino dei 16 MB in 41 s.
  Da computer (≥1000 px) sta in uno schermo senza scorrere: due colonne (cosa sapere | passi e
  pulsanti), ripristino e registro in finestre; dal telefono mostra solo "Serve un computer".
  Testi nel dizionario di `i18n.js`. In locale: copia anche
  `firmware.factory.bin` in `companion/firmware/camtag-factory.bin`.
- `companion/manuale/` (italiano) e `companion/manual/` (inglese) — manuale
  d'uso (pulsante "Aiuto", sul telefono "?", nella lingua dell'interfaccia): `index.html` disegna
  l'X3 in SVG attorno a PNG presi dal simulatore. I PNG non si aggiornano da
  soli: se cambiano le schermate, il disegno o i tasti, rigenerali in tutte e due
  le lingue con `manuale/schermate.js` (istruzioni in testa al file) e correggi
  il testo di entrambi i manuali. Le sezioni "Preparare le card" (primi passi
  nel configuratore web, solo le basi) e Bluetooth mostrano il configuratore web
  da telefono (`phone-*.png`): se cambia la sua interfaccia, rifalli con `node companion/manuale/telefono.mjs` (Chrome headless,
  stesso progetto di prova: `manualDemoState` in `schermate.js`).
- `ios/` — app per iPhone e iPad (SwiftUI, iOS 16+): un WKWebView che apre il
  configuratore web e gli dà
  `navigator.bluetooth` (`bluetooth-polyfill.js`, iniettato prima della pagina) sopra
  CoreBluetooth (`BleBridge.swift`; scelta del dispositivo in `DevicePicker`). Copre
  solo la parte di Web Bluetooth che usa `bleSession`: se la pagina ne usa altra, va
  aggiunta lì. File scaricati → foglio di condivisione, link esterni → Safari. Nasconde
  "Prima installazione" (Web Serial, solo da computer). **Offline** (`SiteStore.swift`):
  la pagina viene sempre da una copia in Application Support, servita come
  `camtag://app/` (`SiteSchemeHandler`); con la rete, dopo l'apertura e tornando all'app
  (al massimo ogni 10 minuti), legge `manifest.json` del sito (commit e SHA-256 di ogni
  file, scritto da `scripts/build-site.sh`, che il workflow usa per preparare il sito),
  scarica solo i file cambiati, li verifica e tiene la versione accanto alla vecchia.
  Un documento usa i file della versione con cui si è aperto; `build.txt` dice sempre la
  più nuova, quindi la pagina mostra il suo riquadro "versione più nuova" (`checkBuild`)
  e si ricarica solo quando lo sceglie chi la usa. La prima apertura senza copia
  scarica e aspetta (senza rete: messaggio e Riprova). Dalla build 3 il localStorage
  dell'indirizzo https di prima passa alla copia una volta sola (`migrate`,
  `__migrate.html`). Una pagina nuova del sito entra da sola nella copia; esclusi
  `install/`, `camtag-factory.bin` e gli script del manuale. `-CamTagURL <url>` apre
  un indirizzo dalla rete senza copia (lavoro sulla pagina); `-CamTagSource <url>`
  prende la copia da un sito fatto con `build-site.sh` (prove degli aggiornamenti).
  `.xcodeproj` generato da `project.yml` (`xcodegen`), nel
  repo; il simulatore iOS non ha Bluetooth, le prove vere vanno fatte su un iPhone.
  Per provare una copia locale sull'iPhone (http va bene: il Bluetooth lo dà l'app):
  `xcrun devicectl device process launch --terminate-existing --device <id>
  it.trunkstudio.camtag -CamTagURL "http://<IP del Mac>:8766/companion/?v=$(date +%s)"`
  (il `?v=` evita la pagina in cache).
  TestFlight: su App Store Connect è "CamTag – Camera Badge" (il nome CamTag è preso;
  sull'iPhone resta CamTag), gruppo interno "Trunk" con distribuzione automatica. A ogni
  build si alza `CURRENT_PROJECT_VERSION` in `project.yml`; archivio con
  `-allowProvisioningUpdates DEVELOPMENT_TEAM=6GSH67E9TE`, poi `xcodebuild -exportArchive`
  (`method` app-store-connect, `destination` upload) va lanciato con `PATH=/usr/bin:/bin`,
  se no l'rsync di Homebrew lo fa fallire ("Copy failed").
- `data/lenses.json` — database lenti (schema in `data/README.md`), dati solo
  dalle schede dei costruttori, con la fonte per ogni lente. `mounts` = attacchi
  offerti (sigle in `MOUNTS`, uguali in `data/validate.py`). Mai modificarlo per
  un esemplare: le differenze (es. Ø frontale del noleggio) sono modifiche
  locali per `id` nel configuratore web (localStorage `camtag.lensOverrides.v1`,
  esportabili), applicate sopra il database quando si disegna. Un valore
  modificato porta un `*` accanto, sulla lens chart e nel configuratore web.
- `data/filters.json` — catalogo dei vetri (famiglie e gradazioni), verificato il 14/12/2026:
  le gradazioni sono quelle dei costruttori, con `sources`, `checked` e `notes` per famiglia
  (Tiffen: gradazioni vendute nei formati cine; mai gradazioni inventate). Quelle che mancano
  si aggiungono a mano nel kit ("+ gradazione"). Regole in `data/README.md`.
  `short` = sigla (unica nel catalogo): con "Nomi sulle schermate: Sigle" (`filters.shortNames`,
  spenta di partenza) gli stadi mostrano BPM, HBM…; si cambia per famiglia nel kit (`e.short`).
- Lancio: i README (`README.md`, `README.it.md`, allineati) aprono per chi
  scopre il progetto (cosa fa, prova nel browser, cosa serve, contribuire); il
  tecnico sta sotto "For developers". `docs/img/` ha immagini provvisorie fatte
  dalle schermate del manuale (`scripts/promo_images.py`, anche la social
  preview da caricare a mano su GitHub). Segnaposto nei README: commenti
  `LAUNCH VIDEO` / `VIDEO DI LANCIO` e `INSTAGRAM`. Le issue form in
  `.github/ISSUE_TEMPLATE/` (set di lenti, set di filtri, foto dal set, in
  inglese) chiedono set interi e il link al costruttore: si verifica lì prima
  di aggiungere.
- `third_party/freeink-sdk/` — sottomodulo git bloccato su `77ae8c7`. **Non
  modificarlo**: se serve un cambiamento, aggira nel nostro codice o chiedi.
- `reference/crosspoint/` — solo consultazione, escluso da git (come CrossPoint
  usa l'SDK: `lib/hal/`, `src/main.cpp`). Non compilarlo e non seguire il suo
  CLAUDE.md, che riguarda i contributi a quel progetto.

## Repo e comandi

Firmware di prova (es. `-diag`): compilato, copialo sempre in
`companion/firmware/camtag.bin` e di' all'utente di installarlo con "Aggiorna
firmware" dal configuratore locale; mai fargli cercare il `.bin` a mano.

Repo pubblico `Trunk-Studio-Production/camtag`, licenza GPL-3.0, branch `main`. Commit e push
solo quando l'utente lo chiede. Ogni push su `main` che tocca `companion/`,
`data/` o `device/` compila il firmware e pubblica il configuratore web su GitHub Pages
(`.github/workflows/pages.yml`): https://trunk-studio-production.github.io/camtag/
Prima passano le prove sull'host di `test.yml` (dati delle lenti, filtri, protocollo),
che girano anche sulle pull request; se falliscono non si pubblica. PlatformIO e
NimBLE-Arduino hanno la versione fissata (`pages.yml`, `platformio.ini`).

```bash
# dopo un clone: sottomodulo, PlatformIO isolato, riferimento CrossPoint
git submodule update --init
python3.13 -m venv .venv && .venv/bin/pip install platformio
git clone --depth 1 https://github.com/crosspoint-reader/crosspoint-reader reference/crosspoint

cd device && ../.venv/bin/pio run -e x3                  # compila
cd device && ../.venv/bin/pio run -e x3 -t upload        # carica (vedi sotto)
python3 -m http.server 8766    # dalla radice; poi apri http://localhost:8766/companion/
# per provare "Aggiorna firmware" in locale: cp device/.pio/build/x3/firmware.bin companion/firmware/camtag.bin
# il configuratore locale legge la versione di quel camtag.bin e la scrive su "Aggiorna firmware"
# per provare install/ in locale: cp device/.pio/build/x3/firmware.factory.bin companion/firmware/camtag-factory.bin
```

Sessioni cloud (environment su claude.ai/code): l'hook SessionStart in
`.claude/settings.json` lancia `scripts/cloud-setup.sh` (fa i passi qui sopra
e scarica i pacchetti del firmware) solo con `CLAUDE_CODE_REMOTE=true`. Nel
cloud niente X3 e niente browser integrato.

Nel browser integrato: `preview_start` con `companion` (porta 8766, dalla radice), poi
apri `/companion/`. Per prove che toccano il localStorage usa `127.0.0.1` al posto di
`localhost`: è un sito a parte e non tocca il progetto dell'utente.

Usa sempre `.venv/bin/pio`: il PlatformIO globale (6.1.5, quello di VS Code)
è troppo vecchio per la piattaforma pioarduino. `esptool` è
`~/.platformio/penv/bin/python -m esptool` (nel `.venv` non c'è).

L'X3 compare su USB (`/dev/cu.usbmodem*`) solo da acceso e sveglio. Collegato a
un computer resta sveglio (`usbHost`, che deve mancare da 3 s prima del riposo);
a riposo sente il computer sul filo dei dati e si sveglia da solo (dalla 0.4.2:
`usbHostPull`, `docs/batteria.md` "Cavo USB a riposo"). Se la porta non c'è fai
premere un tasto, o tenere il power se è spento.
`CAMTAG_DEBUG` (che oggi `x3` ha sempre) accende i messaggi e i comandi sulla
seriale. Aprire la seriale lo riavvia. Per le prove con l'utente usa
`scripts/x3-test.py` nel suo terminale (`tasti`, `versi`, `card` con le card
sopra, `filtri` con la schermata filtri, `camera` con la pagina Camera, `blocco` solo il blocco della rotazione,
`reattivita` pressioni sentite da `keyScan` (`[adc]`) contro quelle eseguite, con
gli aggiornamenti dello schermo (`[epd]`), `log` registro dal vivo, `batteria`
scarica il registro dei consumi in `misure/` e fa i conti, `usb` il cavo collegato
a riposo, dieci volte, senza aprire la seriale finché la porta non è comparsa; `--carica`):
guida passo per passo, mostra dal vivo tasti, versi, card e stato dei filtri
(righe `[filtri]` della seriale), e se l'X3 si spegne lo aspetta e rifà il passo.

## Hardware X3 (dal profilo `XTEINK_X3` in BoardConfig.h)

- ESP32-C3, ~380 KB RAM, niente PSRAM. Framebuffer 1 bpp allocato dall'SDK.
- Vetro 528×792 in verticale (area attiva 51,84 × 77,76 mm, ~259 ppi); il
  framebuffer dell'SDK è 792×528 (orizzontale), MSB-first, **1 = bianco**.
  Controller UC8253 o UC8279 secondo il lotto, rilevato all'avvio.
- Nel configuratore web i canvas si creano con `newCanvas` (software,
  `willReadFrequently`): la stessa card deve uscire uguale byte per byte, se no
  l'invio Bluetooth la rimanda. Vale nello stesso motore: Chrome e Brave sul Mac danno
  file identici, iPhone e Safari altri (il testo cambia di qualche pixel), quindi il primo
  invio da un altro tipo di dispositivo rimanda quasi tutto (misurato il 22/12/2026).
- Nel configuratore web le immagini rimpicciolite vanno ammorbidite, non
  `pixelated` (che butta via righe); i pixel veri si vedono con "Pixel 1:1".
- Disegnando per l'e-paper, righe sottili su pixel interi e spesse almeno 2 px:
  una riga da 1 px a mezzo pixel diventa grigia e la soglia a 1 bit la cancella.
- Tipografia fissa, senza opzioni: Inter, soglia del testo 128 (`FONT`,
  `TEXT_T`). Inter 4.1 è incluso in `companion/fonts/` (variabile, licenza SIL
  OFL nel file accanto) e funziona offline. Il font va caricato
  (`document.fonts.load`) prima di disegnare, altrimenti il canvas usa il font
  di riserva.
- microSD su SPI condiviso con il display; batteria 650 mAh con fuel gauge
  BQ27220; RTC DS3231; IMU QMI8658 (accelerometro + giroscopio).
- Niente touch. Posizione naturale **verticale**: in basso due bilancieri,
  A|B a sinistra e C|D a destra; X sul lato sinistro, Y sul destro, power in
  alto a destra. I 4 in basso sono su un solo ingresso analogico (uno alla
  volta): dal sonno profondo li sveglierebbe solo in parte, quindi da spento
  **accende solo il power**, e da acceso i tasti si leggono a intervalli nel
  sonno leggero.
- X3 bloccato (es. rimasto nello stub di esptool dopo un'installazione
  interrotta): RESET, poi power tenuto 3-5 s. Lo dicono la pagina `install/`, i README e i manuali ("Installare CamTag").
- Lo spegnimento porta GPIO13 basso come fa CrossPoint; l'e-paper resta visibile.
  Sull'X3 GPIO13 basso **stacca la batteria** (misurato: dopo lo spento il
  chip riparte da alimentazione tornata, con l'orologio a zero), al contrario
  di quanto dice il profilo dell'SDK. Con la batteria staccata non consuma,
  ma nessun timer può svegliarlo: per questo lo spento tiene GPIO13 alto fino
  al passaggio al bianco e lo abbassa solo dopo (`sleepOff`, che non usa
  `powerDownRailsForSleep` finché serve il timer). A riposo GPIO13 non si tocca.
  In quei tre giorni le periferiche restano alimentate: i comandi del bus vanno
  tenuti fermi (`holdBus`, liberati all'avvio da `releaseBus`), e un tocco breve
  del power deve tornare a dormire **prima** di `selectXteinkDevice()`, la cui
  sonda dà un impulso di RESET al pannello e lo toglie dal sonno profondo.
- Nel sonno leggero il framework isola i pin: le uscite che devono restare
  ferme vanno escluse (`keepOutputsInRest`).
- Dopo ogni aggiornamento il pannello va spento (`displayBuffer(…, true)`) e,
  4 s dopo l'ultimo (`DISPLAY_SLEEP_MS`), il controller va in sonno profondo
  (`sleepDisplay`; `wakeDisplay` in `canvas()` lo risveglia e svuota il
  framebuffer): solo spento, in un paio di minuti affiora il negativo delle
  schermate precedenti (`docs/schermo.md`; risolto così dalla 0.2.4, confermato).

## Formato card

- `/camtag/NN_nome.bmp` orizzontale 792×528, `/camtag/NN_nome.p.bmp` verticale
  528×792. BMP 1 bit non compresso, palette 0 = nero, 1 = bianco. Ordine = nome.
- Nomi riservati: `NN_lenschart[-2…]` (pagine da 11 lenti al massimo) e `NN_filters`.
- Tipo della card (`navType`, uguale nel firmware): la parola dopo `NN_` fino al
  primo `_` o `-`; `lenschart` vale `lens`. Le schede manuali si chiamano
  `NN_<tipo>_<titolo>` (`lens`, `notes`, `list`, `patch`); un nome fatto a mano
  è un tipo a sé, salvo che la parola coincida. Una scheda immagine (`patch`) vuota non si
  esporta (niente avviso: nell'anteprima resta il segnaposto). Immagine a tutto schermo nei due
  versi: quadrato 792×792 con Riempi (centro 528×528 sempre visibile, angoli da 132 mai);
  lo dicono la ⓘ e il modello scaricabile (`squareTemplate`); per lo sfondo di Spento il modello
  porta sopra `drawOffOverlay` dei due versi, blu l'orizzontale e arancione il verticale. L'esportazione (`exportPlan`,
  `cardOrder`) mette i tipi di fila (liste e note, se il tipo ha più pagine,
  portano "2/3" in alto a destra come la lens chart: `cardPage`): lenti (lens chart, poi schede lente),
  `filters`, `filterlist`, poi gli altri nell'ordine della lista; ↑↓ spostano
  la scheda nel suo tipo e, dal capo, il tipo intero. Una scheda lente sta dopo
  `c.lensAt` pagine della lens chart (senza: dopo tutte; `lensSeq`), e ↑↓ la spostano
  anche tra le pagine; nella lista sta subito sotto la Lens chart, con il posto.
- `NN_filterlist` (facoltativa, `state.auto.filterlist`, accesa nei progetti nuovi; in quelli di prima, se manca, spenta):
  elenco di tutti i vetri a disposizione (ND del kit, diottrie intere e split,
  famiglie con le gradazioni; le coppie di ND no), generato da `filterListRows`.
  Nome e gradazioni affiancati se ogni riga sta su una linea, se no nome sopra
  e gradazioni a 0,7 della sua misura (`VAL_STACK`);
  a capo solo se il testo cresce di oltre il 25%, in parti uguali (3 + 2).
  Nel configuratore web ha lo stesso editor dei filtri (`filtersEditor(ed, true)`).
  Per il firmware è una card qualsiasi.
- `/camtag/off.bmp`, `off.p.bmp` (facoltativa): schermata di spento, fuori dal
  giro delle pagine. Nel configuratore web la compone la pagina "Spento" (`state.off`:
  immagine di sfondo e scritta, `renderOff`), o è una scheda manuale con
  "Schermata di spento" accesa (`c.off`, una sola; `offCard`), che la sostituisce:
  esce dal suo tipo e diventa la voce Spento in fondo alla lista (`sel` resta
  `off`), con in cima etichette dei tasti e nome CAMTAG; spegnendola torna al suo
  posto. Senza nessuna delle due non si esporta. Il firmware ci disegna sopra il nome,
  una fascia in basso, la batteria e le etichette dei tasti (`drawOff`; nello
  configuratore web `drawOffOverlay`, con il font 5x7 del firmware copiato in `TINY`).
- `/camtag/settings.ini`: `keys=0|1` etichette dei tasti, `off.logo=0|1` nome
  CAMTAG da spento (al centro senza `off.bmp`, se no in un riquadro in alto),
  `dark=0|1` tema scuro (dalla 0.10.0, `DARK_FW`; `state.dark`, menu Progetto): i file
  restano chiari e inverte tutto l'SDK (`setInverted`), salvo il bianco dopo 72 h; nel
  configuratore web `darkCanvas`, a fine disegno. Le immagini caricate restano normali: nel
  file vanno già in negativo (`keepImage`), con lo sfondo attorno nero. Così anche le barre
  del titolo e la didascalia (`darkBar`): restano nere, con una riga bianca da 6 px verso la pagina;
  `lang=en|it` lingua delle scritte del firmware (solo se scelta nel configuratore web;
  il firmware la salva in NVS). Senza il file: etichette sì, nome solo senza
  `off.bmp`, lingua invariata (`loadSettings`).
- Etichette dei tasti (`kKeyTabs`/`drawKeyLabels`, nel configuratore web `KEY_TABS`,
  stesse frazioni lungo i bordi): linguette bianche con bordo nero e nome dritto
  per chi legge (A|B e C|D, X, Y, PWR, RESET, un tasto vero che però a batteria spegne soltanto: GPIO13 cade e stacca la batteria; il riavvio è RESET e poi power tenuto, e i testi lo dicono così),
  sulla schermata senza card e da spento (non sul bianco). Spigoli arrotondati solo
  verso il centro (`roundBox`); su un lato verticale un nome di più lettere (PWR e RESET
  in orizzontale) va in colonna, lettere dritte (`tabTurned`).
- Il nome CAMTAG sugli schermi del firmware (spento, senza card, lingua) è il logo:
  Inter 800 tutto nero, bitmap in `device/src/Logo.h` generata dal configuratore web
  (`logoHeader()` in console; si rigenera se cambia `logoCentered`/`LOGO_SIZE`). Da
  spento sopra un'immagine sta in una pillola, in verticale all'altezza di X e Y. La
  fascia "spento" in orizzontale sta in fondo, con la scritta accanto alla linguetta
  in basso (`offStrip`); la batteria da spento ha il fondo arrotondato come le linguette.
- La schermata senza card (`showMessage`, nel simulatore `drawMessageScreen`) ha il
  messaggio in un riquadro ben in vista al centro.
- `/camtag/project.json`: il progetto del configuratore web, inviato con le card
  (anche nello zip) e riletto con "Importa dall'X3". Il firmware lo ignora. Il
  lavoro nel browser sta solo nel localStorage: questo file è la copia che resta.
- Pagina Camera (specifica completa in `docs/camera.md`; `state.auto.camera`, `state.camera`,
  progetto v12, accesa nei progetti nuovi): nome della camera in una banda nera, lente
  montata, mattebox. Sfondo `NN_camera.bmp`/`.p.bmp` e cartella `NN_camera/` con
  `screen.ini` v1 e un pezzo `lnI` per lente (`cameraIni`, `drawLensPiece`; circa 34 KB a
  lente nei due versi). Il mattebox non ha pezzi suoi: righe degli stadi o, con soli ND
  e diottrie nel kit, i riquadri grandi, composti con i pezzi di `NN_filters/`. Per
  questo con la pagina accesa altezza delle righe e misura del testo degli stadi sono
  quelle che entrano in tutte e due le pagine (`CAM_LIST_H`, `listText` in
  `filtersLayout`). In orizzontale gli ND negli stadi hanno una misura loro, più grande
  (`ndFontSize`); in verticale quella degli altri vetri. Un bilanciere cambia la lente (in ciclo, ordine della lens chart),
  l'altro l'ND, sullo stesso bilanciere della schermata filtri (`cameraAction`); gli
  stadi mostrano subito il mattebox come sarà (`stagesPreview`, nel firmware
  `filters::preview`), lo stato vero cambia dopo `stages.settle` s fermi. Sta tra le
  lenti e i filtri, e ↑↓ nel suo editor la spostano tra i tipi di pagina (`typeOrder`,
  `state.camera.after`). Un firmware sotto la 0.8.0 (`CAMERA_FW`) mostra solo lo sfondo:
  il configuratore web avvisa prima di inviare.
- Schermata filtri (specifica completa in `docs/filtri.md`): lo sfondo ha vuoti
  i riquadri dei valori e l'area degli stadi. La cartella `NN_filters/` contiene
  `screen.ini` v3 (riquadri e area stadi per orientamento, tasti e indicazioni
  per verso `keys.<gradi>`, `hints.<gradi>`, `change.keys.<gradi>`,
  `change.hints.<gradi>`, `edit.timeout`; `edit.keys`/`edit.hints` solo per i firmware
  prima della 0.9.0; vetri `kit.*` con `kit.slots`, `kit.family`, `kit.grade`,
  `stages.count`, `stages.nd`, `stages.start`, `stages.settle`, `dio.slots`, e
  per l'ND `nd.glasses`, `nd.parts`) e i pezzi: `ndI`, `dioI` (I = passo, 0 =
  nessuno); `stN`/`stsN` colonna del numero dello stadio N, normale e
  selezionata; `fxG`/`fxsG` vetro G (indice nel kit, `n` = vuoto), normale e
  selezionato; `fxdK` il vetro ND K e `fxoI`/`fxsoI` la diottria al passo I nelle righe
  dei loro stadi. Tutti `.bmp`, con `.p.bmp` per il verticale. Una riga = `stN`
  + pezzo del vetro affiancati (`listNum` = larghezza del numero), altezza
  `listRow`; il pezzo di un vetro da due stadi è alto due righe e nella seconda
  non si disegna altro. In cima a ogni riga dopo la prima il firmware disegna
  un separatore da 2 px (nel secondo stadio di un vetro da due solo sotto il
  numero). Comporre i pezzi deve dare l'anteprima pixel per pixel (verificato,
  anche con un vetro da due stadi selezionato).
- Sulla schermata filtri il contenuto lascia libere le fasce sui lati corti
  (40 px in verticale, 64 in orizzontale) per le indicazioni dei tasti; la barra
  del titolo invece arriva ai bordi, e le indicazioni vi si disegnano sopra in
  un riquadro bianco con bordo nero.
- Bilancieri nella schermata filtri (regola unica in `rockerAction`), sempre allo stesso
  posto per chi guarda: diottria (o lente, pagina Camera) a sinistra e ND a destra; di
  lato, ND in alto. Quindi A|B è l'ND a 90° e 180°. "+" sta sempre sul capo in alto o a
  destra (a 90° e 180° è il primo tasto, A o C).
- Anche il protocollo Bluetooth (`docs/bluetooth.md`) è un contratto tra i due.
- Il formato è un contratto tra `companion/` e `device/`: se cambi uno, aggiorna
  l'altro.

## Decisioni di prodotto

- Solo X3 per ora; l'X4 è un futuro lontano.
- Lingue (inglese e italiano), tre scelte indipendenti e mai controllate tra
  loro: **X3** (scritte del firmware, NVS `lang`): al primo avvio, finché non c'è,
  chiede la lingua (`showLangChoice`: A/B inglese, C/D italiano), poi la cambia
  solo `lang=` in settings.ini; **card** (`state.lang`, nel progetto; i progetti
  di prima della v8 sono italiani); **interfaccia** del configuratore web (`uiLang`,
  in `camtag.ui.v1`; di partenza italiano se lo è il sistema, se no inglese).
  Nel configuratore web stanno tutte nel pulsante EN/IT della barra; il simulatore
  disegna le scritte del firmware nella lingua dell'X3, o in quella delle card
  con "Non cambiare".
- Decimali sulle schermate: sempre il punto (0.9), senza opzione.
- Primo avvio del configuratore web (nessun progetto nel localStorage): kit di
  esempio, Cooke S4/i 18/25/32/50/75 e Angénieux Optimo 28-76 e 45-120 in PL
  (`STARTER_LENSES`, aggiunte quando arriva il database), ND del kit e Black
  Pro-Mist completo (`freshState`), nel mattebox ND 0.3 e Black Pro-Mist 1/8;
  elenco filtri acceso, lista della crew e nota d'esempio (canali radio in grassetto, Steadicam in corsivo, per mostrare la formattazione).
- Lens chart: nell'editor le scelte che si fanno una volta (attacchi, serie, prime e
  zoom, Ø, attacco) stanno nella sezione "Layout" (`lens.layout`), chiusa di
  partenza, con il riepilogo nella riga del titolo. Focale, T, CF (close focus), Ø frontale (più piccolo, dato secondario, si può
  nascondere: `state.lensFront`). Attacco (`state.lensMount`, spento di
  partenza): come le sigle, quello principale in basso (solo la sigla, "LPL", subito dopo la prima serie che lo usa), gli
  altri accanto alla focale. L'attacco è della lente nel progetto (`l.mount`,
  `lensMount`): se la serie ne offre più d'uno lo si chiede quando la lente
  entra nel kit (`addDbLenses`), salvo che il kit abbia già una lente della
  serie con un attacco valido; si cambia con ✎. Il menu Attacco del database
  (facoltativo, `dbSearch.mount`) mostra solo le lenti che lo offrono e lo
  sceglie da solo. Nella domanda nessun attacco è evidenziato come scelto:
  quelli già nel kit sono suggeriti (verde, "PL già nel kit"). Le lenti a focale fissa si chiamano "prime"
  anche nei testi in italiano, mai "fissi". Niente
  colonna serie: in basso un riquadro con il nome per esteso del set principale
  e "Serie (SIGLA)" per le altre; la sigla piccola compare accanto alla focale
  solo sulle lenti fuori dal set principale (su tutte se non c'è). In negativo
  solo la lente "fuori dal coro" (serie diversa dal set principale o tipo
  diverso, es. l'unica macro); con un pareggio tra serie non si evidenzia per
  serie. Si può forzare per ogni lente (auto / sempre / mai). Scala del testo
  in base al numero di lenti: con poche lenti ogni lente va su due righe grandi
  (focale sopra, sotto i valori: in orizzontale l'etichetta sta accanto al
  valore a 0,45 della sua misura, `LABEL`; in verticale, piccola, sopra), con
  tante torna la tabella; la misura è unica per tutte le pagine. La focale
  di un prime è sempre il testo più grande: T e CF stanno a 0,8 della sua misura
  (`VAL`), e in tabella le colonne prendono la larghezza del contenuto.
  Eccezione per gli zoom: la loro escursione può scendere fino a 0,6 della
  focale dei prime (`ZOOM`), così non rimpicciolisce tutta la tabella.
  In orizzontale la tabella si divide in due affiancate (prima metà a sinistra)
  quando la focale cresce almeno del 20% (`TWO_COLS_GAIN`): in pratica da 6
  lenti. Le pagine restano da 11 lenti in entrambi gli orientamenti.
  Gruppi di pagine (`lensGroups`), ognuno una lens chart a sé con le sue
  misure, la sua legenda e le sue lenti in negativo, su tre livelli uno dentro
  l'altro. Prima "Attacchi su pagine separate" (`state.lensByMount`, spento di
  partenza; `mountSplit`: vale solo con più di un attacco): un gruppo per
  attacco dal più numeroso, le lenti senza attacco in fondo (con un avviso
  nell'editor), così le pagine di una macchina da presa restano di fila.
  L'attacco del gruppo sta nella barra del titolo, in un riquadro bianco prima
  del numero di pagina, e "Mostra l'attacco" sparisce perché sarebbe un
  doppione. Poi per serie ("Serie":
  Insieme / Una per serie, dalla più numerosa / Principale a parte, il set
  principale e poi le altre mescolate; `state.lensSeries` = mix/each/main),
  poi dentro ognuno "Prime e zoom su pagine separate" (`state.lensSplit`).
  Distanze (`state.distUnit`: m, ft o tutte e due, nel Layout): il CF si salva sempre in
  metri (`mod_m`), si mostra con `distText` (piedi e pollici, 2'6", arrotondati al pollice;
  etichetta "CF ft" / "CF m/ft") e i campi del CF leggono anche piedi e pollici
  (`parseDistance`: 1'6", 1.5ft, 18in, 45 cm; un numero solo è in piedi se l'unità è ft).
  Il CF della scheda lente è testo libero: se è una distanza segue l'unità.
  Ordine per focale (minima per gli zoom); "Zoom in fondo, dopo i prime"
  (`state.zoomsLast`, in `sortedLenses`) li mette dopo i prime sulla stessa
  lens chart (accesa di partenza), ed è nascosta quando le pagine sono separate.
- "Impostazioni camera" nel menu Aggiungi (`TEMPLATES`): una Lista con le voci già scritte e i
  valori vuoti (niente esempi, che sul set sembrerebbero veri). Senza ND (sta nei filtri) né
  diaframma (cambia a ogni inquadratura).
- Stampa / PDF (`printDialog`, `PRINT`, `printLayout`, `renderPrint`; menu Progetto): solo la
  lens chart, con la stampa del browser, verticale di partenza (`ui.print`), nella lingua delle
  card. Sempre divisa per serie, senza limite di 11 righe né sigle né negativo; poche lenti =
  righe alte e colonna Note, tante = più colonne e più fogli, senza spezzare le serie. I
  fogli entrano sia in A4 sia in Letter, senza chiedere il formato. Nascosta nell'app iOS
  (riconosciuta da `messageHandlers.camtagBle`). La nota della
  lente (✎, `lensNote`) esce solo qui, mai sull'X3: nella colonna Note o in piccolo sotto la
  riga. È il posto dei numeri di serie, che non hanno un campo loro.
- ND e diottrie: +/− sul dispositivo, scorrendo solo i valori del kit scelto
  nel configuratore web. Nella scala dell'ND entrano anche i totali fatti con
  **due vetri** spuntati nel configuratore web (`ndCombos`, `ndComboList`: mai un
  totale che il kit ha già, coppia con il vetro più denso, che va nello stadio
  1); gli stadi si riordinano solo con ND e diottria fermi da 2 s (`simSettle`). Si
  mostra solo il formato ND scelto (0,9 / 3 stop / ND8). Ogni vetro ND ha il suo
  tipo (`filters.nd` = `{ v, t }`, t = ND, IRND o FSND; `ndTypes` le file aperte
  nell'editor; dalla v11 del progetto): con più tipi i valori portano il tipo
  (`ndLabel`, "IRND 0.9"), la scala va per densità e poi per tipo, le coppie solo
  tra vetri dello stesso tipo. Senza ND nel kit la schermata filtri non ha il
  riquadro ND (niente `land.nd`/`port.nd`, il firmware lo accetta dalla 0.7.1).
- Gli altri vetri (diffusione, polarizzatori, colore…) seguono il mattebox
  (`docs/filtri.md`): un **kit** di vetri, uno per tipo, e da 1 a 6 **stadi**
  (`MAX_STAGES`; nel configuratore web il selettore mostra 1–3 e un `+`,
  `BOX_STAGES`, che apre anche 4, 5 e 6)
  numerati da 1 = lato lente; ogni stadio ha un vetro o è vuoto (`—`), e un
  vetro sta in un posto solo. Non esiste "montato": la schermata mostra sempre
  tutti gli stadi sotto ND e diottria. Un vetro occupa uno stadio, o due se la
  famiglia è segnata così nel kit (`e.slots`; la casella c'è solo per i vetri
  personalizzati e per quelli con `twoSlots` nel catalogo, oggi nessuno: il Rota Pola ne occupa uno, `canTwoSlots`): sulla schermata è una casella alta due righe. **L'ND, quando c'è,
  occupa i primi stadi** (uno, o due per una coppia) **e la diottria sta subito
  davanti all'ultimo vetro** (o all'ND; da sola negli stadi 1 e 2), davanti a
  tutto ma non per forza negli ultimi stadi (`dioStart`; due, o uno se segnata:
  `dioSlots`); gli stadi davanti a lei restano vuoti. I vetri lasciano sempre in
  fondo il posto per la diottria. Le righe dell'ND non si selezionano; quella
  della diottria sì, se può avanzare: un vetro messo lì la spinge avanti
  (`c.insert`, pezzi `fxsoI`). Se insieme non entrano, la diottria resta solo nel
  riquadro grande (`stageRange`). Una regola sola rimette a posto i vetri
  (`fitStages`): restano in ordine, scalano verso il fronte per l'ND e verso la
  lente per la diottria chiudendo i vuoti solo quanto serve, e se non c'è posto
  escono i più avanti; quando l'ND libera stadi tornano indietro di altrettanti
  verso la lente. Il simulatore tiene il suo
  stato (`sim.nd`, `sim.dio`, `sim.stages`) separato dai valori di partenza. Sul dispositivo si cambiano in
  **cambio filtri** (dalla 0.9.0, `change*` nel simulatore e in `Filters.cpp`), uguale su
  Filtri e Camera: tieni A, B, C o D; i tasti diventano stadio, filtro, − e +, sempre in
  quest'ordine per chi guarda. La diottria lì è un filtro come gli altri; l'ND no. Ogni
  pressione riparte dal mattebox di quando si è scelto lo stadio, così passare per un
  valore non sposta nulla. Si chiude con X, Y, un tasto tenuto o dopo 5 s. Selezione in
  negativo; senza stadi va in negativo il riquadro della diottria (`kSelTile`).
  Nei testi si dice "filtro", non "famiglia".
- Energia (`docs/batteria.md`): per chi lo usa gli stati sono due. **Acceso**
  mostra le card e sente i tasti in ogni momento: dopo 5 s senza tocchi va a
  riposo (sonno leggero, tasti letti ogni 25 ms, verso ogni secondo) senza che
  da fuori cambi nulla. **Spento** mostra la schermata di
  spento con la fascia "SPENTO - TIENI POWER PER ACCENDERE", e dopo 72 h il
  bianco con la sola fascia (fino ad allora il chip resta alimentato nel sonno
  leggero del riposo, senza tasti né verso, `offRest`: il sonno profondo dava a
  caso 1,3 o 5 mA; il power tenuto riavvia il chip acceso; poi sonno profondo e la
  batteria si stacca; `x3-test.py batteria --bianco N` accorcia l'attesa per provarlo). Power tenuto 1 s spegne e accende. Si spegne da
  solo dopo 24 h senza tasti e a batteria scarica (sotto 3,3 V, con l'avviso).
  Niente segni di "pausa" sulle card: se mostra una card, risponde.
- Stato del cavo sulle card (`drawStatus`, in alto a destra nel verso del
  contenuto, sotto il lucchetto se lo toccherebbe): batteria (sotto il 20% o in
  carica), fulmine in carica (corrente del gauge > `CHARGE_MIN_MA`), linguetta
  "USB" se un computer la riconosce (`usbHost`). L'X3 non ha un pin del cavo: su
  un caricatore a batteria piena non si vede nulla. Si ridisegna (`pollUsb`)
  dopo due letture uguali a 1 s; a riposo sveglia la carica che comincia o
  finisce. Non nel simulatore, che non mostra la batteria.
- **Power breve = tasti bloccati** (`keysLocked`, `toggleKeyLock`; nel
  simulatore `sim.keyLock`): la pagina resta, A–D, X e Y non fanno nulla, la rotazione
  continua. Il segno è un lucchetto sul bordo fisico sotto il power
  (`drawLock`), come le indicazioni dei tasti: segue la rotazione del
  dispositivo, dritto per chi legge. A riposo da bloccato il chip dorme un
  secondo alla volta. Spegnendo il blocco si toglie.
- Tasti (dalla 0.5.0): X (precedente) e Y (successivo) cambiano **tipo** in
  ciclo, sempre alla prima pagina del tipo (`stepType`). Filtri e Camera: vedi
  Bilancieri. Altrove A–D sfogliano solo le pagine del tipo, in
  ciclo; i due tasti di un bilanciere fanno lo stesso, avanza quello a destra o
  in basso per chi guarda, arretra quello a sinistra o in alto (`lensPageDir`,
  `stepPage`). Con una pagina sola non fanno nulla. Y tenuto =
  blocco rotazione. X tenuto = ricezione via Bluetooth (X o Y escono). La
  pressione breve si legge al rilascio; quella lunga (0,8 s, anche A–D per il
  cambio filtri) scatta allo scadere del tempo con il tasto ancora giù, e il
  rilascio che segue non conta (`holdFired` nel firmware, `simDown`/`simUp`).
  Nel firmware i tasti A–D, X e Y li legge `keyScan` (compito a parte, ogni 5 ms, anche
  durante gli aggiornamenti dello schermo) in una coda con l'ora: una pressione
  fatta mentre lo schermo si aggiorna si esegue dopo, breve o lunga secondo la
  durata vera. ADC condiviso con `input.update()` (power) sotto `adcLock`.
- Indicazioni dei tasti a schermo solo dove servono (filtri), disegnate dal
  firmware sul bordo fisico dei tasti, così seguono la rotazione. La rotazione
  bloccata ferma tutto: contenuto, indicazioni e funzione dei bilancieri (filtri
  e lens chart) restano quelli del verso bloccato (`simContentRot`; nel firmware
  `rotation`, mentre `physical` è la posizione vera): chi monta l'X3 a testa in
  giù vuole vedere tutto a testa in giù. Sbloccando il contenuto raggiunge
  subito la posizione vera.
- Refresh della schermata filtri: veloce (`FAST_REFRESH`, solo i pezzi
  cambiati) per ND, diottria e cambio filtri; mezzo dopo `stages.settle` s fermi
  (riordino degli stadi), sempre se a schermo restano ombre dei veloci
  (`fastShadow`); completo alla chiusura del cambio filtri.

## Regole

- Unità di misura sempre minuscole ("CF m", "Ø mm"), anche nelle etichette
  in maiuscolo: mai passare le unità a `toUpperCase()`.
- Firmware piccolo: niente allocazioni grandi o librerie nuove senza motivo.
  `Canvas` disegna in coordinate logiche; la rotazione la gestisce lui.
- Dopo una modifica al firmware: compila. Se tocchi `Canvas`, `Filters`, `Camera` o
  l'esportazione di filtri e pagina Camera: `device/test/filters_test.sh` (stub di
  `SdFat.h`, confronto pixel per pixel con le anteprime del configuratore web, anche
  per la pagina Camera: `camera_test.cpp`; se cambia l'esportazione rigenera
  `filters_fixture.zip` con `filters_fixture.js`).
  Per il protocollo Bluetooth: `device/test/upload_proto_test.cpp` (comando in `docs/bluetooth.md`).
- Dopo una modifica al configuratore web: aprilo nel browser integrato e
  controlla l'anteprima; verifica che i BMP esportati abbiano le dimensioni giuste.
- **Mai caricare firmware su un X3 nuovo senza i tre controlli del README**
  (per sviluppatori, "Installare dal terminale": compare sulla USB,
  `get-security-info` pulito, flash letta due volte uguale, o una volta e
  uguale all'MD5 calcolato dal chip come fa `companion/install/`; la lettura è
  anche il backup). Un'unità con la USB bloccata può restare inutilizzabile: se un
  controllo non passa, fermati. Il README deve dire sempre chiaro che il
  caricamento è a rischio di chi lo fa; a chi usa CamTag consiglia solo la
  pagina di installazione ("Installare CamTag"), il terminale sta tra gli sviluppatori.
  Il caricamento lo fa l'utente, o lo fai tu solo se lo chiede esplicitamente.

## Manutenzione di questo file

Lo aggiorna Claude, senza aspettare che glielo si chieda: a fine lavoro, se è
cambiato qualcosa qui sopra (struttura, comandi, formato, decisioni, taratura),
correggilo. Tienilo corto: solo ciò che non si ricava dal codice; togli ciò che
non è più vero invece di aggiungere note.

## Da tarare sull'hardware (aperto)

Firmware 0.10.0 (tema scuro): provato dall'utente sull'X3, tutto ok (26/12/2026). Resta da
vedere il bianco dopo 72 h da spento partendo dal tema scuro.

Firmware 0.9.0 (cambio filtri su Filtri e Camera): provato dall'utente sull'X3, tutto ok
(24/12/2026). Sull'host `filters_test.sh` lo confronta con il simulatore pressione per
pressione. La parte nuova di `x3-test.py` (cambio filtri) non è mai girata con l'X3.

Firmware 0.7.2, provato sull'X3 via USB (22/12/2026, firmware di prova): `/camtag` torna
all'avvio sia da `/camtag.old` sia da `/camtag.new` (`recoverCards`, 97 file identici); con
una card illeggibile un cambio del cavo (simulato) la ridisegna una volta sola. Invio
Bluetooth riuscito: 1434 KB in 86 s, poi 28 file su 119.

Provati sull'X3: ricezione Bluetooth dal Mac (1,1 MB in ~40 s) e "Importa dall'X3",
aggiornamento del firmware via Bluetooth (864 KB in 26 s; il nuovo parte in prova,
`stato 1`, e si conferma: il bootloader ha il rollback), tutto anche da iPhone con
BLE Link e Bluefy (utilizzabili tutti e due), card vere, X/Y per tipo e A–D
dentro il tipo (0.5.0), rotazione (soglie confermate in giorni d'uso) e blocco,
niente ghosting con `FULL_REFRESH_EVERY` = 6, bilancieri della lens chart nei 4 versi,
grafica della 0.5.2 (logo, linguette, schermata di spento; 23/11/2026). Tasti, assi IMU e verso dello schermo sono tarati sull'X3 (`kKeyA`…`kKeyD`, `kKeyX`, `kKeyY`,
`kImuSwapXY`, `kImuSignX`, `kImuSignY`, `kQuarterTurns` in `device/src/main.cpp`:
la posizione naturale è `Canvas::ROT_270`).

- Bluetooth dal Mac Studio: ogni tanto il Mac serve l'X3 un solo scambio ogni 3 s, per
  un minuto o due (prove del 24/11/2026 in `docs/bluetooth.md`: indicano il Mac e
  i suoi altri dispositivi Bluetooth; non dipende dal firmware né dal
  configuratore, locale o pubblicato). Il configuratore web lo dice dopo 4 s
  senza risposta a `HELLO` o senza `ACK` in un invio (`BLE.slowMs`). Riavviare
  il Mac non cambia nulla (3 lenti su 38); da iPhone con BLE Link 0 su 80, e
  l'indagine è ferma lì (nota nei README). Dal MacBook Pro, in molti
  trasferimenti, mai visto. Con macOS 27 sul Mac Studio non è cambiato nulla
  (23/12/2026): indagine chiusa, caso isolato di quel Mac, basta riprovare. Non riaprirla
  senza un secondo dispositivo che lo faccia.
- App iOS: invio delle card e aggiornamento del firmware provati con l'X3, sempre ok
  (23/12/2026). Android mai provato.
- Cavo USB collegato a riposo (0.4.2): provato sull'X3 con `x3-test.py usb`
  (22/11/2026, batteria piena, attraverso hub: 9 su 10 entro 10 s, porta in
  2,6-6,7 s, nessuna lettura sbagliata). Un hub senza computer si legge come un computer: lì
  valgono le riprove (1 minuto, poi ogni 2). Manca un registro per vedere
  che il riposo resti a 2,1 mA. In `docs/schermo.md` resta da confermare il riposo che
  scattava con la USB collegata.
- Energia, provato sull'X3 (20/11/2026): riposo con tasti e rotazione, blocco
  dei tasti, spento e riaccensione con il power tenuto (prima e dopo il
  bianco), passaggio al bianco, registro. Il gauge ha già 642 mAh; la batteria
  si carica fino a circa 4,35 V e la ricarica si ferma da sola a piena.
  Misurati (21-22/11/2026, 39 h di registro): 25 mA da sveglio, 2,1 mA a
  riposo (12,6 giorni), 1,8 mA a riposo con i tasti bloccati (14,9 giorni),
  circa 10 mA con un uso vero; nessun riavvio da solo né risveglio inutile.
  Spento prima del bianco nel sonno profondo (fino alla 0.5.11): a caso 1,3 o
  5 mA a ogni spegnimento; sei diagnosi sull'X3 (24/11/2026: IMU, pannello,
  microSD anche tolta, MISO, pin liberi, CS della flash) non hanno trovato la
  causa. La 0.6.0 lo fa nel sonno leggero (`offRest`): provata una notte
  (25/11/2026: 1,8 mA stabili, tocchi brevi e riaccensione ok; confermata il 26/11, altre 23 h); `OFF_BLANK_S`
  resta 72 h (25/11). Il bianco è arrivato in uso vero (registro del 12/12/2026: 71,9 h
  di spento leggero a 1,7 mA, poi batteria staccata, tensione ferma a 3,69 V fino alla
  USB; schermo bianco con la sola fascia, confermato). Tutto in fondo a `docs/batteria.md`.
- Pagina Camera: tasti e refresh provati sull'X3 con la 0.9.0. Da provare: lente ricordata
  dopo lo spento, tempi dell'invio con il kit grande (`x3-test.py camera`).
- Schermata filtri: provata sull'X3 (bilancieri, indicazioni, riordino,
  ombra tolta dal mezzo refresh, blocco che ferma tutto).
