/* Cartoon forest drawing for the runner. Logical height is always 720. */
(function (root) {
  'use strict';
  const TAU = Math.PI * 2, HY = 262, F = 620, H = 3.05, RW = 4, PZ = 5.6, O = '#3b2a3f';
  const hash = (i, k) => { const s = Math.sin(i * 127.1 + k * 311.7) * 43758.5453; return s - Math.floor(s); };

  function paint(g, fill, stroke, lw) { if (fill) { g.fillStyle = fill; g.fill(); } if (stroke) { g.strokeStyle = stroke; g.lineWidth = lw; g.lineJoin = 'round'; g.stroke(); } }
  function poly(g, pts, fill, stroke, lw = 1) { g.beginPath(); pts.forEach((p, i) => i ? g.lineTo(p[0], p[1]) : g.moveTo(p[0], p[1])); g.closePath(); paint(g, fill, stroke, lw); }
  function ell(g, x, y, a, b, fill, stroke, lw = 1, rot = 0) { g.beginPath(); g.ellipse(x, y, Math.max(0, a), Math.max(0, b), rot, 0, TAU); paint(g, fill, stroke, lw); }
  function rr(g, x, y, w, h, r, fill, stroke, lw = 1) { g.beginPath(); g.roundRect(x, y, w, h, r); paint(g, fill, stroke, lw); }
  function limb(g, pts, w, col, out, ow) {
    g.lineCap = g.lineJoin = 'round';
    for (const [k, ww] of [[out, w + ow * 2], [col, w]]) { if (!k) continue; g.beginPath(); pts.forEach((p, i) => i ? g.lineTo(p[0], p[1]) : g.moveTo(p[0], p[1])); g.strokeStyle = k; g.lineWidth = ww; g.stroke(); }
  }
  function burst(g, x, y, r, n, turn, fill, stroke, lw) { const q = []; for (let i = 0; i < n * 2; i++) { const a = i / n * Math.PI + turn, d = r * (i % 2 ? .5 : 1); q.push([x + Math.cos(a) * d, y + Math.sin(a) * d]); } poly(g, q, fill, stroke, lw); }

  /* Trees never change, so each kind is painted once and then scaled. */
  const T = 110, TREE_W = 3.4, TREE_H = 5.2;
  function treeSprite(kind) {
    const cv = document.createElement('canvas'); cv.width = TREE_W * T; cv.height = TREE_H * T;
    const g = cv.getContext('2d'), a = cv.width / 2, b = cv.height - .3 * T, k = T, w = k * .05;
    ell(g, a, b, k * 1.2, k * .2, 'rgba(40,90,40,.3)');
    poly(g, [[a - k * .2, b], [a - k * .14, b - k * 1.7], [a + k * .14, b - k * 1.7], [a + k * .2, b]], '#9a6238', O, w);
    if (kind === 0) for (const [y, r] of [[1.3, 1.25], [2.2, 1], [3.05, .72]]) poly(g, [[a - k * r, b - k * y], [a, b - k * (y + 1.55)], [a + k * r, b - k * y]], y > 2 ? '#3fa565' : '#2f9058', O, w);
    else {
      const q = [[-.7, 2.1, .85], [.7, 2.15, .8], [0, 2.9, 1.05]];
      for (const [u, v, r] of q) ell(g, a + u * k, b - v * k, r * k, r * k, O);
      for (const [u, v, r] of q) ell(g, a + u * k, b - v * k, r * k - w * 1.4, r * k - w * 1.4, kind === 1 ? '#58bd55' : '#7cc653');
      ell(g, a - .2 * k, b - 3.2 * k, .5 * k, .36 * k, kind === 1 ? '#8bdc6c' : '#a9e07a');
      if (kind === 1) for (const [u, v] of [[-.6, 2.2], [.5, 2.6], [.85, 1.9]]) ell(g, a + u * k, b - v * k, .12 * k, .12 * k, '#ff6b5e', O, w * .6);
    }
    return cv;
  }

  /* Runner from behind, 180 units tall, feet at 0,0. */
  function runner(g, X, Y, k, o) {
    const out = O, w = 3.4, pants = ['#4d80d9', '#3f6fc4'];
    g.save(); g.translate(X, Y); g.scale(k, k); g.rotate(o.lean);
    if (o.tumble) { g.translate(0, -70); g.rotate(o.tumble); g.translate(0, 70); }
    const bob = o.air ? 0 : -Math.abs(Math.sin(o.phase)) * 5;
    for (const i of [0, 1]) {
      const s = i ? 1 : -1, lift = o.air ? (i ? .55 : .95) : Math.max(0, Math.sin(o.phase + i * Math.PI));
      const hip = [s * 11, -80 + bob], knee = [s * (16 + 2 * lift), -44 - 4 * lift], foot = [s * (14 + 4 * lift), -10 - 30 * lift];
      if (lift < .35) { limb(g, [hip, knee, [foot[0], foot[1] - 2]], 19, pants[i], out, w); limb(g, [[foot[0] - 4, foot[1] + 4], [foot[0] + 4, foot[1] + 4]], 15, '#fff', out, w); }
      else { limb(g, [hip, knee], 20, pants[i], out, w); ell(g, foot[0], foot[1], 13, 11 + 7 * lift, '#fff', out, w); ell(g, foot[0], foot[1] + 2, 8, 6 + 6 * lift, '#ff7d6b'); }
    }
    g.translate(0, bob);
    const swing = o.air ? -20 : Math.sin(o.phase) * 12;
    limb(g, [[-27, -126], [-47, -104 + swing * .4], [-38, -80 + swing]], 16, '#ffd05c', out, w); ell(g, -37, -77 + swing, 8, 8, '#ffcfa6', out, w);
    limb(g, [[27, -126], [47, -122], [57, -146]], 16, '#ffd05c', out, w);
    g.save(); g.translate(59, -152 + o.kick * 7); g.rotate(.2); rr(g, -7, -34, 14, 40, 4, '#49c5b6', out, w); rr(g, -3.5, -46, 7, 14, 2, '#ff9f40', out, w * .7); rr(g, -3, -27, 6, 18, 2, '#fff3c4'); g.restore(); ell(g, 57, -146 + o.kick * 7, 8, 8, '#ffcfa6', out, w);
    g.beginPath(); g.moveTo(-31, -134); g.quadraticCurveTo(0, -148, 31, -134); g.lineTo(22, -74); g.quadraticCurveTo(0, -66, -22, -74); g.closePath(); paint(g, '#ffc43d', out, w * 1.6);
    rr(g, -19, -133, 38, 48, 10, '#e8553f', out, w * 1.4); rr(g, -13, -109, 26, 17, 5, '#ff8a70'); rr(g, -10, -126, 20, 5, 2.5, '#fff3c4');
    rr(g, -7, -148, 14, 12, 4, '#ffcfa6'); ell(g, 0, -163, 21, 22, '#7a4527', out, w * 1.4);
    g.beginPath(); g.arc(0, -166, 21.5, Math.PI * 1.02, -.06); g.closePath(); paint(g, '#e8553f', out, w * 1.4); ell(g, 0, -187, 3.5, 2.5, '#e8553f', out, w);
    g.restore();
  }

  class ForestArt {
    constructor(canvas) { this.canvas = canvas; this.g = canvas.getContext('2d'); this.W = 1280; this.cam = 0; this.trees = [0, 1, 2].map(treeSprite); this.resize(); }
    resize() {
      const w = innerWidth, h = innerHeight, ratio = Math.min(2, devicePixelRatio || 1);
      this.W = Math.max(960, Math.min(1700, 720 * w / h));
      const scale = Math.min(w / this.W, h / 720);
      this.canvas.style.width = this.W * scale + 'px'; this.canvas.style.height = 720 * scale + 'px';
      this.canvas.width = Math.round(this.W * scale * ratio); this.canvas.height = Math.round(720 * scale * ratio);
      this.g.setTransform(this.canvas.width / this.W, 0, 0, this.canvas.height / 720, 0, 0);
      const sky = this.sky = this.g.createLinearGradient(0, 0, 0, HY); sky.addColorStop(0, '#57c3f2'); sky.addColorStop(1, '#d6f4ef');
      const grass = this.grass = this.g.createLinearGradient(0, HY, 0, 720); grass.addColorStop(0, '#8fd45f'); grass.addColorStop(1, '#56b04a');
    }
    P(x, y, z) { return [this.W / 2 + F * (x - this.cam) / z, HY + F * (H - y) / z, F / z]; }

    /* view: { game, phase, time, steer, fx, tumble, kick } */
    draw(view) {
      const g = this.g, game = view.game, dist = game.dist;
      this.cam = game.x * .3;
      this.backdrop(view.time); this.ground(dist);
      const items = [];
      this.scenery(items, dist);
      for (const t of game.things) items.push([t.d + PZ, () => t.kind === 'log' ? this.log(t) : this.slime(t, view.time)]);
      for (const b of game.bullets) items.push([b.d + PZ, () => this.bullet(b)]);
      for (const f of view.fx) items.push([f.d + PZ - .05, () => this.effect(f)]);
      items.push([PZ, () => this.player(view)]);
      items.sort((a, b) => b[0] - a[0]);
      for (const [z, paintItem] of items) if (z > 2.2) paintItem();
      g.globalAlpha = 1;
      if (view.hud) this.hud(game, view.steer);
    }
    backdrop(time) {
      const g = this.g, W = this.W; g.fillStyle = this.sky; g.fillRect(0, 0, W, HY + 4);
      ell(g, W * .66, 108, 50, 50, '#fff0a8'); ell(g, W * .66, 108, 38, 38, '#ffd84d');
      [[.18, 170, .8], [.42, 72, .95], [.8, 176, .55], [.92, 190, .7]].forEach(([x, y, s]) => {
        x = (x * W + time * 5 * s + 120) % (W + 240) - 120; g.fillStyle = '#fff'; g.beginPath();
        for (const [a, b, r] of [[-46, 6, 26], [-14, -10, 36], [26, -2, 30], [56, 8, 20]]) { g.moveTo(x + (a + r) * s, y + b * s); g.arc(x + a * s, y + b * s, r * s, 0, TAU); }
        g.rect(x - 50 * s, y + 4 * s, 110 * s, 24 * s); g.fill();
      });
      for (const [b, a, f, p, col, par] of [[48, 30, .006, 1, '#9bd8c8', 4], [22, 20, .011, 4, '#6fc48f', 9]]) {
        g.beginPath(); g.moveTo(0, HY + 8); for (let x = 0; x <= W + 10; x += 10) { const u = x + this.cam * par; g.lineTo(x, HY - b - a * Math.sin(u * f + p) - a * .4 * Math.sin(u * f * 2.3 + p)); } g.lineTo(W + 10, HY + 8); g.fillStyle = col; g.fill();
      }
    }
    ground(dist) {
      const g = this.g, W = this.W; g.fillStyle = this.grass; g.fillRect(0, HY, W, 720 - HY);
      const y = z => HY + F * H / z; g.fillStyle = 'rgba(255,255,255,.10)';
      for (let s = Math.floor((dist + 3) / 6) * 6; s < dist + 90; s += 6) { const far = s + 3 - dist, near = Math.max(3, s - dist); if (far > near) g.fillRect(0, y(far), W, y(near) - y(far)); }
      /* Sample the wavy edge at fixed places on the road, or it would shimmer. */
      const zs = []; for (let s = Math.ceil((dist + 3.4) / .4) * .4; s < dist + 26; s += .4) zs.push(s - dist); for (let s = Math.ceil((dist + 26) / 3) * 3; s < dist + 130; s += 3) zs.push(s - dist); zs.push(500);
      const edge = (side, z, extra) => { const s = z + dist; return side * (RW + extra + (z > 200 ? 0 : .16 * Math.sin(s * .9 + side) + .1 * Math.sin(s * 2.1))); };
      for (const [extra, col] of [[.32, '#b5793f'], [0, '#f0c982']]) { const a = [this.P(edge(-1, 3.4, extra), 0, 3.4)], b = [this.P(edge(1, 3.4, extra), 0, 3.4)]; for (const z of zs) { a.push(this.P(edge(-1, z, extra), 0, z)); b.push(this.P(edge(1, z, extra), 0, z)); } poly(g, a.concat(b.reverse()), col); }
      for (let i = Math.ceil((dist + 3.6) / .7); i < (dist + 42) / .7; i++) { const [x, py, k] = this.P((hash(i, 1) * 2 - 1) * 3.6, 0, i * .7 - dist); ell(g, x, py, k * (.08 + hash(i, 2) * .17), k * .045, hash(i, 3) < .5 ? '#dfb168' : '#f9dda3'); }
    }
    scenery(items, dist) {
      const g = this.g;
      for (let i = Math.ceil((dist + 2.6) / 3.2); i * 3.2 < dist + 88; i++) for (const side of [-1, 1]) for (const row of [0, 1]) {
        const z = i * 3.2 - dist + (side + 1) * .7 + row * 1.1, key = i * 4 + side + row * 2 + 1;
        if (row && hash(key, 9) < .35) continue;
        items.push([z, () => {
          const [x, y, k] = this.P(side * (RW + 2.1 + hash(key, 4) * 2.2 + row * 4.6), 0, z); if (x < -2 * k || x > this.W + 2 * k) return;
          g.globalAlpha = Math.max(0, Math.min(1, (88 - z) / 14)); const s = k * (.85 + hash(key, 6) * .3);
          g.drawImage(this.trees[Math.floor(hash(key, 5) * 3)], x - TREE_W / 2 * s, y - (TREE_H - .3) * s, TREE_W * s, TREE_H * s); g.globalAlpha = 1;
        }]);
      }
      for (let i = Math.ceil((dist + 3) / .8); i * .8 < dist + 24; i++) {
        const z = i * .8 - dist; items.push([z, () => {
          const [x, y, k] = this.P((hash(i, 11) < .5 ? -1 : 1) * (RW + .75 + hash(i, 12) * 3), 0, z);
          if (hash(i, 13) < .6) { for (const d of [-.1, 0, .1]) limb(g, [[x + d * k, y], [x + d * 1.8 * k, y - .24 * k]], k * .04, '#3f9440'); return; }
          limb(g, [[x, y], [x, y - .22 * k]], k * .03, '#3f9440'); const col = ['#fff', '#ff9ec4', '#ffe066'][Math.floor(hash(i, 14) * 3)];
          for (let j = 0; j < 5; j++) ell(g, x + Math.cos(j * 1.257) * .08 * k, y - .27 * k + Math.sin(j * 1.257) * .08 * k, .06 * k, .06 * k, col); ell(g, x, y - .27 * k, .045 * k, .045 * k, '#ffb52e');
        }]);
      }
    }
    fade(d) { this.g.globalAlpha = Math.max(0, Math.min(1, (70 - d) / 6)); }
    log(t) {
      const g = this.g, z = t.d + PZ, r = .56, L = this.P(t.a, r, z), Q = this.P(t.b, r, z), k = L[2], w = Math.max(1.4, k * .05), mid = (L[0] + Q[0]) / 2; this.fade(t.d);
      ell(g, mid, this.P(0, 0, z)[1], (Q[0] - L[0]) * .53, k * .16, 'rgba(90,50,20,.3)'); rr(g, L[0], L[1] - r * k, Q[0] - L[0], 2 * r * k, r * k * .6, '#a9683a', O, w);
      for (let i = 0; i < 3; i++) limb(g, [[L[0] + k * (.4 + i * .16), L[1] + (-.45 + i * .42) * r * k], [Q[0] - k * (.7 + .2 * (i % 2)), L[1] + (-.45 + i * .42) * r * k]], w * .7, '#7d4726');
      const ex = Q[0] - r * k * .35; ell(g, ex, Q[1], r * k * .66, r * k, '#f1c98d', O, w); ell(g, ex, Q[1], r * k * .4, r * k * .62, null, '#b97b45', w * .7); ell(g, ex, Q[1], r * k * .15, r * k * .25, '#b97b45');
      for (const u of t.full ? [.12, .37, .62] : [.2, .48]) ell(g, L[0] + (Q[0] - L[0]) * u, L[1] - r * k, k * .3, k * .13, '#6cc24a', O, w * .7);
    }
    slime(t, time) {
      const g = this.g, [x, y, k] = this.P(t.x, 0, t.d + PZ), w = .055, hop = Math.sin(time * 7 + t.phase), sx = .82 * (1 - hop * .05), sy = .82 * (1 + hop * .07), [col, hi] = t.look ? ['#b184f0', '#dcc4ff'] : ['#ff7d6b', '#ffc2b3']; this.fade(t.d);
      ell(g, x, y, k * .95, k * .15, 'rgba(90,50,20,.32)'); g.save(); g.translate(x, y); g.scale(k * sx, k * sy);
      for (const s of [-1, 1]) poly(g, [[s * .62, -1.35], [s * .98, -1.98], [s * .28, -1.62]], '#ffe9b8', O, w);
      g.beginPath(); g.moveTo(-1, -.08); g.bezierCurveTo(-1.15, -1.2, -.6, -1.75, 0, -1.75); g.bezierCurveTo(.6, -1.75, 1.15, -1.2, 1, -.08); g.quadraticCurveTo(.75, .1, .5, -.02); g.quadraticCurveTo(.25, .12, 0, 0); g.quadraticCurveTo(-.25, .12, -.5, -.02); g.quadraticCurveTo(-.75, .1, -1, -.08); paint(g, col, O, w); ell(g, -.45, -1.35, .24, .13, hi, null, 0, -.5);
      for (const s of [-1, 1]) { ell(g, s * .36, -.98, .25, .29, '#fff', O, w * .8); ell(g, s * .36, -.9, .11, .15, O); limb(g, [[s * .66, -1.36], [s * .14, -1.2]], .09, O); }
      g.beginPath(); g.moveTo(-.48, -.56); g.quadraticCurveTo(0, -.66, .48, -.56); g.quadraticCurveTo(.3, -.14, 0, -.14); g.quadraticCurveTo(-.3, -.14, -.48, -.56); paint(g, '#6b1f3a', O, w * .8); for (const s of [-1, 1]) poly(g, [[s * .34, -.58], [s * .14, -.61], [s * .23, -.4]], '#fff'); g.restore();
    }
    /* Shots leave the raised blaster and settle onto the true line of fire. */
    bullet(b) { const u = Math.max(0, 1 - (b.d - .5) / 6), [x, y, k] = this.P(b.x + .6 * u, b.y + .85 * u, b.d + PZ), r = Math.max(2.5, k * .13); this.g.globalAlpha = 1; ell(this.g, x, y, r, r, '#ffe14d', O, Math.max(1, k * .03)); ell(this.g, x - r * .25, y - r * .3, r * .35, r * .3, '#fff'); }
    effect(f) {
      const g = this.g, u = f.age / f.life, [x, y, k] = this.P(f.x, f.y, f.d + PZ); g.globalAlpha = Math.min(1, (1 - u) * 2);
      if (f.type === 'pop') { burst(g, x, y, k * (.5 + u * .7), 9, .1, '#ffd23e', O, k * .04); burst(g, x, y, k * (.25 + u * .4), 9, .1, '#fff'); }
      else if (f.type === 'blob') ell(g, x, y, k * f.size * (1 - u * .5), k * f.size * (1 - u * .5), f.col, O, k * .03);
      else if (f.type === 'dust') ell(g, x, y, k * f.size * (.6 + u), k * f.size * .8 * (.6 + u), '#fbe7bd', '#cf9f5e', 2);
      else if (f.type === 'spark') burst(g, x, y, k * .28 * (1 - u * .5), 6, f.age * 6, '#fff', O, k * .03);
      else if (f.type === 'text') { g.font = `800 ${Math.max(20, Math.min(44, k * .55))}px "Yuanti SC","PingFang SC",sans-serif`; g.textAlign = 'center'; g.lineWidth = 7; g.lineJoin = 'round'; g.strokeStyle = O; g.strokeText(f.text, x, y - u * 34); g.fillStyle = '#ffe14d'; g.fillText(f.text, x, y - u * 34); }
      g.globalAlpha = 1;
    }
    player(view) {
      const g = this.g, game = view.game, [x, ground, s] = this.P(game.x, 0, PZ), y = this.P(game.x, game.y, PZ)[1], k = s * 1.72 / 180, shrink = 1 - Math.min(.55, game.y * .22);
      g.globalAlpha = 1; ell(g, x, ground + 3, 84 * k * shrink, 17 * k * shrink, 'rgba(120,70,25,.35)');
      runner(g, x, y, k, { phase: view.phase, air: game.y > 0, lean: game.vx * .022, tumble: view.tumble, kick: view.kick });
    }
    hud(game, steer) {
      const g = this.g, W = this.W, font = '"Yuanti SC","PingFang SC",sans-serif';
      const card = (x, title, value, right) => { rr(g, x, 26, 204, 74, 16, '#fff8e6', O, 3); g.textAlign = right ? 'right' : 'left'; const tx = x + (right ? 184 : 20); g.font = '600 17px ' + font; g.fillStyle = '#9a6238'; g.fillText(title, tx, 52); g.font = '800 34px ' + font; g.fillStyle = O; g.fillText(value, tx, 87); };
      card(30, 'Score', String(game.score)); card(W - 234, 'Distance', Math.floor(game.dist) + ' m', true);
      g.beginPath(); g.arc(W / 2, 560, 132, Math.PI * .36, Math.PI * .64); g.strokeStyle = 'rgba(255,255,255,.8)'; g.lineWidth = 6; g.lineCap = 'round'; g.stroke();
      const a = Math.PI * (.5 - steer * .14); ell(g, W / 2 + 132 * Math.cos(a), 560 + 132 * Math.sin(a), 10, 10, '#e8553f', O, 3);
    }
  }
  root.ForestArt = ForestArt;
})(window);
