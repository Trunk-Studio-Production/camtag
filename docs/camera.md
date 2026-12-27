# Camera: nome, lente montata e mattebox

Specifica della pagina Camera. Vale per il configuratore web (`companion/`), per il
simulatore e per il firmware (`device/`), che devono restare allineati.

Dal firmware 0.8.0 e dal progetto v12. Provata sull'host
(`device/test/camera_test.cpp`) e sull'X3 con la 0.9.0 (24/12/2026); da provare la lente
ricordata dopo lo spento e i tempi dell'invio con un kit grande.

## Concetti

La pagina dice com'è fatta questa camera adesso, a chi la guarda e a chi ci lavora.

- **Nome della camera**: un testo libero scritto nel configuratore web ("CAM A",
  "CAM B"), in grande.
- **Lente montata**: una delle lenti del kit, con i suoi dati. Si cambia sull'X3 con i
  tasti; l'X3 la ricorda.
- **Mattebox**: gli stadi della schermata filtri (`docs/filtri.md`), con lo stesso stato:
  ND, vetri, diottria. Le due pagine leggono lo stesso stato e non possono contraddirsi.

È una pagina sola, di tipo `camera`. Da qui si cambiano la lente e l'ND, le due cose che
cambiano più spesso; diottria e altri vetri con il cambio filtri, tenendo un tasto.

## Schermata sul dispositivo

- **Banda nera con il nome**, fino ai bordi come i titoli delle altre pagine, a tutta
  larghezza nei due versi. Il nome si rimpicciolisce da solo se è lungo.
