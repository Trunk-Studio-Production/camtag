// Contatore anonimo: quanti X3 hanno CamTag e quante persone arrivano. Conta quattro
// cose sole, con una richiesta a GoatCounter (niente cookie, niente IP salvato) che
// porta solo il nome della voce:
//   install/<versione>  installazione riuscita da install/
//   update/<versione>   aggiornamento via Bluetooth riuscito ("Aggiorna firmware")
//   x3/<versione>       un X3 collegato via Bluetooth, la prima volta per browser: la
//                       versione è quella di quel giorno, gli aggiornamenti non la cambiano
//   visita/configuratore, visita/app, visita/install  apertura della pagina (una
//                       visita, non un evento; con il solo sito di provenienza)
// Non conta le copie non pubblicate (:root.local) né la modalità sviluppatore, e se
// la rete manca non succede nulla. Lo spiegano i README ("Privacy"). Senza url è spento.
const COUNTER = 'https://camtag.goatcounter.com/count';

// once: chiave che, già vista da questo browser, non si conta di nuovo (resta solo qui).
// visit: visita invece di evento; manda anche il sito da cui si arriva (solo il nome).
function camtagCount(event, once, visit) {
  try {
    if (!COUNTER || document.documentElement.classList.contains('local')) return;
    if ((JSON.parse(localStorage.getItem('camtag.ui.v1')) || {}).dev) return;
    if (once) {
      const key = 'camtag.count.v1', seen = JSON.parse(localStorage.getItem(key)) || [];
      if (seen.includes(once)) return;
      seen.push(once);
      localStorage.setItem(key, JSON.stringify(seen.slice(-50)));
    }
    const u = new URL(COUNTER);
    u.searchParams.set('p', event);
    if (visit) {
      let from = '';
      try { from = new URL(document.referrer).hostname; } catch {}
      if (from && from !== location.hostname) u.searchParams.set('r', 'https://' + from);
    } else u.searchParams.set('e', 'true');
    u.searchParams.set('rnd', Math.random().toString(36).slice(2));
    // Come lo script ufficiale di GoatCounter: sendBeacon, se no un'immagine.
    if (!(navigator.sendBeacon && navigator.sendBeacon(u.href))) {
      const img = new Image();
      img.referrerPolicy = 'no-referrer';
      img.src = u.href;
    }
  } catch {}
}

// Una visita per apertura della pagina (GoatCounter conta a parte i visitatori unici).
function camtagVisit(page) {
  camtagCount('visita/' + (page === 'configuratore' && location.protocol === 'camtag:' ? 'app' : page), null, true);
}
