/* Connects the rules, the drawing, the controller and the keyboard. */
(function () {
  'use strict';
  const $ = id => document.getElementById(id);
  const art = new ForestArt($('game')), pad = new MotionPad();
  const DEAD_ZONE = 4, store = { get: k => { try { return localStorage.getItem(k); } catch { return null; } }, set: (k, v) => { try { localStorage.setItem(k, v); } catch { /* private mode */ } } };
  const app = { mode: 'menu', game: new RunnerGame(), usingPad: false, stale: false, keyPaused: false, busy: false, problem: '', best: Number(store.get('forest-best')) || 0, fullTilt: Number(store.get('forest-tilt')) || 28, overAt: 0, record: false };
  const keys = new Set(), view = { game: app.game, phase: 0, time: 0, steer: 0, fx: [], tumble: 0, kick: 0, hud: false };
  let before = {}, countLeft = 0, shown = '', last = 0, smooth = 0;

  /* ---- sound, made on the fly; needs one click or key press first ---- */
  let audio = null;
  function wake() { if (!audio && window.AudioContext) audio = new AudioContext(); if (audio && audio.state === 'suspended') audio.resume(); }
  function tone(from, to, time, type, volume) {
    if (!audio || audio.state !== 'running') return;
    const o = audio.createOscillator(), v = audio.createGain(), t = audio.currentTime;
    o.type = type; o.frequency.setValueAtTime(from, t); o.frequency.exponentialRampToValueAtTime(to, t + time);
    v.gain.setValueAtTime(volume, t); v.gain.exponentialRampToValueAtTime(.001, t + time);
    o.connect(v).connect(audio.destination); o.start(t); o.stop(t + time);
  }
  const sounds = { jump: () => tone(300, 620, .18, 'triangle', .16), fire: () => tone(900, 320, .08, 'square', .04), kill: () => { tone(520, 120, .2, 'sawtooth', .09); tone(780, 1200, .14, 'triangle', .1); }, block: () => tone(200, 110, .07, 'square', .05), crash: () => tone(240, 45, .5, 'sawtooth', .2), count: () => tone(520, 520, .1, 'triangle', .12) };

  /* ---- input ---- */
  function tiltSteer(degrees) { const size = Math.abs(degrees); return size <= DEAD_ZONE ? 0 : Math.sign(degrees) * Math.min(1, (size - DEAD_ZONE) / (app.fullTilt - DEAD_ZONE)); }
  const held = (...names) => names.some(n => keys.has(n));
  function readInput(dt) {
    const left = held('ArrowLeft', 'KeyA'), right = held('ArrowRight', 'KeyD');
    const live = app.usingPad && pad.connected && !app.stale;
    /* The pad reports about 10 times a second; ease between reports. */
    smooth += ((live ? tiltSteer(pad.state.x) : 0) - smooth) * (1 - Math.exp(-dt / .05));
    return { steer: left || right ? right - left : live ? smooth : 0, fire: held('KeyF') || (live && pad.state.fire) };
  }
  function pressJump(fromPad) {
    if (app.mode === 'play') { app.usingPad = fromPad || app.usingPad; app.game.jump(); }
    else if (app.mode === 'menu' || (app.mode === 'over' && performance.now() - app.overAt > 800)) start(fromPad);
  }
  addEventListener('keydown', e => {
    if (e.metaKey || e.ctrlKey || e.altKey) return;
    wake();
    const onButton = e.target.tagName === 'BUTTON';
    if (['ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight'].includes(e.code) || (e.code === 'Space' && !onButton)) e.preventDefault();
    if (e.repeat) return;
    keys.add(e.code);
    if ((e.code === 'Space' && !onButton) || e.code === 'ArrowUp' || e.code === 'KeyW') pressJump(false);
    if (e.code === 'KeyF' && app.mode === 'play') app.game.tapFire();
    if (e.code === 'KeyP' || e.code === 'Escape') { if (app.keyPaused) app.keyPaused = false; else if (app.mode === 'play' || app.mode === 'count') app.keyPaused = true; }
  });
  addEventListener('keyup', e => keys.delete(e.code));
  addEventListener('blur', () => keys.clear());
  document.addEventListener('visibilitychange', () => { if (document.hidden) { keys.clear(); if (app.mode === 'play' || app.mode === 'count') app.keyPaused = true; } });

  pad.addEventListener('state', e => {
    const s = e.detail; app.stale = false;
    if (s.jump && !before.jump) pressJump(true);
    if (s.fire && !before.fire && app.mode === 'play') { app.usingPad = true; app.game.tapFire(); }
    before = s;
  });
  pad.addEventListener('stale', () => { app.stale = true; before = {}; });
  pad.addEventListener('disconnected', () => { app.stale = false; before = {}; });
  function explain(e) {
    if (e.message === 'NO_WEB_BLUETOOTH') return '这个浏览器不能连手柄，请用 Chrome。键盘仍然可以玩。';
    if (e.message === 'NO_PONG') return '连上了，但手柄没有回应。看手柄屏幕是否显示 CONNECTED，再试一次。';
    if (e.name === 'NotFoundError') return '没有连上手柄。先关闭蓝牙终端和手柄测试页，再试一次。';
    if (e.name === 'SecurityError') return '浏览器不允许使用蓝牙。请双击“启动森林快跑”打开游戏。';
    return '蓝牙连接失败。关闭其他占用手柄的程序，靠近一些再试。';
  }
  async function connect(all) {
    if (app.busy) return;
    app.busy = true; app.problem = ''; wake();
    /* During a run, go back to the same pad without the chooser. */
    const known = app.mode === 'pause' && !all ? pad.device : null;
    try { await pad.connect(all, known); app.usingPad = true; } catch (e) { app.problem = explain(e); }
    app.busy = false;
  }

  /* ---- game flow ---- */
  function start(fromPad) {
    Object.assign(app, { mode: 'play', game: new RunnerGame(), usingPad: !!fromPad, keyPaused: false, problem: '' });
    Object.assign(view, { game: app.game, fx: [], tumble: 0, kick: 0, hud: true }); smooth = 0;
    if (document.activeElement) document.activeElement.blur();
  }
  function blocked() {
    if (app.usingPad) {
      if (!pad.connected) return 'lost';
      if (app.stale) return 'stale';
      if (pad.state.paused) return 'pad';
      if (!pad.state.ready) return 'sensor';
    }
    return app.keyPaused ? 'key' : '';
  }
  function effects(game) {
    for (const e of game.events.splice(0)) {
      if (sounds[e.type]) sounds[e.type]();
      if (e.type === 'fire') view.kick = 1;
      if (e.type === 'land') for (const s of [-1, 1]) view.fx.push({ type: 'dust', x: game.x + s * .4, y: .1, d: 0, vx: s, vy: .4, size: .16, age: 0, life: .35 });
      if (e.type === 'block') view.fx.push({ type: 'spark', x: e.x, y: Math.min(1, e.y), d: e.d - .6, vx: 0, vy: 0, age: 0, life: .16 });
      if (e.type === 'kill') {
        view.fx.push({ type: 'pop', x: e.x, y: .8, d: e.d, vx: 0, vy: 0, age: 0, life: .28 }, { type: 'text', text: '+' + RunnerRules.KILL_POINTS, x: e.x, y: 1.9, d: e.d, vx: 0, vy: .6, age: 0, life: .9 });
        for (let i = 0; i < 9; i++) { const a = i / 9 * 6.28; view.fx.push({ type: 'blob', x: e.x, y: .8, d: e.d, vx: Math.cos(a) * 3, vy: 2.5 + Math.sin(a) * 3, fall: 12, size: .14 + (i % 3) * .05, col: e.look ? '#b184f0' : '#ff7d6b', age: 0, life: .55 }); }
      }
      if (e.type === 'crash') for (let i = 0; i < 7; i++) view.fx.push({ type: 'dust', x: game.x + (i - 3) * .25, y: .2 + (i % 3) * .3, d: -.1, vx: (i - 3) * .8, vy: 1, size: .2, age: 0, life: .7 });
    }
  }
  function finish(now) {
    app.mode = 'over'; app.overAt = now; app.record = app.game.score > app.best;
    if (app.record) { app.best = app.game.score; store.set('forest-best', app.best); }
  }
  const HINTS = ['前面有怪物：B / F 射击，或者跳过去', '短木头：从旁边绕开，或者跳过去', '横贯全路的木头：A / 空格 跳过去'];
  function hint() { const g = app.game; if (app.mode !== 'play' || g.dist > 130) return ''; const t = g.things.find(t => t.d > 0 && t.d < 45); return t ? HINTS[t.kind === 'monster' ? 0 : t.full ? 2 : 1] : ''; }

  function tick(now) {
    const dt = Math.min(.1, (now - last) / 1000 || 0); last = now;
    const game = app.game, input = readInput(dt); view.time += dt;
    const stop = app.mode === 'play' || app.mode === 'count' || app.mode === 'pause' ? blocked() : '';
    if (stop) app.mode = 'pause';
    else if (app.mode === 'pause') { app.mode = 'count'; countLeft = 3; sounds.count(); }
    else if (app.mode === 'count') { const n = Math.ceil(countLeft); countLeft -= dt / .6; if (countLeft <= 0) app.mode = 'play'; else if (Math.ceil(countLeft) < n) sounds.count(); }
    if (app.mode === 'play') { game.update(dt, input); view.phase += dt * game.speed * 1.05; if (game.dead) finish(now); }
    view.steer += (input.steer - view.steer) * (1 - Math.exp(-dt / .06)); view.kick *= Math.exp(-dt / .06);
    if (app.mode === 'over') view.tumble = -Math.min(1.45, (now - app.overAt) / 260);
    effects(game);
    if (app.mode !== 'pause' && app.mode !== 'count') {
      const run = app.mode === 'play' ? game.speed : 0;
      for (const f of view.fx) { f.age += dt; f.x += f.vx * dt; f.y = Math.max(.05, f.y + f.vy * dt); f.vy -= (f.fall || 0) * dt; f.d -= run * dt; }
      view.fx = view.fx.filter(f => f.age < f.life && f.d > -3);
    }
    art.draw(view); panel(stop, now);
  }
  function loop(now) { tick(now); requestAnimationFrame(loop); }

  /* ---- panel ---- */
  const STOPS = {
    lost: ['手柄断开了', '游戏已暂停。重新连接后会接着玩。'], stale: ['手柄信号中断', '游戏已暂停。信号恢复后自动继续。'],
    pad: ['暂停', '在手柄上点 RESUME 继续。'], sensor: ['手柄还不能用', '姿态没有归零或没有数据。请在手柄上点 ZERO，拿稳等它完成。'], key: ['暂停', '按 P 或点“继续”。']
  };
  function status() {
    if (app.busy) return ['正在连接手柄…', false];
    if (app.problem) return [app.problem, true];
    if (!pad.connected) return [navigator.bluetooth ? '手柄未连接，也可以直接用键盘玩。' : '这个浏览器不能连手柄，可以用键盘玩。', false];
    if (app.stale) return ['手柄已连接，但暂时没有数据。', true];
    if (!pad.state.ready) return ['手柄已连接。请在手柄上点 ZERO 归零，拿稳等它完成。', true];
    if (pad.state.paused) return ['手柄处于暂停，请在手柄上点 RESUME。', true];
    return ['手柄已就绪，按 A 开始。', false];
  }
  function panel(stop, now) {
    const h = hint(), n = app.mode === 'count' ? Math.ceil(countLeft) : 0, [say, bad] = status();
    const again = app.mode === 'over' && now - app.overAt > 800;
    const key = [app.mode, stop, h, n, say, bad, again, app.fullTilt, pad.connected].join('|');
    if (key === shown) return; shown = key;
    $('hint').hidden = !h; $('hint').textContent = h; $('count').hidden = !n; $('count').textContent = n || '';
    const mode = app.mode, open = mode === 'menu' || mode === 'pause' || again; $('shade').hidden = !open; if (!open) return;
    $('title').textContent = mode === 'menu' ? '森林快跑' : mode === 'pause' ? (STOPS[stop] || STOPS.key)[0] : app.record ? '新纪录！' : app.game.dead === 'log' ? '撞到木头了' : '撞到怪物了';
    $('text').textContent = mode === 'menu' ? '一直往前跑，别撞到任何东西。' : mode === 'pause' ? (STOPS[stop] || STOPS.key)[1] : `跑了 ${Math.floor(app.game.dist)} 米，打死 ${app.game.kills} 只怪物，最高分 ${app.best}`;
    $('big').hidden = mode !== 'over'; $('big').textContent = app.game.score; $('help').hidden = mode !== 'menu'; $('sense').hidden = mode === 'pause' && stop !== 'key' && stop !== 'pad';
    const lost = stop === 'lost';
    $('connect').hidden = pad.connected || (mode === 'pause' && !lost); $('connect').textContent = lost ? '重新连接手柄' : '连接手柄'; $('connect').disabled = app.busy || !navigator.bluetooth; $('connect').classList.toggle('main', lost);
    $('go').hidden = mode === 'pause' && stop !== 'key'; $('go').textContent = mode === 'menu' ? '开始' : mode === 'over' ? '再来一局' : '继续';
    $('keyboard').hidden = !(mode === 'pause' && ['lost', 'stale', 'sensor'].includes(stop)); $('all').hidden = pad.connected || !navigator.bluetooth || (mode === 'pause' && !lost);
    $('status').textContent = mode === 'pause' && !app.busy && !app.problem ? '' : mode === 'over' && pad.connected && !bad ? '按 A 再来一局。' : say; $('status').className = bad ? 'bad' : '';
    for (const b of $('sense').querySelectorAll('button')) b.setAttribute('aria-pressed', Number(b.dataset.tilt) === app.fullTilt);
  }
  $('go').onclick = () => { wake(); $('go').blur(); if (app.mode === 'pause') app.keyPaused = false; else start(pad.connected && pad.state.ready); };
  $('connect').onclick = () => { $('connect').blur(); connect(false); };
  $('all').onclick = () => { $('all').blur(); connect(true); };
  $('keyboard').onclick = () => { wake(); $('keyboard').blur(); app.usingPad = false; app.keyPaused = false; };
  $('sense').onclick = e => { if (!e.target.dataset.tilt) return; app.fullTilt = Number(e.target.dataset.tilt); store.set('forest-tilt', app.fullTilt); e.target.blur(); };
  addEventListener('resize', () => art.resize());
  window.forest = { app, pad, view, tick, art, keys };
  requestAnimationFrame(loop);
})();
