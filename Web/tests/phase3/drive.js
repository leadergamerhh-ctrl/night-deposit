// The ways home by car, with W, A, S, D and Space: he walks up to a parked car, gets in with E, drives to the hideout, gets out and walks to the back of the garage.
//   node drive.js [n]     only the n-th start. When somebody sees him take the car, he starts again
const K = require('../phase2/kit.js'), { row } = K, ONLY = process.argv[2];
const START = { 'Nickel Street, by the shop': [6, -5], 'the alley behind the shop': [4.9, 12.7], 'the square': [41, -17], 'the south': [12, -54], 'the east': [80, 14], 'the north': [12, 58] };
const wheel = async () => {
	const s = T.s, d = T.d, M = nr.R.m, W = window.W = {}; nr.roam(); T.step(30); W.home = [d.homeX, d.homeY]; W.places = (await (await fetch('data/district.json')).json()).places;
	const c_ = nr.street.d, NAMES = ['SM_Sedan', 'SM_Sedan_Maroon', 'SM_Taxi', 'SM_DeliveryTruck']; W.cars = () => { const L = []; for (let i = 0; i < c_.used; i++) if (c_.on[i] && NAMES.includes(c_.names[c_.kind[i]])) L.push({ x: c_.D[i * 8], y: c_.D[i * 8 + 1], a: c_.D[i * 8 + 3] }); return L; };
	W.take = (x, y) => { // the nearest car that can be entered from the pavement
		nr.R.place(x, y, 0); nr.R.read(); nr.job.rig.reset(); T.step(60); const L = W.cars().sort((a, b) => Math.hypot(a.x - x, a.y - y) - Math.hypot(b.x - x, b.y - y)); W.saw = L.length;
		for (const c of L.slice(0, 8)) for (const e of [1, -1]) { const px = c.x - Math.sin(c.a) * 1.6 * e, py = c.y + Math.cos(c.a) * 1.6 * e; if (!M._nj_free(px, py, M._nj_floor(px, py, 0), 1.75) || Math.hypot(px - s.x, py - s.y) > 60) continue; T.route(px, py, { keys: ['KeyW', 'ShiftLeft'], n: 500, turn: 160 }); T.look(c.x, c.y, 1, 40); T.down('KeyE'); T.step(120, () => !d.in); T.up(); T.step(30); if (d.in) return { x: d.x, y: d.y }; }
		return null; };
	W.start = () => { W.sum = W.way = W.top = W.still = W.stood = W.t = W.law = 0; };
	W.on = n => { let i = 0; for (; i < n; i++) { const gap = Math.hypot(d.x - W.home[0], d.y - W.home[1]); if (gap < 6 && Math.abs(d.speed) < 1.5) { T.up(); return true; } const q = M._nj_pilot(1 / 60, 15, 7) >> 2, H = M.HEAPF32, gas = H[q], turn = H[q + 1]; W.sum += turn; const side = W.sum > .5 ? 1 : W.sum < -.5 ? -1 : 0; W.sum -= side; const key = (c, v) => v ? T.down(c) : T.up(c);
		key('KeyW', gas > .15); key('KeyS', gas < -.15); key('KeyA', side > 0); key('KeyD', side < 0); key('Space', H[q + 3] > 0); T.step(); W.t += 1 / 60; if (d.heat > 0) W.law += 1 / 60; W.way += Math.abs(d.speed) / 60; W.top = Math.max(W.top, d.speed); W.still = Math.abs(d.speed) < .4 ? W.still + 1 / 60 : 0; W.stood = Math.max(W.stood, W.still); if (!d.in) return false; } return null; };
	W.out = () => /* his own car stands on the place itself, so beside it is as near as he gets */ { T.down('Space'); T.step(60); T.up(); T.tap('KeyE'); T.step(120); const left = T.route(...W.home, { keys: ['KeyW'], n: 500, turn: 160 }), p = W.places.find(p => p[0].startsWith('home_')); return { in: d.in, left, back: p ? T.route(p[2], p[3], { n: 500, turn: 160 }) : 0, x: s.x, y: s.y }; };
};
K.main('drive', async () => {
	const g = await K.open('?title', process.env.BIG ? { w: 1280, h: 720 } : { w: 640, h: 360 }); await g.run(wheel); let n = 0;
	for (const [name, at] of Object.entries(START)) { n++; if (ONLY && +ONLY !== n) continue; let c = null, ok = null, seen = 0; for (let go = 0; go < 4 && !ok; go++) { // when the police see him take the car they hunt him, and that is another test (chase, foot): once more from the start
			c = await g.run(([a, again]) => { if (again || T.d.in) { T.up(); nr.roam(); T.step(30); } return W.take(...a); }, [at, go]); if (!c) break; if (!go) await g.pic(`drive_${n}_in`); await g.run(() => W.start()); ok = null; let hunted = false;
			for (let k = 0; ok === null && !hunted && k < 14; k++) { ok = await g.run(() => W.on(600)); if (k === 0) await g.pic(`drive_${n}_way`); hunted = await g.run(() => W.law > 3); } if (!hunted) break; seen++; }
		if (!c) { row(name, 'no car', 'a car to take', false); continue; }
		const r = await g.run(() => ({ t: W.t, way: W.way, top: W.top * 3.6, stood: W.stood, law: W.law, x: T.d.x, y: T.d.y })); row(name, `${r.way.toFixed(0)} m, ${r.t.toFixed(0)} s, top ${r.top.toFixed(0)} km/h`, seen ? `home, hunted ${seen} times before` : 'home', ok); if (!ok) console.log(`      stopped at ${r.x.toFixed(1)} ${r.y.toFixed(1)}`); row('  longest stand', `${r.stood.toFixed(1)} s`, 'under 12 s', r.stood < 12); await g.pic(`drive_${n}_home`); if (!ok) continue;
		const o = await g.run(() => W.out()); row('  out of the car and to the back', o.in ? 'still in the car' : `${o.left.toFixed(1)} and ${o.back.toFixed(1)} m short at ${o.x.toFixed(1)} ${o.y.toFixed(1)}`, '2.4 and 0.7', !o.in && o.left < 2.4 && o.back < .7); }
	await K.done(g, 'drive');
});
