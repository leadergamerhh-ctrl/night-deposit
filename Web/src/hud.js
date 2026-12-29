// Everything flat on the screen. It is made of things this city is made of: enamel street signs, punched time cards, brass tags.
// Each part stays away until it matters, then steps back again.
import { $, el, opt, clamp, clock, money, label, dev, caps, ACTIONS } from './core.js';
import { io, touchShow } from './input.js';
import { GOAL } from './rules.js';
const put = (e, v) => { const m = typeof v === 'string' && v.includes('{'), k = m ? v + dev.stamp : v; if (e.v_ !== k) { e.v_ = k; if (m) e.innerHTML = caps(v); else e.textContent = v; } }, on = (e, v) => { v = !!v; if (e.o_ !== v) { e.o_ = v; e.classList.toggle('on', v); } }, css = (e, k, v) => { const n = 's_' + k; if (e[n] !== v) { e[n] = v; e.style.setProperty(k, v); } }, cls = (e, c) => { if (e.c_ !== c) { if (e.c_) e.classList.remove(e.c_); e.c_ = c; if (c) e.classList.add(c); } };
const NAMES = ['Dot', 'Sal', 'Augie'], JOBS = ['locks', 'guns', 'drill and wheel'];
const TASK = ['waits outside', '', 'holds', 'gets a bag', 'loads a bag', 'fixes the drill', 'helps up', 'runs to the car', 'in the car', 'arrested'];
export const GUNPIC = ['<path d="M8 30h50v-9h-7l-3-6H30l-5 5H10l-2 4zM52 30l14 26-13 5-12-24zM41 37q2 8 10 6" />', '<path d="M2 27h100v7H2zM28 34h32v7H28zM102 25l20 3 24 14-3 11-28-10-14-9zM100 35q1 9 10 7"/>', '<path d="M2 24h36v5H2zM8 20h3v4H8zM36 20h50l8 3v11H36zM30 31h20v7H30zM94 25l18 2 32 9-2 16-26-8-22-8zM84 34l3 17 9-1-2-16z"/><circle cx="64" cy="45" r="13.5"/><circle cx="64" cy="45" r="4" fill="#0b0d12"/>', '<path d="M2 28h76v5H2zM78 25h28l40 8-2 14-34-8-32-3zM66 14h46v7H66zM76 21v5M102 21v5M104 35q2 9 10 6"/>'];
export const gunSvg = (i, w = 148) => `<svg viewBox="0 0 148 66" width="${w}" fill="currentColor" stroke="currentColor" stroke-width="1.5" stroke-linejoin="round">${GUNPIC[i & 3]}</svg>`;
const HTML = `
<div id="goal"><small></small><b></b><i></i></div>
<div id="alarm"><u></u><b></b><i><s></s></i></div>
<div id="crew">${NAMES.map((n, i) => `<div class="id"><b>${n}</b><span>${JOBS[i]}</span><i><s></s></i></div>`).join('')}</div>
<div id="notes"></div>
<div id="drillc"><b>Drill</b><i></i><span></span></div>
<div id="bags"><div></div><span></span></div>
<div id="me"><div id="steel"><s></s></div><div id="life">${'<i></i>'.repeat(20)}</div><div id="kit"></div></div>
<div id="gun"><div class="n"><b></b><span></span></div><div class="shape"></div><small></small></div>
<svg id="cross" viewBox="-50 -50 100 100"><circle r="1.3"/><g><path d="M0-6v-7"/><path d="M0 6v7"/><path d="M-6 0h-7"/><path d="M6 0h7"/></g></svg>
<svg id="hitm" viewBox="-20 -20 40 40"><path d="M-5-5-11-11M5-5 11-11M-5 5-11 11M5 5 11 11"/></svg>
<div id="dirs">${'<i></i>'.repeat(6)}</div>
<div id="eye"><svg viewBox="0 0 120 44"><path class="lid" d="M4 22Q60-14 116 22Q60 58 4 22Z"/><circle r="11" cx="60" cy="22"/></svg><span></span></div>
<div id="prompt"><div class="ring"><b></b></div><span></span></div>
<div id="keys"></div>
<div id="lockn">Click to look around</div>
<div id="spots"></div>
<div id="sub"></div>
<div id="big"><b></b><span></span></div>
<div id="down"><b>You are down</b><i><s></s></i><span></span></div>
<div id="wheel"><svg viewBox="-160 -160 320 320"></svg><b></b></div>
<div id="car"><div class="dialc"><svg viewBox="-60 -60 120 70"><path class="arc" d="M-50 0A50 50 0 0 1 50 0"/><g class="ticks">${Array.from({ length: 11 }, (_, i) => `<path d="M-50 0h${i % 5 ? 5 : 10}" transform="rotate(${i * 18})"/>`).join('')}</g><path class="hand" d="M4 0-42-1.2-42 1.2Z"/><circle r="5"/></svg><b></b><small>miles an hour</small></div><div class="heat"></div><i class="hp"><s></s></i></div>
<div id="dialui"><div class="g"><s></s></div><b></b><span></span></div>
<div id="mapbox"><canvas width="900" height="620"></canvas><p></p></div>
<div id="fpsn"></div>`;
const GOALHEAD = { Look: 'Take a look', GetIn: 'Way in', Safe: 'The safe', Drill: 'The drill', FixDrill: 'The drill', Power: 'The power', Loot: 'The goods', Bags: 'The bags', Hold: 'Hold out', Car: 'The car', Revive: 'Partner down', Drive: 'Get home', Clock: 'The time clock' };
export class Hud {
	constructor() {
		const h = this.h = $('#hud'); h.innerHTML = HTML; for (const id of ['goal', 'alarm', 'crew', 'notes', 'drillc', 'bags', 'me', 'gun', 'cross', 'hitm', 'dirs', 'eye', 'prompt', 'spots', 'sub', 'big', 'down', 'wheel', 'car', 'dialui', 'mapbox', 'fpsn', 'keys', 'lockn']) this[id] = h.querySelector('#' + id);
		this.pips = [...this.me.querySelectorAll('#life i')]; this.steel = this.me.querySelector('#steel s'); this.kit = this.me.querySelector('#kit'); this.cards = [...this.crew.children].map(c => ({ c, t: c.querySelector('span'), s: c.querySelector('s'), seen: 0, last: '' })); this.arcs = [...this.dirs.children].map(e => ({ e, t: 0, x: 0, y: 0 })); this.ticks = [...this.cross.querySelectorAll('g path')];
		this.spot = Array.from({ length: 14 }, () => { const e = el('div', 'spot', '<i></i><span></span>'); this.spots.append(e); return { e, i: e.children[0], t: e.children[1], used: false }; }); this.nSpot = 0; this.show = { me: 0, gun: 0, crew: 0, goal: 0, bags: 0 }; this.hot = {}; this.subs = []; this.hitT = 0; this.bigT = 0; this.keysT = 0; this.promptT = 0; this.wheelOn = false; this.none = { speed: 0 };
	}
	open(v) { this.h.hidden = !v; } wake(k, t = 4) { this.show[k] = Math.max(this.show[k] || 0, t); }
	say(who, text, len = 0) { if (!text) return; this.subs = this.subs.filter(s => s.who !== who).slice(-1); this.subs.push({ who, text, t: Math.max(len, 1.2 + text.length * .055) }); this.sub.v_ = null; }
	note(text, kind = '') { text = text.replace(/^(\{\w+\})\. /, '$1 '); if ([...this.notes.children].some(n => n.dataset.t === text && !n.classList.contains('out'))) return; const n = el('div', 'note ' + kind, ''); put(n, text); n.dataset.t = text; this.notes.append(n); while (this.notes.children.length > 4) this.notes.firstChild.remove(); setTimeout(() => n.classList.add('out'), 4200); setTimeout(() => n.remove(), 4800); }
	banner(b, s = '', t = 2.6) { put(this.big.children[0], b); put(this.big.children[1], s); on(this.big, false); void this.big.offsetWidth; on(this.big, true); this.bigT = t; }
	hit(kind) { cls(this.hitm, kind); on(this.hitm, false); void this.hitm.getBoundingClientRect(); on(this.hitm, true); this.hitT = kind === 'kill' ? .34 : .16; }
	hurtFrom(x, y) { const a = this.arcs.reduce((m, q) => q.t < m.t ? q : m); a.x = x; a.y = y; a.t = 1.5; }
	mark(p, view, kind, text = '', near = 1.2) { // a small sign at a place in the world; at the edge of the screen when it is behind you
		if (this.nSpot >= this.spot.length) return; const s = this.spot[this.nSpot], v = this.v3 ||= p.clone(); v.copy(p).project(view.cam); const back = v.z > 1; let x = v.x, y = v.y; if (back) { x = -x; y = -Math.abs(y) - .2; } const m = Math.max(Math.abs(x) / .90, Math.abs(y) / (y < 0 ? .74 : .80)), out = back || m > 1; if (out && m > 0) { x /= m; y /= m; }
		const d = p.distanceTo(view.cam.position); if (d < near && !out) return; this.nSpot++; let [X, Y] = this.clear((x + 1) * .5 * innerWidth, (1 - y) * .5 * innerHeight, Math.max(16, text.length * 3.8)); css(s.e, 'opacity', this.fine && Math.hypot(X - innerWidth / 2, Y - innerHeight / 2) < innerHeight * .12 ? '.22' : ''); css(s.e, 'transform', `translate(${X.toFixed(1)}px,${Y.toFixed(1)}px)`); cls(s.e, kind + (out ? 'Out' : '')); put(s.t, text || (d > 4 ? Math.round(d) + ' m' : '')); on(s.e, true); s.used = true;
	}
	clear(x, y, half = 21) { // a sign steps out from under the cards and off the other signs
		const P = this.placed ||= [], ins = (x, y) => x > 30 && x < innerWidth - 30 && y > 12 && y < innerHeight - 38, R = this.taken || [], hits = (x, y) => R.find(r => x > r[0] - half - 9 && x < r[2] + half + 9 && y > r[1] - 36 && y < r[3] + 12) || P.find(p => Math.abs(p[0] - x) < p[2] + half && Math.abs(p[1] - y) < 42);
		if (hits(x, y)) { let best = 1e9, bx = x, by = y; const xs = [x], ys = [y]; for (const r of R) { xs.push(r[0] - half - 10, r[2] + half + 10); ys.push(r[1] - 37, r[3] + 13); } for (const p of P) { xs.push(p[0] - p[2] - half - 1, p[0] + p[2] + half + 1); ys.push(p[1] - 43, p[1] + 43); } for (const a of xs) for (const b of ys) { const d = Math.hypot(a - x, b - y); if (d < best && ins(a, b) && !hits(a, b)) { best = d; bx = a; by = b; } } x = bx; y = by; }
		P.push([x, y, half]); return [x, y];
	}
	prompt_(text, key, busy, held) { // key: the name of an action, or a plain text
		if (!text) { if (this.promptT <= 0) on(this.prompt, false); return; } this.promptT = .12; on(this.prompt, true); const [ring, say] = this.prompt.children; put(ring.children[0], ACTIONS[key] ? label(key) : key); put(say, text); css(ring, '--k', (clamp(busy, 0, 1)).toFixed(3)); on(ring, held);
	}
	order(open, at, x, y) { // at: which slice; x, y: how far the stick or mouse has gone
		on(this.wheel, open); if (!open) { this.wheelOn = false; return; } if (!this.wheelOn) { this.wheelOn = true; const n = this.items.length; this.wheel.children[0].innerHTML = this.items.map((it, i) => { const a = i / n * 6.283 - 1.571, w = 3.1416 / n - .04, p = (r, b) => `${(Math.cos(b) * r).toFixed(1)} ${(Math.sin(b) * r).toFixed(1)}`; return `<g><path d="M${p(62, a - w)}L${p(140, a - w)}A140 140 0 0 1 ${p(140, a + w)}L${p(62, a + w)}A62 62 0 0 0 ${p(62, a - w)}Z"/><text x="${(Math.cos(a) * 101).toFixed(1)}" y="${(Math.sin(a) * 101 + 5).toFixed(1)}">${it.s}</text></g>`; }).join(''); this.slices = [...this.wheel.children[0].children]; }
		this.slices.forEach((s, i) => s.classList.toggle('on', i === at)); put(this.wheel.children[1], at >= 0 ? this.items[at].n : 'Give an order');
	}
	items = [{ s: 'Follow', n: 'Come with me', k: 0 }, { s: 'Hold', n: 'Hold that spot', k: 1 }, { s: 'Bag', n: 'Take the bags', k: 2 }, { s: 'Car', n: 'Get to the car', k: 4 }, { s: 'Help', n: 'Help me up', k: 3 }];
	// The keys that matter right now, in one small line at the bottom. The same list decides which buttons a touch screen shows.
	moment(s, d, o) {
		const run = s.sprinting ? 'Slide' : 'Crouch'; if (o.dialling) return ['dial', [], 'use crouch pause']; if (o.driving) return ['car', [['gas', 'Gas'], ['brake', 'Brake'], ['steer', 'Steer'], ['jump', 'Handbrake'], ['look', 'Look behind'], ['view', 'View'], ['horn', 'Horn'], this.promptT <= 0 && Math.abs(d.speed) < 3 && ['leave', 'Get out']], 'gas brake jump look view horn leave map pause'];
		if (s.down > 0) return ['down', [['fire', 'Shoot'], ['order', 'Hold: call for help']], 'fire aim order pause']; if (s.inCar) return ['seat', [['fire', 'Shoot'], ['use', 'Step out']], 'fire aim use reload pause'];
		if (!s.masked) return [o.calm && s.stage !== 0 ? 'walk' : 'look', [['mask', 'Hold: mask on'], ['sprint', 'Run'], ['crouch', run], ['map', 'Hold: map']], 'mask use crouch map pause'];
		if (s.bagKind > 0) return ['bag', [['bag', 'Throw the bag'], ['aim', 'Aim'], ['order', 'Order'], s.stage < 2 && ['crouch', run]], 'fire aim use crouch reload swap bag order shout map pause'];
		const kit = s.kits > 0 && s.deploy < 2; if (s.stage < 2) return ['quiet', [['crouch', run], ['melee', 'Knock down'], ['order', 'Order'], ['map', 'Hold: map']], `fire aim use crouch reload swap melee ${o.tool ? 'gadget ' : ''}order mask map pause`.replace(' mask', '')];
		return ['loud', [['aim', 'Aim'], ['crouch', run], ['swap', 'Change gun'], ['order', 'Order'], ['shout', 'Shout'], ['map', 'Hold: map']], `fire aim use crouch reload swap melee ${kit ? 'kit ' : ''}${o.tool ? 'gadget ' : ''}order shout map pause`];
	}
	hints(dt, s, d, o) {
		const [id, list, touch] = this.moment(s, d, o); touchShow(touch); if (this.keyId !== id) { this.keyId = id; this.keysT = 9; this.keys.classList.toggle('car', id === 'car'); } this.keysT = Math.max(0, this.keysT - dt); const show = opt.hints && dev.kind !== 'touch' && list.length && (opt.hints === 2 || this.keysT > 0); on(this.keys, show); cls(this.keys, this.keysT > 0 ? '' : 'rest'); if (show) { let t = ''; for (const q of list) if (q) t += `{${q[0]}} ${q[1]}\n`; const k = t + dev.stamp; if (this.keyIs !== k) { this.keyIs = k; this.keys.innerHTML = t.trim().split('\n').map(q => `<span>${caps(q)}</span>`).join(''); } }
		on(this.lockn, io.playing() && dev.kind === 'key' && !io.locked && !io.drag);
	}
	update(dt, s, R, o) { // o: driving, dialling, words, spread in pixels, yaw, ads, tools
		const S = this.show, drive = o.driving, loud = s.stage === 2; this.promptT -= dt; this.hints(dt, s, R.d || this.none, o); for (const n of this.notes.children) put(n, n.dataset.t); for (const k in S) S[k] = Math.max(0, S[k] - dt); if (s.hurtAgo < 6 || s.health < 60 || s.down) S.me = Math.max(S.me, .4); if (s.masked && (loud || s.aiming)) S.gun = Math.max(S.gun, .4); if (loud) S.me = Math.max(S.me, .2);
		on(this.me, S.me > 0 && !drive); on(this.gun, s.masked && S.gun > 0 && !drive && !o.dialling); on(this.cross, !drive && !o.dialling && !s.aiming && !s.down && !o.calm); on(this.crew, (loud || S.crew > 0) && !drive);
		const life = Math.ceil(s.health / 5); this.pips.forEach((p, i) => on(p, i < life)); cls(this.me, s.health < 30 ? 'low' : ''); css(this.steel, 'transform', `scaleX(${clamp(s.armour / (o.armour || 60), 0, 1).toFixed(3)})`);
		put(this.gun.querySelector('b'), Math.round(s.mag)); put(this.gun.querySelector('.n span'), Math.round(s.reserve)); cls(this.gun, s.mag <= (R.guns[s.gun]?.mag || 6) * .25 ? 'low' : ''); if (this.gunIs !== s.gun) { this.gunIs = s.gun; this.gun.querySelector('.shape').innerHTML = gunSvg(s.gun, 118); } put(this.gun.querySelector('small'), s.reloadLeft > 0 ? 'Loading' : s.mag < 1 ? (s.reserve > 0 ? 'Empty. ' + label('reload') : 'No rounds left') : R.guns[s.gun]?.name || '');
		const kit = []; if (s.masked && s.kits > 0 && s.deploy < 2) kit.push(`<span>${label('kit')} ${s.deploy ? 'Ammunition crate' : 'Doctor\'s bag'}</span>`); if (s.ropes < 6 || s.hostages) kit.push(`<span>Ropes ${s.ropes}</span>`); if (s.key) kit.push('<span>Watchman\'s key</span>'); if (o.tool) kit.push(`<span>${label('gadget')} ${o.tool}</span>`); const kh = kit.join(''); if (this.kh !== kh + dev.stamp) { this.kh = kh + dev.stamp; this.kit.innerHTML = kh.replace(/\{\w+\}/g, m => caps(m)); }
		const sp = clamp(o.spread, 0, 40); if (Math.abs((this.sp ?? -9) - sp) > .15) { this.sp = sp; [[0, -1], [0, 1], [-1, 0], [1, 0]].forEach((d, i) => this.ticks[i].setAttribute('transform', `translate(${(d[0] * sp).toFixed(1)} ${(d[1] * sp).toFixed(1)})`)); }
		if (this.hitT > 0 && (this.hitT -= dt) <= 0) on(this.hitm, false); if (this.bigT > 0 && (this.bigT -= dt) <= 0) on(this.big, false);
		for (const a of this.arcs) { if (a.t <= 0) { on(a.e, false); continue; } a.t -= dt; const w = Math.atan2(-(a.x - s.x), a.y - s.y) - o.yaw; css(a.e, 'transform', `rotate(${(-w * 57.3).toFixed(1)}deg)`); css(a.e, 'opacity', clamp(a.t, 0, 1).toFixed(2)); on(a.e, true); }
		// goal
		const g = GOAL[s.goal] || 'None', words = o.goal || ''; if (this.goalIs !== words) { this.goalIs = words; S.goal = 9; this.goal.classList.remove('new'); void this.goal.offsetWidth; this.goal.classList.add('new'); } put(this.goal.children[0], o.goalHead || GOALHEAD[g] || ''); put(this.goal.children[1], words); put(this.goal.children[2], o.goalNote || ''); on(this.goal, words && (S.goal > 0 || loud || drive || o.goalNote));
		// waves
		const ph = s.phase, A = this.alarm.children, left = s.phaseLeft; on(this.alarm, loud && ph > 0 || s.called && s.stage === 1); if (loud) { cls(this.alarm, ['', 'first', 'warn', 'hot', 'rest', 'hot'][ph] || ''); put(A[1], ph === 1 ? 'Patrolmen on the way' : ph === 2 ? `Wave ${s.wave + (o.waveNext ? 1 : 0)} in ${Math.ceil(left)}` : ph === 3 ? `Wave ${s.wave}` : ph === 4 ? `They fall back. ${clock(left)}` : ph === 5 ? 'Last push' : ''); const k = ph === 3 ? clamp(o.broken || 0, 0, 1) : ph === 4 ? clamp(left / 40, 0, 1) : ph === 2 ? 1 - left / 8 : 0; on(A[2], ph > 1); css(A[2].children[0], 'transform', `scaleX(${clamp(k, 0, 1).toFixed(3)})`); }
		// crew
		this.cards.forEach((c, i) => { const m = R.crew[i]; css(c.s, 'transform', `scaleX(${clamp(m.health, 0, 1).toFixed(2)})`); const w = m.health <= 0 && m.task !== 9 ? `down ${Math.ceil(m.downLeft)} s` : (m.bag ? 'carries a bag' : TASK[m.task] ?? '') || JOBS[i]; put(c.t, w); cls(c.c, m.task === 9 ? 'gone' : m.health <= 0 ? 'low' : m.health < .4 ? 'hurt' : ''); });
		// drill
		const dr = s.drillState; on(this.drillc, dr > 0 && dr < 4 && s.stage < 3); if (dr) { put(this.drillc.children[2], dr === 2 ? 'Jammed' : dr === 3 ? 'No power' : clock(Math.max(0, (1 - s.drill) * (o.drillTime || 150)))); cls(this.drillc, dr === 2 ? 'bad' : dr === 3 ? 'off' : ''); const n = Math.max(1, Math.floor(s.drill * 24)); if (this.dn !== n) { this.dn = n; this.drillc.children[1].innerHTML = Array.from({ length: 24 }, (_, i) => `<u class="${i < n ? 'on' : ''}"></u>`).join(''); } }
		const lb = s.loaded | 0, nb = s.needed | 0, all = lb + (s.left | 0), bk = lb + '/' + nb + '/' + all; if (this.bk !== bk) { if (this.bk) S.bags = 6; this.bk = bk; this.bags.children[0].innerHTML = Array.from({ length: Math.max(nb, Math.min(all, 9)) }, (_, i) => `<i class="${i < lb ? 'on' : ''}${i < nb ? ' need' : ''}"></i>`).join(''); } on(this.bags, (loud || S.bags > 0) && (lb > 0 || s.bagKind > 0 || S.bags > 0) && !drive && !s.roam); put(this.bags.children[1], !nb ? `${lb} bags in the car` : lb >= nb ? `${lb} ${lb === 1 ? 'bag' : 'bags'} in the car. Enough to leave.` : `${lb} of ${nb} bags in the car`);
		// quiet eye
		const sus = clamp(s.suspicion, 0, 1); on(this.eye, sus > .02 && s.stage < 2 && !drive); if (sus > .02) { css(this.eye, '--k', sus.toFixed(2)); cls(this.eye, sus > .75 ? 'hot' : ''); put(this.eye.children[1], s.hidden ? 'Hidden' : s.masked ? sus > .75 ? 'Nearly seen' : 'Somebody is looking' : 'You stand out'); }
		on(this.down, s.down > 0 && s.stage !== 5); if (s.down > 0) { css(this.down.children[1].children[0], 'transform', `scaleX(${clamp(s.down, 0, 1).toFixed(3)})`); put(this.down.children[2], s.reviveFor > 0 ? 'Hold on, they have you' : 'Your revolver still works. Somebody is coming.'); }
		if (this.subs.length) { let ch = this.sub.v_ === null; for (const q of this.subs) if ((q.t -= dt) <= 0) ch = true; if (ch) { this.subs = this.subs.filter(q => q.t > 0); this.sub.v_ = 1; this.sub.innerHTML = ''; if (opt.subs) for (const q of this.subs) { const p = el('p', '', ''); if (q.who) { const b = el('b'); b.textContent = q.who; p.append(b, ' '); } const t = el('span'); t.textContent = q.text; p.append(t); this.sub.append(p); } } }
		for (let i = this.nSpot; i < this.spot.length; i++) if (this.spot[i].used) { this.spot[i].used = false; on(this.spot[i].e, false); } this.nSpot = 0; if (this.placed) this.placed.length = 0; this.fine = s.aiming && !drive; if ((this.takenT = (this.takenT || 0) - dt) <= 0) { this.takenT = .4; this.taken = [this.goal, this.alarm, this.crew, this.me, this.gun, this.drillc, this.bags, this.car].filter(e => e.classList.contains('on')).map(e => { const b = e.getBoundingClientRect(); return [b.left, b.top, b.right, b.bottom]; }); const low = this.alarm.classList.contains('on') && innerWidth < 1100; css(this.notes, 'top', low ? this.alarm.offsetTop + this.alarm.offsetHeight + 10 + 'px' : ''); css(this.crew, 'top', Math.round(this.goal.offsetTop + this.goal.offsetHeight + 12) + 'px'); }
		on(this.fpsn, o.fps); if (o.fps) put(this.fpsn, o.fps);
	}
	drive(d, on_, o = {}) {
		on(this.car, on_); if (!on_) return; const mph = Math.abs(d.speed) * 2.237; css(this.hand ||= this.car.querySelector('.hand'), 'transform', `rotate(${clamp(mph / 80 * 180, 0, 184).toFixed(1)}deg)`); put(this.car.querySelector('b'), Math.round(mph)); css(this.car.querySelector('.hp s'), 'transform', `scaleX(${clamp(d.health, 0, 1).toFixed(2)})`); cls(this.car, d.health < .3 ? 'low' : ''); if (this.hornOn !== !!o.horn) this.car.classList.toggle('horn', this.hornOn = !!o.horn);
		const k = d.heat + (d.seen ? 's' : 'h'); if (this.hk !== k) { this.hk = k; this.car.querySelector('.heat').innerHTML = [1, 2, 3, 4].map(i => `<i class="${i <= d.heat ? 'on' : ''}"></i>`).join('') + `<span>${d.heat < 1 ? 'Nobody is after you' : d.seen ? 'They see you' : 'Out of sight'}</span>`; }
	}
	dialling(v, s, hint) { on(this.dialui, v); if (!v) return; put(this.dialui.children[1], String(Math.round(s.dialAt)).padStart(2, '0')); css(this.dialui.children[0].children[0], 'transform', `scaleX(${clamp(s.whisper, 0, 1).toFixed(2)})`); put(this.dialui.children[2], hint); }
	map(v, M, s, d, R, crew) { // the city as the crew drew it on the back of a menu
		on(this.mapbox, v); if (!v || !M) return; const c = this.mapbox.children[0], x = c.getContext('2d'), W = c.width, H = c.height, k = Math.min(W / (M.x1 - M.x0), H / (M.y1 - M.y0)) * .95, X = a => W / 2 + (a - (M.x0 + M.x1) / 2) * k, Y = b => H / 2 - (b - (M.y0 + M.y1) / 2) * k; x.clearRect(0, 0, W, H); x.fillStyle = '#d9cba6'; x.fillRect(0, 0, W, H);
		x.fillStyle = '#b9a87d'; for (const r of M.roads) x.fillRect(X(r[0]), Y(r[3]), (r[2] - r[0]) * k, (r[3] - r[1]) * k); x.fillStyle = '#5d4d38'; for (const b of M.boxes) { x.save(); x.translate(X(b[0]), Y(b[1])); x.rotate(-b[2]); x.fillRect(-b[3] * k, -b[4] * k, b[3] * 2 * k, b[4] * 2 * k); x.restore(); }
		x.lineCap = x.lineJoin = 'round'; const way = R.way(); if (way.length > 1 && s.stage === 3) { x.strokeStyle = '#a3141f'; x.lineWidth = 5; x.setLineDash([10, 9]); x.beginPath(); way.forEach((p, i) => i ? x.lineTo(X(p[0]), Y(p[1])) : x.moveTo(X(p[0]), Y(p[1]))); x.stroke(); x.setLineDash([]); }
		const pin = (a, b, t, col) => { x.fillStyle = col; x.beginPath(); x.arc(X(a), Y(b), 9, 0, 7); x.fill(); x.font = '600 21px "Barlow Condensed"'; x.lineWidth = 5; x.strokeStyle = '#d9cba6'; x.strokeText(t, X(a) + 14, Y(b) + 7); x.fillStyle = '#201509'; x.fillText(t, X(a) + 14, Y(b) + 7); }; pin(0, 4, "Moreau's Loans", '#a3141f'); pin(d.homeX, d.homeY, 'Bell and Son', '#23508a'); for (const q of M.pins || []) if (q.on()) pin(q.x, q.y, q.n, '#8a6a1c'); if (d.block) pin(d.blockX, d.blockY, 'Roadblock', '#1a1a1a'); if (s.carState && s.stage < 3) pin(s.carX, s.carY, 'Our car', '#23508a');
		for (const m of crew) { x.fillStyle = '#23508a'; x.beginPath(); x.arc(X(m[0]), Y(m[1]), 6, 0, 7); x.fill(); } x.save(); x.translate(X(d.in ? d.x : s.x), Y(d.in ? d.y : s.y)); x.rotate(-s.yaw); x.fillStyle = '#a3141f'; x.strokeStyle = '#fff6dc'; x.lineWidth = 2.5; x.beginPath(); x.moveTo(0, -15); x.lineTo(10, 11); x.lineTo(0, 5); x.lineTo(-10, 11); x.closePath(); x.fill(); x.stroke(); x.restore();
	}
}
