/* MotionPad over Web Bluetooth (Chrome). Shared by the test page and the game.
 * Firmware text format: Core/Src/Link/README.md */
(function (root) {
  'use strict';
  const SERVICE = '9ecadc24-0ee5-a9e0-93f3-a3b50100406e';
  const NOTIFY = '9ecadc24-0ee5-a9e0-93f3-a3b50300406e';
  const WRITE = '9ecadc24-0ee5-a9e0-93f3-a3b50200406e';
  const STALE_MS = 500;
  const STATE = /^X([+-]\d{3})Y([+-]\d{3})J([01])F([01])P([01])R([01])$/;

  function parseState(line) {
    const m = STATE.exec(line);
    return m && { x: +m[1], y: +m[2], jump: m[3] === '1', fire: m[4] === '1', paused: m[5] === '1', ready: m[6] === '1' };
  }
  /* Notifications are a byte stream: one line may arrive in several parts. */
  class Lines {
    constructor() { this.text = ''; }
    feed(bytes) {
      for (const b of bytes) this.text += String.fromCharCode(b);
      const parts = this.text.split('\n');
      this.text = parts.pop().slice(-256);
      return parts.map(s => s.replace(/[^\x20-\x7e]/g, '').trim()).filter(Boolean);
    }
  }
  const neutral = () => ({ x: 0, y: 0, jump: false, fire: false, paused: false, ready: false });
  const wait = ms => new Promise(done => setTimeout(done, ms));

  /* Events: step(name), line(text), state(state), stale(), disconnected() */
  class MotionPad extends EventTarget {
    constructor() { super(); this.state = neutral(); this.mode = 'STOP'; this.device = null; this.queue = Promise.resolve(); }
    emit(type, detail) { this.dispatchEvent(new CustomEvent(type, { detail })); }
    get connected() { return !!(this.device && this.device.gatt.connected && this.rx); }

    /* known: a device picked earlier, to reconnect without the chooser. */
    async connect(showAll, known) {
      if (!root.navigator.bluetooth) throw new Error('NO_WEB_BLUETOOTH');
      const device = known || await root.navigator.bluetooth.requestDevice(showAll
        ? { acceptAllDevices: true, optionalServices: [SERVICE] }
        : { filters: [{ services: [SERVICE] }, { namePrefix: 'ATK' }], optionalServices: [SERVICE] });
      this.device = device;
      this.onLost = () => this.lost();
      device.addEventListener('gattserverdisconnected', this.onLost, { once: true });
      this.emit('step', 'picked');
      try {
        const server = await device.gatt.connect();
        this.emit('step', 'linked');
        const service = await server.getPrimaryService(SERVICE);
        const rx = await service.getCharacteristic(WRITE);
        const tx = await service.getCharacteristic(NOTIFY);
        const lines = new Lines();
        tx.addEventListener('characteristicvaluechanged', e => {
          const v = e.target.value;
          for (const line of lines.feed(new Uint8Array(v.buffer, v.byteOffset, v.byteLength))) this.received(line);
        });
        await tx.startNotifications();
        this.rx = rx;
        this.emit('step', 'subscribed');
        if (!await this.ping()) throw new Error('NO_PONG');
        this.emit('step', 'pong');
        await wait(150); /* keep the short PONG out of the first 20-byte packet */
        await this.send('STREAM');
      } catch (error) { this.disconnect(); throw error; }
    }
    async ping() {
      for (let i = 0; i < 3; i++) {
        const reply = this.waitLine('PONG', 1500);
        await this.send('HI');
        if (await reply) return true;
      }
      return false;
    }
    waitLine(text, ms) {
      return new Promise(done => {
        const end = ok => { clearTimeout(timer); this.removeEventListener('line', check); done(ok); };
        const check = e => { if (e.detail === text) end(true); };
        const timer = setTimeout(() => end(false), ms);
        this.addEventListener('line', check);
      });
    }
    /* GATT allows one operation at a time, so writes are queued. */
    send(command) {
      const job = this.queue.then(async () => {
        if (!this.rx) throw new Error('NOT_CONNECTED');
        const data = new TextEncoder().encode(command + '\r\n');
        if (this.rx.properties.write) await this.rx.writeValueWithResponse(data);
        else await this.rx.writeValueWithoutResponse(data);
        /* Do not rely on the OK reply: a damaged one must not disable the watchdog. */
        if (this.rx && /^(EVENT|STREAM|STOP)$/.test(command)) this.setMode(command);
      });
      this.queue = job.catch(() => {});
      return job;
    }
    received(line) {
      const ack = /^OK (EVENT|STREAM|STOP)$/.exec(line);
      if (ack) this.setMode(ack[1]);
      this.emit('line', line);
      const state = parseState(line);
      if (!state) return;
      this.state = state;
      this.emit('state', state);
      this.watch();
    }
    setMode(mode) { this.mode = mode; this.watch(); }
    /* Silence is normal in EVENT mode; in STREAM mode it means trouble. */
    watch() {
      clearTimeout(this.timer);
      if (this.mode === 'STREAM') this.timer = setTimeout(() => { this.state = neutral(); this.emit('stale'); }, STALE_MS);
    }
    lost() {
      clearTimeout(this.timer);
      this.rx = null; this.mode = 'STOP'; this.state = neutral();
      this.emit('disconnected');
    }
    disconnect() {
      if (!this.device) return;
      if (this.device.gatt.connected) this.device.gatt.disconnect();
      else if (this.rx) this.lost();
    }
  }
  root.MotionPad = MotionPad;
  root.MotionPadProtocol = { parseState, Lines, SERVICE, NOTIFY, WRITE };
  if (typeof module !== 'undefined') module.exports = root.MotionPadProtocol;
})(typeof window !== 'undefined' ? window : globalThis);