- **Lente**: la serie in piccolo, la focale grande (l'escursione per uno zoom), poi T, CF
  e Ø frontale. Segue le scelte della lens chart: unità delle distanze, Ø frontale sì o
  no, attacco accanto alla serie se "Mostra l'attacco" è acceso, `*` sui valori
  modificati. Dentro il suo riquadro ogni lente prende la disposizione che dà la focale
  più grande: valori accanto alla focale, o sotto.
- **Mattebox**, come lo mostra la schermata filtri. In verticale sta sotto la lente,
  staccato da una fascia vuota e da un filo spesso (6 px); in orizzontale a destra della
  lente, diviso da un filo verticale.
  - **Con altri vetri nel kit**: le righe degli stadi, una per stadio. Non c'è un
    riquadro dell'ND: l'ND si legge nella sua riga. Una coppia di ND occupa due righe e
    il totale non è scritto.
  - **Con soli ND e diottrie** (la schermata filtri non ha stadi): i riquadri grandi di
    ND e diottria, con la loro etichetta, gli stessi della schermata filtri. Qui una
    coppia di ND mostra il totale. La diottria si cambia con il cambio filtri.
- Senza schermata filtri nel progetto, o con il kit dei filtri vuoto, il mattebox non
  c'è e la lente prende tutto lo spazio.
- Batteria, USB, lucchetto e indicazioni dei tasti si disegnano sopra, come nelle altre
  pagine.

## Tasti

- **Un bilanciere cambia la lente, l'altro l'ND.** L'ND sta sullo stesso bilanciere
  della schermata filtri in ogni verso; la lente prende quello che là è della diottria.

  | Verso | A | B | C | D |
  |---|---|---|---|---|
  | 0° (naturale) | lente − | lente + | ND − | ND + |
  | 90° | ND + | ND − | lente + | lente − |
  | 180° | ND + | ND − | lente + | lente − |
  | 270° | lente − | lente + | ND − | ND + |

  "+" sta sempre sul capo in alto o a destra per chi guarda.
- **Lente**: "+" è la lente successiva nell'ordine della lens chart (pagina dopo pagina),
  "−" la precedente, in ciclo. Con una lente sola non fanno nulla.
- **ND**: scorre la scala della schermata filtri e si ferma ai capi.
- Senza ND nel kit, o senza schermata filtri, tutti e due i bilancieri cambiano la lente.
- X e Y cambiano tipo di pagina come sempre; Y tenuto blocca la rotazione, X tenuto apre
  la ricezione Bluetooth.
- **A, B, C o D tenuti** aprono il cambio filtri (dalla 0.9.0), uguale a quello della
  schermata filtri: `docs/filtri.md`, "Cambio filtri". Senza mattebox sulla pagina valgono
  come una pressione breve, al rilascio.
- Con la rotazione bloccata contenuto, indicazioni e funzione dei bilancieri restano
  quelli del verso bloccato. Con i tasti bloccati A–D non fanno nulla.
- Indicazioni dei tasti sul bordo fisico, come nei filtri, al massimo 4 caratteri:
  `-MM` e `+MM` per la lente, `-ND` e `+ND` per l'ND.

Con i riquadri grandi il valore dell'ND cambia al tocco, come nella schermata filtri:
non ci sono stadi da riordinare.

### Gli stadi rispondono subito

Nella schermata filtri gli stadi si riordinano quando i valori restano fermi per
`stages.settle` secondi, e intanto il riquadro grande dell'ND mostra il valore nuovo. Qui
il riquadro non c'è, quindi a ogni pressione l'elenco mostra subito il mattebox **come
sarà**:

- si calcola da capo, dallo stato confermato e dall'ND appena scelto, con la stessa
  regola del riordino applicata a una copia;
- lo stato vero cambia solo dopo `stages.settle` secondi fermi, o al primo tasto che non
  è ±ND. A quel punto a schermo non cambia nulla, perché l'elenco lo mostrava già.

Così passare per un valore mentre si scorre non sposta e non toglie nulla: se un vetro
uscirebbe dagli stadi lo si vede sparire, ma tornando indietro prima della conferma
ricompare.

### Refresh

- Veloce a ogni pressione: il riquadro della lente, o l'elenco degli stadi (o il
  riquadro dell'ND).
- Mezzo dopo `stages.settle` secondi fermi, se a schermo restano ombre dei veloci.
- Completo alla chiusura del cambio filtri.

## Stato sul dispositivo

- L'X3 ricorda la lente montata, anche da spento. Se lo `screen.ini` della pagina cambia
  (un kit diverso) riparte dalla lente di partenza.
- ND, diottria e stadi sono lo stato della schermata filtri, con le sue regole.

## Configuratore web

- **Camera** è una voce della lista delle schermate, con un interruttore come le altre
  pagine generate. Accesa nei progetti nuovi; spenta in quelli salvati prima della v12.
- Editor: **nome** della camera e **lente di partenza**, scelta fra quelle del kit.
- **Posizione**: di partenza tra le lenti e i filtri, così X porta alla lens chart e Y ai
  filtri. ↑ e ↓ nell'editor la spostano di un tipo di pagina alla volta, fino a prima o
  ultima; la posizione resta nel progetto.
- Con il kit senza lenti la pagina non si esporta e l'editor lo dice.
- L'anteprima mostra la lente di partenza e gli stadi di partenza. Il simulatore tiene la
  sua lente montata, come il dispositivo, e riparte da quella di partenza quando cambia
  il kit.
- Prima di inviare a un X3 con un firmware più vecchio della 0.8.0 il configuratore web
  avvisa: quell'X3 mostrerebbe la pagina con i riquadri vuoti.

## Esportazione (contratto con il firmware)

Sfondo `NN_camera.bmp` / `.p.bmp` e cartella `NN_camera/`. Lo sfondo ha la banda con il
nome e i fili; sono vuoti il riquadro della lente e l'area degli stadi.

`screen.ini` (versione 1, prima riga `# camtag screen v1`):

- `type=camera`.
- `lens.count`: lenti del kit, da 1 a 99, nell'ordine in cui si scorrono.
  `lens.labels`: le focali, solo per il registro sulla seriale. `lens.start`: lente di
  partenza (indice da 0).
- `<verso>.lens` (x, y, larghezza, altezza): il riquadro della lente, per `land` e `port`.
- `<verso>.list` (x, y, larghezza): dove cominciano gli stadi e quanto sono larghi.
  Manca se la pagina non li mostra.
- `<verso>.nd`, `<verso>.dio` (x, y): dove vanno i riquadri grandi di ND e diottria,
  quando la pagina mostra quelli al posto degli stadi.
- `keys.<gradi>` e `hints.<gradi>` per 0, 90, 180 e 270, come nei filtri: ruoli `lens` e
  `nd` con il segno (`A:lens-|B:lens+|C:nd-|D:nd+`) e testo delle indicazioni.

Pezzi, tutti `.bmp` con `.p.bmp` per il verticale:

- `lnI`: la lente I (da 0), grande quanto `<verso>.lens`.

Il mattebox non ha pezzi propri: il firmware lo compone con quelli di `NN_filters/` e
con il suo `screen.ini`.

- **Stadi** (`stN`, `fxG`, `fxdK`, `fxoI`), a partire da `<verso>.list`. Altezza delle
  righe (`listRow`), colonna del numero (`listNum`) e misura del testo **sono uguali
  nelle due pagine**: il configuratore web le calcola una volta sola, con l'altezza di
  riga e la misura del testo che entrano in tutte e due. Con la pagina Camera spenta la
  schermata filtri resta com'è; con la pagina accesa le sue righe possono essere più
  basse quando gli stadi sono tanti (con 6 stadi in orizzontale, 66 px invece di 73).
  Di solito anche la larghezza è la stessa. Quando l'elenco della schermata filtri è più
  largo (in orizzontale, senza ND né diottrie nel kit, occupa tutta la pagina), la
  pagina Camera disegna gli stessi pezzi tagliati alla larghezza di `<verso>.list`: a
  destra del testo c'è solo bianco.
- **Riquadri grandi** (`ndI`, `dioI`), a partire da `<verso>.nd` e `<verso>.dio`, con le
  misure che hanno nella schermata filtri. Etichette e fili sono nello sfondo.

Comporre sfondo e pezzi deve dare l'anteprima del configuratore web pixel per pixel.

Il protocollo Bluetooth non cambia. Un firmware più vecchio della 0.8.0 tratta
`NN_camera` come una card qualsiasi e mostra solo lo sfondo.

## Fuori da questa versione

- Il nome è del progetto: due camere con lo stesso kit hanno due progetti che
  differiscono di una parola. Sceglierlo sull'X3 è un passo successivo.
- In orizzontale la lente sta in mezza larghezza, e il testo degli stadi (ND esclusi,
  vedi `docs/filtri.md`) ha una misura sola per tutto il kit: con un nome lungo gli altri
  vetri si leggono piccoli.
- Non c'è lo stato "nessuna lente".
