# Filtri: ND, diottria e stadi del mattebox

Specifica della schermata filtri. Vale per il configuratore web (`companion/`), per
il simulatore e per il firmware (`device/`), che devono restare allineati.

## Concetti

- **ND**: un valore solo, quello totale davanti alla lente. Si scorre fra i
  valori del kit ND e le coppie scelte (vedi sotto), nel formato scelto
  (densità, stop o fattore). Ogni vetro ND ha il suo tipo (ND, IRND, FSND) e
  il kit può averne più d'uno: allora i valori portano il tipo (`IRND 0.9`),
  la scala li ordina per densità (a parità ND, IRND, FSND) e le coppie si fanno
  solo tra vetri dello stesso tipo. Senza ND nel kit la schermata non ha il suo
  riquadro: lo spazio va alla diottria, o agli stadi se manca anche lei.
- **Diottria**: un valore solo, fra quelli del kit diottrie (intere o split).
  Una diottria occupa di solito **due stadi**; quelle che ne occupano uno solo
  (per esempio una +1/2 a lastra) si segnano nel configuratore web.
- **Kit dei vetri**: i vetri che ci sono nella valigetta, esclusi gli ND pieni.
  Ogni voce è una famiglia con una gradazione (es. "Black Pro-Mist 1/4"), o un
  vetro senza gradazione. Uno per tipo: non ci sono doppioni. I vetri
  personalizzati possono essere segnati "2 stadi" nel kit; quelli del catalogo
  occupano uno stadio (il Rota Pola compreso, dal feedback del set).
- **Stadi**: i cassetti del mattebox, di solito da 1 a 3, numerati da
  **1 = lato lente** verso il fronte. Ogni stadio contiene un vetro del kit
  oppure è vuoto. Si arriva fino a 6, per mattebox più grandi o per un vetro
  montato fuori dal mattebox (per esempio fissato con il nastro): sono stadi
  come gli altri.

Non esiste più il concetto di "montato": un vetro è montato se sta in uno stadio.
Un vetro sta in un posto solo; uno da due stadi ne occupa due di seguito.

### Chi sta dove

- **L'ND** occupa i primi stadi, dal lato lente: uno, o due per una coppia.
- **La diottria** sta davanti a tutti gli altri vetri, subito dopo l'ultimo
  (o dopo l'ND): è sempre il vetro più lontano dalla camera, ma non per forza
  negli ultimi stadi. Senza ND e senza altri vetri occupa gli stadi 1 e 2. Due
  stadi, o uno. Gli stadi davanti alla diottria restano vuoti.
- **Gli altri vetri** stanno fra l'ND e la diottria, e lasciano sempre in fondo
  il posto per la diottria: con 4 stadi e una diottria da due, i vetri hanno al
  massimo gli stadi 1 e 2.
- Se ND e diottria insieme non entrano negli stadi (es. coppia di ND e diottria
  da due su 3 stadi), l'ND ha la precedenza: la diottria resta solo nel
  riquadro grande e i suoi stadi sono liberi per gli altri vetri.

### Quando manca posto

Una regola sola, ogni volta che ND o diottria cambiano gli stadi che occupano
(o cambia il numero di stadi, o un vetro diventa da due):

- I vetri restano nello stesso ordine e si spostano il meno possibile: chi si
  trova sotto l'ND scala verso il fronte, chi lascerebbe la diottria senza posto
  davanti scala verso la lente, e gli stadi vuoti in mezzo si chiudono solo
  quanto serve. La diottria si mette poi subito davanti all'ultimo vetro.
- Se non c'è posto per tutti, **escono i vetri più avanti** (i più lontani
  dalla lente), uno alla volta, finché gli altri entrano.
- Quando l'ND libera stadi i vetri tornano indietro verso la lente (vedi
  sotto), e la diottria con loro. Quando è la diottria a liberarli, i vetri
  restano dove sono.

### L'ND occupa lo stadio 1

- Quando l'ND c'è (valore diverso da "nessuno"), sta nello **stadio 1**: la
  riga 1 mostra l'ND con il suo tipo (es. `IRND 0,6`) e gli altri vetri hanno a
  disposizione gli stadi dal 2 in poi.
- Quando l'ND è tolto, lo stadio 1 è libero e può ospitare un altro vetro.
- Quando l'ND rientra e lo stadio 1 è occupato, i vetri **scalano di uno stadio
  verso il fronte**: il vetro dello stadio 1 passa al 2, e così via finché uno
  trova uno stadio vuoto. Se non c'è posto, esce il vetro più avanti.
