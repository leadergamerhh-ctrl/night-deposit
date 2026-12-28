// Stand-in people for testing. They see and hear only what a person could, react late, and touch only the page's own keys and the mouse look.
(() => {
	const KEY = (c, v) => dispatchEvent(new KeyboardEvent(v ? 'keydown' : 'keyup', { code: c })), clampA = a => Math.atan2(Math.sin(a), Math.cos(a)), DT = 1 / 30;
	const PEOPLE = {
		clumsy: { react: .65, turn: 2.8, sneak: .55, hide: .55, miss: .3, sd: .3, tools: .4, creep: .15, shut: .05, wait: 12, look: 7, bag: [1, 2, 7] },
		decent: { react: .4, turn: 4.5, sneak: .95, hide: .95, miss: .12, sd: .15, tools: .85, creep: .55, shut: .6, wait: 45, look: 3.5, bag: [1, 2, 7, 4] },
		expert: { react: .25, turn: 7, sneak: 1, hide: 1, miss: .03, sd: .07, tools: 1, creep: 1, shut: 1, wait: 70, look: 1, bag: [7, 7, 1, 4] }
	};
	const EXITS = [[2.75, 10.05], [1.2, 3.1], [-2.95, .62]];
	class Person {
		constructor(kind, way, seed, first) {
			this.k = PEOPLE[kind]; this.kind = kind; this.way = way; this.s = seed * 7919 + 13; this.j = nr.job; this.known = {}; this.think = 0; this.path = []; this.held = new Set(); this.doing = 'watching'; this.why = ''; this.idle = this.k.look * (first ? 1 : .4); this.buf = nr.R._malloc(4096); this.nooks = []; { const n = nr.R._nr_covers(this.buf), v = new Float32Array(nr.R.HEAP8.buffer, this.buf, n * 2); for (let i = 0; i < n; i++) this.nooks.push([v[i * 2], v[i * 2 + 1]]); }
			this.detour = first && kind === 'clumsy' ? [[[2.9, 7.4], [.4, 7.2]], [[-1.1, 4.6], [3.1, 5.3]], [[1.5, 2.2], [2.9, 4.5]]][way] : []; this.tick = 0; this.next = 0; this.hideFor = 0; this.waited = 0; this.swing = null; this.traps = 0;
		}
		free() { for (const c of [...this.held]) this.key(c, false); nr.R._free(this.buf); }
		rnd() { this.s = (this.s * 1103515245 + 12345) & 0x7fffffff; return this.s / 0x7fffffff; }
		gauss() { return (this.rnd() + this.rnd() + this.rnd() - 1.5) * 1.15; }
		key(c, v) { if (v === this.held.has(c)) return; v ? this.held.add(c) : this.held.delete(c); KEY(c, v); }
		tap(c) { if (this.held.has(c)) this.key(c, false); KEY(c, true); this.up = c; }
		stop() { for (const c of ['KeyW', 'KeyA', 'KeyD', 'KeyS', 'ShiftLeft']) this.key(c, false); }
		crouch(v) { if (this.j.crouch !== v && this.j.S[0] === 1) this.tap('KeyC'); }
		route(x, y) { const S = this.j.S, n = nr.R._nr_path(S[2], S[3], x, y, this.buf, 500), v = new Float32Array(nr.R.HEAP8.buffer, this.buf, n * 2), P = []; for (let i = 0; i < n; i++) P.push([v[i * 2], v[i * 2 + 1]]); return P; }
		len(P, x, y) { let L = 0; for (const [a, b] of P) { L += Math.hypot(a - x, b - y); x = a; y = b; } return P.length ? L : 99; }
		face(x, y, dt, pitch = -.08) { const S = this.j.S, d = clampA(Math.atan2(-(x - S[2]), y - S[3]) - this.j.yaw), m = this.k.turn * dt; this.j.yaw += Math.max(-m, Math.min(m, d)); this.j.pitch += Math.max(-m, Math.min(m, pitch - this.j.pitch)); return Math.abs(d); }
		look() { // what can be seen or heard from here
			const S = this.j.S, R = nr.R; for (const id in this.known) this.known[id].age += this.k.react; this.men = [];
			for (let i = 0; i < Math.min(6, S[39]); i++) { const b = 56 + i * 14, g = { id: S[b], x: S[b + 1], y: S[b + 2], fx: S[b + 3], fy: S[b + 4], task: S[b + 5], wind: S[b + 8], stag: S[b + 9], police: S[b + 11], age: 0 }, d = Math.hypot(g.x - S[2], g.y - S[3]), w = R._nr_walls(S[2], S[3], g.x, g.y), see = R._nr_sees(S[2], S[3], S[5] ? 1 : 1.6, g.x, g.y, 1.5); if (see || d < 7.5 / (1 + .35 * w)) this.known[g.id] = g; }
			for (const id in this.known) { const g = this.known[id]; if (g.age > 5 || g.task === 6) continue; g.d = Math.hypot(g.x - S[2], g.y - S[3]); g.walk = g.d < 7 ? Math.max(g.d, this.len(this.route(g.x, g.y), S[2], S[3])) : g.d; const ux = (S[2] - g.x) / (g.d || 1), uy = (S[3] - g.y) / (g.d || 1); g.front = g.fx * ux + g.fy * uy; g.sees = R._nr_sees(g.x, g.y, 1.6, S[2], S[3], S[5] ? 1 : 1.6); this.men.push(g); } this.men.sort((a, b) => a.d - b.d);
		}
		exposed(x, y) { return this.men.some(g => { const d = Math.hypot(g.x - x, g.y - y); return d < 1.2 || (d < 7 && ((x - g.x) * g.fx + (y - g.y) * g.fy) / d > .4 && nr.R._nr_sees(g.x, g.y, 1.6, x, y, .9) && !this.nooks.some(n => Math.hypot(n[0] - x, n[1] - y) < .4)); }); }
		shelter() { const S = this.j.S; let best = null, low = 1e9; for (const n of this.nooks) { const P = this.route(...n), L = this.len(P, S[2], S[3]), v = L + (this.exposed(...n) ? 6 : 0) + this.men.reduce((a, g) => a + Math.max(0, 3 - Math.hypot(g.x - n[0], g.y - n[1])) * 1.4, 0); if (v < low) { low = v; best = n; } } return best; }
		decide() {
			const S = this.j.S, k = this.k, chasers = this.men.filter(g => g.task === 3 && g.age < 2), near = this.men[0], late = S[24] && S[25] < 14; this.looted = S[51] && S[52] && S[53];
			if (this.idle > 0 && !chasers.length) { this.goal = null; this.doing = 'looking round'; return; }
			if (chasers.length) { this.tool = null; const c = chasers[0]; if (!this.nerve) this.nerve = this.rnd() < (this.kind === 'clumsy' ? .55 : 1) ? 'stand' : 'run'; const weak = S[7] <= 2 || chasers.length > 1; if (weak && this.bag(2) >= 0 && this.rnd() < k.tools) this.tool = { slot: this.bag(2), x: S[2], y: S[3], feet: true }; if (c.d < 2.3 && (!weak || c.d < 1.7) && (this.nerve === 'stand' || c.d < 1.3)) { this.doing = 'fighting'; this.goal = 'fight'; this.foe = c.id; return; } this.goal = EXITS[this.way]; this.run = true; this.doing = 'running'; return; }
			this.nerve = null; this.run = false; if (late) { this.goal = EXITS[this.way]; this.run = true; this.doing = 'beating the police'; return; }
			const back = near && near.task === 0 && near.d < 3.2 && near.front < .1 && !nr.R._nr_walls(S[2], S[3], near.x, near.y); if (back && (this.stalk === near.id || this.rnd() < k.creep * .5)) { this.stalk = near.id; this.goal = [near.x - near.fx * .75, near.y - near.fy * .75]; this.doing = 'creeping up'; return; } this.stalk = 0;
			const danger = near && !S[16] && ((near.sees && near.front > .3 && near.d < 7) || (near.walk < 3.6 && near.front > -.2) || this.men.some(g => g.task === 2 && g.walk < 6));
			if (this.hiding) { this.hideFor += k.react; if ((!near || near.walk > 4.6 || (near.front < -.3 && near.walk > 3.2) || this.hideFor > 16) && this.hideFor > 1.2) this.hiding = null; else if (near && near.task === 2 && near.d < 2.2 && this.rnd() < .3) this.hiding = this.shelter(); }
			else if (danger && (this.nervy ??= this.rnd() < k.hide)) { const bait = this.bag(1) >= 0 ? 1 : 3; if (this.bag(bait) >= 0 && this.rnd() < k.tools * .5 && !S[23 + 1] && this.throwAway(bait)) return; this.hiding = this.shelter(); this.hideFor = 0; } if (!danger) this.nervy = undefined;
			if (this.hiding) { this.goal = this.hiding; this.doing = 'hiding'; return; }
			let g = this.detour[0] || (S[21] ? this.looted ? EXITS[this.way] : [-3.05, 9.4] : [-3.05, 9.4]); this.doing = this.detour[0] ? 'lost' : this.looted ? 'leaving' : Math.hypot(S[2] + 3.05, S[3] - 9.4) < .8 ? 'at the safe' : 'crossing';
			const trap = this.bag(7), door = [[-.9, 7.85], [-3.1, 7.55]].find(d => Math.hypot(d[0] - S[2], d[1] - S[3]) < 1.25 && S[3] > 7.1 && S[2] < -.3); if (trap >= 0 && door && !this.looted && this.rnd() < k.tools && this.trapAt !== door[1] && !nr.R._nr_walls(S[2], S[3], ...door)) { this.trapAt = door[1]; this.tool = { slot: trap, x: door[0], y: door[1] }; return; }
			if (this.kind !== 'clumsy' && this.waited < k.wait && Math.hypot(g[0] - S[2], g[1] - S[3]) > 1.2 && this.men.some(m => m.task === 0 && Math.hypot(m.x - g[0], m.y - g[1]) < 3.4)) { this.waited += k.react; g = this.shelter() || g; this.doing = 'waiting'; } this.goal = g;
		}
		bag(type) { const S = this.j.S; for (let i = 0; i < S[38]; i++) if (S[40 + i] === type) return i; return -1; }
		throwAway(type) { const S = this.j.S; if (this.tick - (this.threw ?? -999) < 240) return false; for (let i = 0; i < 12; i++) { const a = this.rnd() * 6.28, r = 3.6 + this.rnd() * 2, x = S[2] + Math.cos(a) * r, y = S[3] + Math.sin(a) * r; if (nr.R._nr_lands(x, y) && nr.R._nr_sees(S[2], S[3], 1.4, x, y, .3) && Math.hypot(x + 3, y - 9.4) > 3) { this.threw = this.tick; this.tool = { slot: this.bag(type), x, y }; return true; } } return false; }
		walk(dt) {
			const S = this.j.S; this.crouch(!this.run && (this.sly ??= this.rnd() < this.k.sneak)); if (this.rnd() < dt * .15) this.sly = undefined; this.key('ShiftLeft', !!this.run); const [x, y] = this.goal;
			if (Math.hypot(x - S[2], y - S[3]) < (this.stalk ? .25 : .16)) { this.key('KeyW', false); return true; } if (!this.path.length || Math.hypot(this.path.at(-1)[0] - x, this.path.at(-1)[1] - y) > .3 || this.stuck > 25) { this.path = this.route(x, y); this.stuck = 0; }
			while (this.path.length > 1 && Math.hypot(this.path[0][0] - S[2], this.path[0][1] - S[3]) < .14) this.path.shift(); const q = this.path[0]; if (!q) return true; const e = this.face(q[0], q[1], dt); this.key('KeyW', e < .5); if (S[30] === 5 && this.tick % 12 === 0) { if (!S[44 + S[31]]) { this.door = S[31]; this.from = [S[2], S[3]]; this.tap('KeyE'); } else if (this.door === S[31] && !this.run && Math.hypot(this.from[0] - S[2], this.from[1] - S[3]) > 1.2) { this.door = -1; if (this.rnd() < this.k.shut) this.tap('KeyE'); } } this.stuck = this.held.has('KeyW') && S[4] < .1 && !S[11] ? (this.stuck || 0) + 1 : 0; return false;
		}
		fight(dt) {
			const S = this.j.S; let g = null; for (let i = 0; i < Math.min(6, S[39]); i++) if (S[56 + i * 14] === this.foe) { const b = 56 + i * 14; g = { x: S[b + 1], y: S[b + 2], task: S[b + 5], wind: S[b + 8], stag: S[b + 9], aim: S[b + 12] }; } if (!g || g.task === 6) return; const d = Math.hypot(g.x - S[2], g.y - S[3]); this.face(g.x, g.y, dt); this.key('KeyW', d > 1.35 && !g.wind); this.key('ShiftLeft', false); this.crouch(false);
			if (g.wind > 0 && !g.aim) { if (!this.swing) this.swing = { at: Math.max(.03, .13 + this.gauss() * this.k.sd), age: 0 }; this.swing.age += dt; if (g.wind <= this.swing.at && this.swing.age > this.k.react * .55) this.key('KeyV', true); return; } if (this.swing) { this.swing = null; this.beat = .12; return; } if ((this.beat = (this.beat || 0) - dt) > 0) return; this.key('KeyV', false);
			if (d < 1.45) { if (g.stag <= .3 && this.kind !== 'clumsy' && S[10] > .5 && this.rnd() < .5) { this.tap('KeyF'); this.beat = .52; } else if (this.rnd() < .7) { this.tap('Space'); this.beat = .44 + this.k.react * .3; } else this.beat = .3; }
		}
		use(dt) { // aim, then throw or set
			const S = this.j.S, t = this.tool; this.stop(); if (t.slot >= S[38] || (t.t = (t.t || 0) + dt) > 2.5) { this.tool = null; return; } if (this.j.slot !== t.slot) return this.tap('Digit' + (t.slot + 1)); const d = Math.hypot(t.x - S[2], t.y - S[3]), pitch = t.feet ? -1.25 : -Math.atan2(this.j.eye, Math.max(.3, d)), e = t.feet ? 0 : this.face(t.x, t.y, dt, pitch); if (t.feet) this.face(S[2] - Math.sin(this.j.yaw), S[3] + Math.cos(this.j.yaw), dt, pitch); if (e < .06 && Math.abs(this.j.pitch - pitch) < .05) { this.tap('KeyG'); this.traps++; this.tool = null; }
		}
		dial(dt) {
			const S = this.j.S, near = this.men?.[0]; this.crouch(true); if (near && near.task < 3 && near.walk < 5 && near.front > 0 && this.rnd() < dt * 4 && this.kind !== 'clumsy') { this.stop(); this.tap('KeyS'); this.hiding = this.shelter(); this.hideFor = 0; return; }
			const want = S[19] % 2 ? 'KeyA' : 'KeyD', other = want === 'KeyA' ? 'KeyD' : 'KeyA'; if ((this.rest = (this.rest || 0) - dt) > 0) return;
			if (this.heard !== undefined) { if ((this.heard -= dt) > 0) return; this.heard = undefined; if (S[19] === 2) { this.stop(); this.tap('KeyE'); this.rest = .5; } else { this.key(want, false); this.tap(other); this.rest = .2; } return; }
			if (this.j.gateT > .4 && this.j.lastDir === (want === 'KeyD' ? 1 : -1)) { if (this.missed === undefined) this.missed = this.rnd() < this.k.miss; if (!this.missed) { this.heard = this.k.react * (.7 + this.rnd() * .7); return; } } else if (this.j.gateT <= 0) this.missed = undefined; this.key(other, false); this.key(want, true);
		}
		step() {
			const j = this.j, dt = DT, S = j.S; this.tick++; if (j.reading && !(this.tick % 9)) document.querySelector('.letter .btn')?.click(); if (this.up) { const c = this.up; this.up = null; if (!(c === 'KeyE' && S[0] === 0)) KEY(c, false); }
			if (S[0] === 0) { const t = document.querySelector('#goal span').textContent, go = /Hold/.test(t); this.waited += dt; if (this.idle > 0) this.idle -= dt; else if (!this.held.has('KeyE') && (go ? (this.sure = (this.sure || 0) + dt) > this.k.react : this.waited > this.k.wait)) this.key('KeyE', true); else if (this.held.has('KeyE') && !go && this.kind !== 'clumsy' && this.waited < 70) { this.key('KeyE', false); this.sure = 0; } if (!go) this.sure = 0; this.enterWait = this.waited; return; }
			if (!this.in) { this.in = true; this.stop(); this.key('KeyE', false); this.idle = this.k.look * .6; this.waited = 0; } if (S[0] !== 1 || j.out) { this.stop(); return; } this.idle -= dt; if ((this.think -= dt) <= 0) { this.think = this.k.react; this.look(); if (!S[11] && !this.tool) this.decide(); }
			if (S[11]) { this.stop(); this.key('KeyV', false); return; } if (this.goal === 'fight') return this.fight(dt); this.key('KeyV', false); if (this.tool) return this.use(dt); if (j.dial) { if (this.hiding || this.run || this.stalk) { this.stop(); this.tap('KeyS'); return; } return this.dial(dt); } if (!this.goal) return this.stop();
			if (this.doing === 'at the safe' && Math.hypot(S[2] + 3.05, S[3] - 9.4) < .45) { this.stop(); if (this.face(-3.05, 10.5, dt) < .15 && (S[21] ? S[30] === 7 : S[30] === 6)) this.tap('KeyE'); return; }
			if (this.stalk && S[30] === 8) { this.stop(); return this.tap('KeyE'); } const there = this.walk(dt); if (this.run && (S[30] === 2 || S[30] === 9)) { this.stop(); return this.tap('KeyE'); }
			if (this.hiding || this.doing === 'waiting') { if (there) this.crouch(true); return; } if (this.detour[0] && Math.hypot(this.detour[0][0] - S[2], this.detour[0][1] - S[3]) < .4) { this.detour.shift(); this.idle = 2.5; return; }
			if (this.looted && S[30] === 2 && there) this.tap('KeyE');
		}
	}
	// One night from the street to the newspaper, stepped as fast as the machine allows.
	window.playNight = (kind, way, first, seed, bag) => {
		nr.hold = true; if (nr.mode === 'job') nr.job.end(); nr.setWay(way); nr.bag.length = 0; nr.bag.push(...(bag || PEOPLE[kind].bag)); nr.startJob(seed); const j = nr.job, a = window.__p = new Person(kind, way, seed, first), cash0 = nr.save.cash; let seen = '', S = j.S, hp = S[35], heard = 0; const was = j.cue.bind(j), told = {}; j.cue = (k, ...q) => { heard |= k === 41 ? 1 : k === 43 ? 2 : k === 45 ? 4 : k === 7 && !q[0] ? 8 : k === 10 ? 16 : 0; if (k === 5 && !seen) seen = a.doing; was(k, ...q); }; let n = 0;
		while (nr.mode === 'job' && n < 30 * 900) { a.step(); nr.step(DT); n++; S = j.S; if (S[0] === 1) hp = S[7]; } a.free(); nr.held.clear(); const got = nr.save.cash - cash0, r = { ok: got > 0, got, caught: !!j.out?.caught, time: n * DT, outside: a.enterWait || 0, seen, hp, police: j.log.police, downed: j.log.downed, used: a.traps, events: heard, stuck: nr.mode === 'job' ? `${a.doing} at ${S[2].toFixed(1)},${S[3].toFixed(1)}` : '' }; if (r.stuck) j.end(); return r;
	};
	window.freshStory = level => { nr.hold = true; nr.R._nr_forget(); Object.assign(nr.save, { cash: 0, night: 0, finds: [], won: false, best: 0 }); nr.opt.level = level; nr.goTitle(true); };
	window.goTo = (x, y, r = .14, seconds = 25) => { // plain steering for the feature tests; opens doors on the way
		const j = nr.job, b = nr.R._malloc(4096), n = nr.R._nr_path(j.S[2], j.S[3], x, y, b, 500), P = new Float32Array(nr.R.HEAP8.buffer, b, n * 2).slice(); nr.R._free(b); nr.held.add('KeyW'); let k = 0; for (let i = 0; i < n; i++) while (k++ < seconds * 30 && Math.hypot(P[i * 2] - j.S[2], P[i * 2 + 1] - j.S[3]) > (i === n - 1 ? r : .12)) { j.yaw = Math.atan2(-(P[i * 2] - j.S[2]), P[i * 2 + 1] - j.S[3]); if (j.S[30] === 5 && !j.S[44 + j.S[31]]) j.use(); nr.step(DT); } nr.held.delete('KeyW'); nr.step(DT); return Math.hypot(x - j.S[2], y - j.S[3]);
	};
	window.goIn = (way = 0, bag = [], seed = 5) => { nr.hold = true; if (nr.mode === 'job') nr.job.end(); nr.setWay(way); nr.bag.length = 0; nr.bag.push(...bag); nr.startJob(seed); nr.step(.05, 3); nr.R._nr_use(); for (let i = 0; i < 500 && !nr.job.stage; i++) nr.step(.05); return nr.job; };
})();
