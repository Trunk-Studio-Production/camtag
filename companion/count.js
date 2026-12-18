// Contatore anonimo: quanti X3 hanno CamTag. Conta due cose sole, con una richiesta
// a GoatCounter (niente cookie, niente IP salvato) che porta solo il nome dell'evento:
//   install/<versione>  installazione riuscita da install/
//   x3/<versione>       un X3 collegato via Bluetooth, la prima volta per browser
// Non conta le copie non pubblicate (:root.local) né la modalità sviluppatore, e se
// la rete manca non succede nulla. Lo spiegano i README ("Privacy"). Senza url è spento.
const COUNTER = 'https://camtag.goatcounter.com/count';

// once: chiave che, già vista da questo browser, non si conta di nuovo (resta solo qui).
function camtagCount(event, once) {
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
    u.searchParams.set('e', 'true');
    u.searchParams.set('rnd', Math.random().toString(36).slice(2));
    fetch(u, { mode: 'no-cors', keepalive: true, credentials: 'omit', referrerPolicy: 'no-referrer' }).catch(() => {});
  } catch {}
}