- Quando l'ND è tolto, gli altri vetri **tornano indietro verso la lente** di
  tanti stadi quanti ne occupava l'ND (es. `ND 0,6 / BPM / Pola` diventa
  `BPM / Pola / —`).

### Due ND insieme

- Un totale che il kit non ha come vetro singolo si può fare con **due vetri**
  (es. kit 0,3 · 0,6 · 0,9 · 1,2 · 1,8: 1,5 = 1,2 + 0,3 e 2,1 = 1,8 + 0,3).
  Nel configuratore web si spuntano i totali voluti; solo quelli entrano nella
  scala, in ordine di densità insieme ai vetri singoli.
- Se il kit ha già quel valore come vetro singolo, la coppia non si propone.
  Se un totale si fa in più modi vale la coppia con il vetro più denso. Mai
  più di due vetri.
- Una coppia occupa gli **stadi 1 e 2**: il vetro più denso nello stadio 1.
  Gli altri vetri scalano verso il fronte con la stessa regola di sopra.
- Passando **da due ND a uno**, gli altri vetri tornano indietro di uno stadio,
  così restano accanto all'ND (es. `ND 1,2 / ND 0,3 / BPM` diventa
  `ND 1,2 / BPM / —`). È la stessa regola di quando l'ND è tolto: i vetri
  tornano indietro di tanti stadi quanti l'ND ne libera, tutti insieme, quindi
  uno stadio lasciato vuoto fra due vetri resta vuoto.
- I riquadri grandi di ND e diottria cambiano a ogni tocco. Gli stadi si
  riordinano solo quando i valori restano **fermi per 2 secondi** (o al primo
  tasto che non è ±ND o ±diottria): passare da una coppia, o da una diottria,
  mentre si scorre non sposta e non toglie nulla.

## Schermata sul dispositivo

- ND e diottria grandi, come valori principali.
- Sotto (a destra in orizzontale), una riga per stadio, sempre tutte: numero
  dello stadio, poi il vetro; `—` se lo stadio è vuoto. L'altezza delle righe
  dipende dal numero di stadi, così entrano sempre tutte senza scorrere. Il
  testo dei vetri ha una misura sola, la più grande che fa entrare tutti i
  nomi del kit. In orizzontale gli ND ne hanno una loro (`ndFontSize`), la più
  grande che entra per tutti gli ND del kit: le sigle sono brevi, e un nome lungo di
  un altro vetro non li rimpicciolisce. Se il progetto ha la pagina Camera con gli stadi
  (`docs/camera.md`), altezza delle righe e misura del testo sono quelle che
  entrano in tutte e due le pagine, perché usano gli stessi pezzi.
- Un vetro da due stadi è una casella alta due righe: i due numeri a sinistra,
  il nome al centro, nessun separatore in mezzo. Vale anche per la diottria,
  che nella sua riga si chiama per esteso (`Diottria +1`).
- Negli stadi i vetri si leggono con il nome completo o con la **sigla**
  (`filters.shortNames`): quella scritta nel kit (`effects[].short`), se no quella del
  catalogo, se no il nome. Con le sigle la diottria è `DIOP +1`. L'Elenco filtri ha sempre
  i nomi completi. Per il firmware cambiano solo i pezzi: `kit.labels` resta con i nomi, così
  l'X3 non riparte dai valori iniziali.
- Se il kit dei vetri è vuoto la lista degli stadi non compare.

## Tasti nella schermata filtri

- A|B = diottria −/+, C|D = ND −/+ con l'X3 dritto. I due valori hanno sempre lo
  stesso posto per chi guarda (dalla 0.9.0): con i tasti in basso o in alto la
  diottria a sinistra e l'ND a destra, di lato l'ND in alto e la diottria in basso.
  Quindi A|B è la diottria a 0° e 270°, l'ND a 90° e 180°.
  "+" sta sempre sul capo in alto o a destra per chi guarda.
- X = pagina precedente, Y = pagina successiva (in ciclo, su tutte le pagine),
  Y tenuto = blocco rotazione. A e B non cambiano mai pagina.
- Le pressioni lunghe (0,8 s) scattano allo scadere del tempo, con il tasto
  ancora premuto: si vede subito l'effetto e il rilascio che segue non conta.
  Le pressioni brevi si leggono al rilascio.

## Cambio filtri

