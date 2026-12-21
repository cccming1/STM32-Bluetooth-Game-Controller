/* Forest runner rules, without any drawing or input devices, so they can be tested.
 * Units are metres and seconds. d = distance ahead of the player. */
(function (root) {
  'use strict';
  const ROAD = 4, EDGE = 3.45, BODY = 0.35;
  const GRAVITY = 24.9, JUMP_SPEED = 10.7;            /* 2.3 m high, 0.86 s in the air */
  const AIR_TIME = 2 * JUMP_SPEED / GRAVITY;
  const LOG_H = 1.1, MONSTER_H = 1.35, MONSTER_R = 0.8;
  const SIDE_SPEED = 7.5, SIDE_TAU = 0.07;
  const BULLET_SPEED = 42, BULLET_RANGE = 48, FIRE_GAP = 0.22;
  const SPAWN_AT = 70, ROW_GAP = 1.15;                /* seconds: always enough to land and jump again */
  const KILL_POINTS = 50, STEP = 1 / 120;

  class RunnerGame {
    constructor(random = Math.random) {
      this.random = random;
      this.x = 0; this.vx = 0; this.y = 0; this.vy = 0;
      this.dist = 0; this.time = 0; this.kills = 0; this.dead = null;
      this.things = []; this.bullets = []; this.events = [];
      this.nextRow = 34; this.rows = 0; this.jumpWait = 0; this.fireWait = 0; this.fireTap = false; this.rest = 0;
    }
    get speed() { return 9 + 11 * (1 - Math.exp(-this.dist / 900)); }
    get score() { return Math.floor(this.dist) + this.kills * KILL_POINTS; }
    jump() { this.jumpWait = 0.15; }
    tapFire() { this.fireTap = true; }
    between(a, b) { return a + (b - a) * this.random(); }

    /* input: { steer: -1..1, fire: boolean } */
    update(seconds, input) {
      this.rest = Math.min(this.rest + seconds, 0.25);
      while (this.rest >= STEP && !this.dead) { this.rest -= STEP; this.step(STEP, input); }
    }
    step(dt, input) {
      const v = this.speed;
      this.time += dt; this.dist += v * dt;
      const steer = Math.max(-1, Math.min(1, input.steer || 0));
      this.vx += (steer * SIDE_SPEED - this.vx) * (1 - Math.exp(-dt / SIDE_TAU));
      this.x += this.vx * dt;
      if (Math.abs(this.x) > EDGE) { this.x = Math.sign(this.x) * EDGE; this.vx = 0; }

      if (this.jumpWait > 0) {
        if (this.y === 0) { this.vy = JUMP_SPEED; this.jumpWait = 0; this.events.push({ type: 'jump' }); }
        else this.jumpWait -= dt;
      }
      if (this.vy !== 0 || this.y > 0) {
        this.vy -= GRAVITY * dt; this.y += this.vy * dt;
        if (this.y <= 0) { this.y = 0; this.vy = 0; this.events.push({ type: 'land' }); }
      }

      this.fireWait -= dt;
      if ((input.fire || this.fireTap) && this.fireWait <= 0) {
        this.fireWait = Math.max(this.fireWait, -dt) + FIRE_GAP; this.fireTap = false;
        this.bullets.push({ x: this.x, y: this.y + 0.9, d: 0.5 });
        this.events.push({ type: 'fire' });
      }

      while (this.nextRow - this.dist <= SPAWN_AT) this.spawnRow();
      for (const t of this.things) {
        t.d -= v * dt;
        if (t.sway) t.x = t.home + t.sway * Math.sin(this.time * t.rate + t.phase);
      }
      for (const b of this.bullets) { b.d += BULLET_SPEED * dt; this.hit(b); }
      this.bullets = this.bullets.filter(b => !b.gone && b.d < BULLET_RANGE);
      this.things = this.things.filter(t => !t.gone && t.d > -4);

      for (const t of this.things) {
        if (Math.abs(t.d) > (t.kind === 'log' ? 0.55 : 0.6)) continue;
        const beside = t.kind === 'log' ? this.x + BODY < t.a || this.x - BODY > t.b : Math.abs(this.x - t.x) > MONSTER_R + BODY;
        if (!beside && this.y < (t.kind === 'log' ? LOG_H : MONSTER_H)) {
          this.dead = t.kind; this.events.push({ type: 'crash', by: t.kind }); break;
        }
      }
    }
    hit(b) {
      for (const t of this.things) {
        if (t.gone || b.gone || Math.abs(b.d - t.d) > 0.5) continue;
        if (t.kind === 'monster' && Math.abs(b.x - t.x) < MONSTER_R + 0.3 && b.y < 2.6) {
          t.gone = b.gone = true; this.kills++;
          this.events.push({ type: 'kill', x: t.x, d: t.d, look: t.look });
        } else if (t.kind === 'log' && b.x > t.a && b.x < t.b && b.y < LOG_H) {
          b.gone = true; this.events.push({ type: 'block', x: b.x, y: b.y, d: t.d });
        }
      }
    }
    monster(d, x) {
      const t = { kind: 'monster', d, x, home: x, look: this.random() < 0.5 ? 0 : 1, phase: this.random() * 6.28, sway: 0, rate: 0 };
      if (this.dist > 350 && this.random() < 0.35) { t.sway = this.between(0.6, 1.2); t.rate = this.between(1.4, 2.4); t.home = Math.max(-2, Math.min(2, x)); }
      this.things.push(t);
    }
    log(d, a, b) { this.things.push({ kind: 'log', d, a, b, full: a <= -ROAD + 0.2 && b >= ROAD - 0.2 }); }
    shortLog(d) { const w = this.between(1.8, 3.2), a = this.between(-ROAD + 0.1, ROAD - 0.1 - w); this.log(d, a, a + w); return [a, a + w]; }
    fullLog(d) { this.log(d, -ROAD + 0.1, ROAD - 0.1); }
    spawnRow() {
      const d = this.nextRow - this.dist, kind = this.random();
      if (this.rows < 3) [() => this.monster(d, 0), () => this.log(d, -2.2, 0.9), () => this.fullLog(d)][this.rows]();
      else if (kind < 0.34) this.monster(d, this.between(-2.9, 2.9));
      else if (kind < 0.5) { const x = this.between(-2.9, 0.1); this.monster(d, x); this.monster(d, this.between(x + 2.5, 2.9)); }
      else if (kind < 0.68) this.shortLog(d);
      else if (kind < 0.82) { const [a, b] = this.shortLog(d), left = a + ROAD, right = ROAD - b; this.monster(d, left > right ? (a - ROAD) / 2 : (b + ROAD) / 2); }
      else this.fullLog(d);
      this.rows++;
      const easy = 0.6 * Math.exp(-this.nextRow / 450);
      /* Speed at the row itself, so the time gap still holds when the player gets there. */
      const v = 9 + 11 * (1 - Math.exp(-(this.nextRow + 40) / 900));
      this.nextRow += v * (ROW_GAP + easy + this.random() * 0.75);
    }
  }
  root.RunnerGame = RunnerGame;
  root.RunnerRules = { ROAD, EDGE, BODY, AIR_TIME, LOG_H, MONSTER_H, MONSTER_R, KILL_POINTS, SPAWN_AT, ROW_GAP, SIDE_SPEED, JUMP_HEIGHT: JUMP_SPEED ** 2 / 2 / GRAVITY };
})(typeof window !== 'undefined' ? window : globalThis);
