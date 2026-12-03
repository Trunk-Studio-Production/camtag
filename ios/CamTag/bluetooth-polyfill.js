// navigator.bluetooth per il configuratore web dentro l'app iOS: la parte di Web
// Bluetooth che usa bleSession (companion/index.html), passata a CoreBluetooth
// (BleBridge.swift). Iniettato prima di ogni script della pagina. Le scritture e le
// notifiche viaggiano in base64; i valori arrivano in ordine da __camtagBle.value.
(() => {
  const port = window.webkit?.messageHandlers?.camtagBle;
  if (!port || navigator.bluetooth) return;

  const req = async (op, args = {}) => {
    try { return await port.postMessage({ op, lang: document.documentElement.lang || '', ...args }); }
    catch (e) { throw new Error(String(e?.message || e)); }
  };
  const bytes = v => v instanceof ArrayBuffer ? new Uint8Array(v)
    : new Uint8Array(v.buffer, v.byteOffset, v.byteLength);
  const toB64 = v => {
    const u = bytes(v);
    let s = '';
    for (let i = 0; i < u.length; i += 0x8000) s += String.fromCharCode.apply(null, u.subarray(i, i + 0x8000));
    return btoa(s);
  };
  const fromB64 = s => {
    const b = atob(s), u = new Uint8Array(b.length);
    for (let i = 0; i < b.length; i++) u[i] = b.charCodeAt(i);
    return new DataView(u.buffer);
  };
  const low = u => String(u).toLowerCase();

  const devices = new Map(), chars = new Map();

  class Characteristic extends EventTarget {
    constructor(service, uuid, properties) {
      super();
      this.service = service; this.uuid = uuid; this.properties = properties; this.value = null;
    }
    _write(v, response) {
      const s = this.service;
      return req('write', { device: s.device.id, service: s.uuid, char: this.uuid, data: toB64(v), response }).then(() => undefined);
    }
    writeValueWithResponse(v) { return this._write(v, true); }
    writeValueWithoutResponse(v) { return this._write(v, false); }
    writeValue(v) { return this._write(v, !!this.properties.write || !this.properties.writeWithoutResponse); }
    _notify(on) {
      const s = this.service;
      return req('notify', { device: s.device.id, service: s.uuid, char: this.uuid, on }).then(() => this);
    }
    startNotifications() { return this._notify(true); }
    stopNotifications() { return this._notify(false); }
  }

  class Service {
    constructor(device, uuid) { this.device = device; this.uuid = uuid; this.isPrimary = true; }
    async getCharacteristic(uuid) {
      uuid = low(uuid);
      const props = await req('characteristic', { device: this.device.id, service: this.uuid, char: uuid });
      const key = `${this.device.id}|${this.uuid}|${uuid}`;
      let c = chars.get(key);
      if (!c) { c = new Characteristic(this, uuid, props); chars.set(key, c); }
      return c;
    }
  }

  class Server {
    constructor(device) { this.device = device; }
    get connected() { return this.device._connected; }
    async connect() {
      await req('connect', { device: this.device.id });
      this.device._connected = true;
      return this;
    }
    disconnect() {
      this.device._connected = false;
      req('disconnect', { device: this.device.id }).catch(() => {});
    }
    async getPrimaryService(uuid) {
      uuid = low(uuid);
      await req('service', { device: this.device.id, service: uuid });
      return new Service(this.device, uuid);
    }
  }

  class Device extends EventTarget {
    constructor(id, name) { super(); this.id = id; this.name = name; this._connected = false; this.gatt = new Server(this); }
  }

  // Chiamate dall'app.
  window.__camtagBle = {
    value(device, service, char, b64) {
      const c = chars.get(`${device}|${service}|${char}`);
      if (!c) return;
      c.value = fromB64(b64);
      c.dispatchEvent(new Event('characteristicvaluechanged'));
    },
    disconnected(device) {
      const d = devices.get(device);
      if (!d || !d._connected) return;
      d._connected = false;
      d.dispatchEvent(new Event('gattserverdisconnected'));
    },
  };

  Object.defineProperty(navigator, 'bluetooth', {
    configurable: true,
    value: {
      async requestDevice(opts = {}) {
        const services = [...(opts.filters || []).flatMap(f => f.services || []), ...(opts.optionalServices || [])].map(low);
        const prefixes = (opts.filters || []).map(f => f.namePrefix).filter(Boolean);
        const r = await req('requestDevice', { services, prefixes });
        let d = devices.get(r.id);
        if (!d) { d = new Device(r.id, r.name); devices.set(r.id, d); }
        return d;
      },
      getAvailability() { return req('availability'); },
    },
  });
})();