Dal firmware 0.9.0. Uguale nella schermata filtri e nella pagina Camera, dove cambia
la stessa cosa: gli stadi e la diottria, che qui è un filtro come gli altri. L'ND resta
sul suo bilanciere, fuori dal cambio filtri.

- **Tieni A, B, C o D** per aprirlo. La riga dello stadio scelto va in negativo; si parte
  dal primo dopo l'ND. Il riordino in sospeso si applica prima.
- I quattro tasti hanno sempre lo stesso ordine per chi guarda, da sinistra o dall'alto:
  **stadio**, **filtro**, poi il bilanciere della **gradazione** ("+" a destra o in alto).

  | Verso | A | B | C | D |
  |---|---|---|---|---|
  | 0° (naturale) | stadio | filtro | − | + |
  | 90° | stadio | filtro | + | − |
  | 180° | + | − | filtro | stadio |
  | 270° | − | + | filtro | stadio |

- **Stadio**: passa al successivo, in ciclo. Si saltano gli stadi dell'ND e quelli vuoti
  davanti alla diottria, tranne il primo se lei può avanzare: un vetro messo lì le va
  dietro.
- **Filtro**: passa al successivo, in ciclo: vuoto, le famiglie del kit nel loro ordine,
  la diottria. Si saltano quelle che lì non hanno nulla da mettere (gradazioni tutte in
  altri stadi, un vetro da due senza posto, una diottria che non entra o che è già in un
  altro stadio). Cambiando famiglia resta la gradazione **più vicina** all'ultima scelta
  (la prima, se non sono numeri); la diottria parte dalla prima del kit.
- **−/+**: gradazioni della famiglia, nell'ordine del kit, fermandosi alla più alta. "−"
  sotto la prima toglie il filtro, "+" rimette la famiglia tolta.
- La diottria si può scegliere in qualsiasi stadio, ma si mette dove dicono le regole:
  subito davanti all'ultimo vetro. Se non c'è posto esce il vetro più avanti.
- Ogni pressione riparte dal mattebox com'era quando si è scelto lo stadio, senza quello
  che c'era lì: **passare per un valore non sposta e non toglie nulla**. Si conferma
  cambiando stadio o uscendo.
- **Con soli ND e diottrie nel kit** (niente stadi) va in negativo il riquadro della
  diottria e bastano − e +. Con soli ND non si apre.
- **X o Y** chiudono con un tocco, senza cambiare pagina; vale anche tenere un tasto
  qualsiasi. Dopo **5 secondi** senza tocchi si chiude da solo.
- Aggiornamenti veloci del solo mattebox, completo alla chiusura.
- Il dispositivo ricorda il contenuto degli stadi, come ND e diottria.

## Configuratore web

- **ND** e **Diottrie**: kit, formato, tipo e valori iniziali. Sotto il kit ND,
  "Combinazioni di due ND": i totali possibili con i loro due vetri, da spuntare.
  Sotto il kit diottrie, "Occupano un solo stadio": le diottrie da spuntare
  quando non ne occupano due.
- **Vetri nel kit**: famiglie dal catalogo (`data/filters.json`) o
  personalizzate, con le loro gradazioni. Ogni gradazione e ogni famiglia ha
  una ✕ per toglierla. Togliere un vetro che sta in uno stadio svuota lo stadio.
  La casella "2 stadi" c'è solo per i vetri personalizzati e per le famiglie
  del catalogo con `"twoSlots": true` (spenta di partenza) o `"slots": 2`
  (accesa di partenza); oggi nessuna (il Rota Pola l'aveva fino al 14/12/2026).
- **Mattebox**: numero di stadi e, per ogni stadio, il vetro di partenza scelto
  da un menu (i vetri già in un altro stadio non sono selezionabili). Il
  selettore mostra 1–3 e un `+`: il `+` non cambia il numero, apre anche 4, 5
  e 6; scegliendo 3 o meno si richiude. Gli stadi
  di ND e diottria di partenza non si scelgono, e così il secondo stadio di un
  vetro da due. Quando un cambio fa uscire un vetro dagli stadi resta un avviso
  che dice quale; un altro avviso segnala quando ND e diottria possono non
  entrare insieme negli stadi.
- Il simulatore tiene il suo stato (ND, diottria, stadi), come il dispositivo:
  quello che cambi con i tasti non tocca i valori di partenza. Riparte da
  quelli quando cambi i filtri nel configuratore web.
- I progetti salvati prima di questa versione vengono convertiti: i vetri che
  erano "montati" finiscono negli stadi, in ordine.

## Esportazione (contratto con il firmware)

Cartella `NN_filters/`, accanto allo sfondo `NN_filters.bmp` / `.p.bmp`. Lo
sfondo ha vuoti i riquadri di ND e diottria e l'area degli stadi.

`screen.ini` (versione 3):

- `nd.*`, `dio.*`, `keys.<gradi>`, `hints.<gradi>`: ND, diottria e tasti fuori
  dalla modifica. `nd.labels` è la scala (passo 0 = nessuno), coppie comprese.
  `nd.glasses` sono i vetri ND del kit; `nd.parts` dice per ogni passo quali
  vetri lo fanno (indici da 1 in `nd.glasses`, `4+1` per una coppia con il
  primo nello stadio 1, `-` = nessuno). Senza ND nel kit `nd.count=1` (solo
  nessuno) e mancano `land.nd` e `port.nd`: il firmware (dalla 0.7.1) non
  compone il riquadro e C/D non hanno un ruolo.
- `dio.slots`: stadi occupati da ogni passo della diottria (0 = nessuna).
- `kit.count`, `kit.labels`, `kit.slots`: i vetri, nell'ordine in cui si
  scorrono, e quanti stadi occupa ognuno (1 o 2).
- `stages.count`, `stages.start`: numero di stadi (da 1 a 6) e vetro di partenza di ognuno
  (indice nel kit del vetro che comincia lì; `-` = nessuno: stadio vuoto, di
  ND o diottria, o secondo stadio di un vetro da due). `stages.nd`: il primo
  stadio dell'ND (1). La diottria, se ci sta tutta dopo l'ND, occupa
  `dio.slots` stadi subito dopo l'ultimo vetro (o dopo l'ND, o dallo stadio 1);
  i vetri stanno fino a `stages.count - dio.slots`. Gli stadi davanti alla
  diottria sono vuoti (`fxn`). `stages.settle`: secondi di valori fermi prima di
  rimettere a posto i vetri (regola in "Quando manca posto").
- `<verso>.list` (x, y, larghezza, altezza dell'area), `<verso>.listRow`
  (altezza di una riga), `<verso>.listNum` (larghezza della colonna del numero).
- `kit.family` (numero della famiglia di ogni vetro) e `kit.grade` (gradazione in
  millesimi: 1/4 = 250, 0.9 = 900; `-` = non è un numero), per il cambio filtri.
- `change.keys.<gradi>`: `stage`, `family`, `grade+`, `grade-`; `change.hints.<gradi>`: le
  indicazioni, nella lingua delle card. `edit.timeout`: secondi senza tocchi.
  Le card di prima della 0.9.0 non le hanno: il firmware usa la tabella qui sopra, le
  indicazioni nella sua lingua, e ogni vetro fa famiglia a sé.
- `edit.keys.<gradi>`, `edit.hints.<gradi>`: la modifica degli stadi dei firmware prima
  della 0.9.0 (tieni A o B; A|B stadio, C|D vetro). La 0.9.0 le ignora.

Pezzi, tutti `.bmp` con `.p.bmp` per il verticale:

- `ndI`, `dioI`: riquadri dei valori (I = passo); `ndI` solo con ND nel kit.
- `stN`, `stsN`: colonna del numero dello stadio N (da 1), normale e selezionata.
- `fxG`, `fxsG`: vetro G (indice nel kit, `n` = vuoto), normale e selezionato.
  Alto `kit.slots` righe.
- `fxdK`: il vetro ND K (da 1, come in `nd.glasses`) per le righe degli stadi
  dell'ND; solo normale, perché quelle righe non si selezionano.
- `fxoI`, `fxsoI`: la diottria al passo I (da 1) per i suoi stadi, alta
  `dio.slots` righe, normale e selezionata.

Ogni riga ha `stN` a sinistra. Nello stadio in cui un vetro comincia, subito a
destra va il suo pezzo (`fxG`, `fxdK` o `fxoI`), che copre tutte le righe che
occupa; nel secondo stadio di un vetro da due non si disegna altro. Fra una
riga e la successiva il firmware disegna un separatore nero da 2 px, in cima
alla riga: largo tutta la lista, ma solo quanto la colonna del numero
(`listNum`) nel secondo stadio di un vetro da due. Un vetro selezionato ha in
negativo il suo pezzo e i numeri di tutti i suoi stadi. Il riquadro grande della
diottria scelto nel cambio filtri lo inverte il firmware (`dioI` in negativo). Comporre i pezzi deve
dare l'anteprima del configuratore web pixel per pixel.
