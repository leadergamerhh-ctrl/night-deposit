// Looks for places where somebody can get stuck or into something solid. Long random walks with the rules alone (hours in seconds), then a short one with real keys.
const K = require('./kit.js'), { row } = K, MIN = +(process.argv[2] || 5);
K.main('stuck', async () => {
	for (const [query, areas] of [['?room', { 'gray room': [[38, 30], [45, 35], [54, 36], [58, 50], [45, 50], [42.4, 36], [47, 43], [52, 56], [80, 40], [68, 46]] }], ['?roam', { shop: [[0, 2], [3, 2], [-3, 7.5], [2.8, 9], [-2.6, 3], [3.4, 5.6]], street: [[2, -1.4], [-12, -2], [14, -10], [-6, -15], [26, -3]], alley: [[2.7, 12.6], [-8, 14], [12, 14], [-20, 16]], district: [[40, 30], [-40, 20], [60, -40], [-60, -50], [90, 10], [29, 2], [0, 40], [-80, 30]] }]]) {
		const g = await K.open(query, { w: 320, h: 180 }); for (const [name, starts] of Object.entries(areas)) {
			const q = await g.run(([starts, min]) => {
				const R = nr.R, M = R.m, s = R.s, F = 1 / 30, out = { t: 0, way: 0, stuck: [], solid: [], far: 0 }; let seed = 11, over = 0; /* he was still climbing one picture ago: the body has landed free, what is drawn is up to 5 cm behind it */ const rnd = () => (seed = seed * 16807 % 2147483647) / 2147483647, B = { sprint: 4, crouch: 8 }, go = (x, y, yaw, b, n) => { for (let i = 0; i < n; i++) { if (i === n - 1) { R.read(); over = s.climb; } R.input(x, y, yaw, 0, b); M._nj_tick(F); out.t += F; } R.read(); R.cues(() => {}); R.driveCues?.(() => {}); };
				const beside = () => { let on = false; R.cars?.((H, q) => { on ||= Math.hypot(H[q + 3] - s.x, H[q + 4] - s.y) < 3.4; }); return on; }; // a car that rolls against him is a few centimetres into his coat until his next step
				const total = min * 60 / starts.length; for (const [x0, y0] of starts) {
					R.place(x0, y0, 0); go(0, 0, 0, 0, 3); const end = out.t + total; let yaw = 0, hx = s.x, hy = s.y, still = 0; while (out.t < end) {
						yaw += (rnd() - .5) * 3; const ax = s.x, ay = s.y, r = rnd(); go(r < .15 ? (rnd() < .5 ? -1 : 1) : 0, 1, yaw, r > .6 ? B.sprint : r > .5 ? B.crouch : 0, 8 + rnd() * 30 | 0); const m = Math.hypot(s.x - ax, s.y - ay); out.way += m; still = Math.hypot(s.x - hx, s.y - hy) < .25 ? still + 1 : 0; if (!still) { hx = s.x; hy = s.y; }
						if (!M._nj_free(s.x, s.y, s.floor, 1.1) && !s.climb && !over && !(beside() && M._nj_gap(s.x, s.y, s.floor + .6) > .12) && out.solid.length < 20) out.solid.push([+s.x.toFixed(2), +s.y.toFixed(2), +s.floor.toFixed(2)]);
						if (still > 7) { let best = 0; for (let k = 0; k < 12; k++) { const bx = s.x, by = s.y; go(0, 1, k * Math.PI / 6, 0, 15); best = Math.max(best, Math.hypot(s.x - bx, s.y - by)); } if (best < .3) { out.stuck.push([+s.x.toFixed(2), +s.y.toFixed(2), +best.toFixed(2)]); R.place(x0, y0, 0); go(0, 0, 0, 0, 3); } still = 0; hx = s.x; hy = s.y; }
					} } return out;
			}, [starts, MIN]);
			row(`${name}: ${(q.t / 60).toFixed(0)} min, ${(q.way / 1000).toFixed(1)} km`, `${q.stuck.length} stuck, ${q.solid.length} in solids`, '0 and 0', !q.stuck.length && !q.solid.length); for (const p of q.stuck.slice(0, 6)) console.log('      stuck at ' + p.join(' ')); for (const p of q.solid.slice(0, 6)) console.log('      in a solid at ' + p.join(' '));
		}
		const q = await g.run(() => { let seed = 5, stuck = 0, way = 0; const rnd = () => (seed = seed * 16807 % 2147483647) / 2147483647, s = T.s; for (let k = 0; k < 16; k++) { const x = s.x, y = s.y; T.down('KeyW', ...(rnd() < .4 ? ['ShiftLeft'] : [])); const w = (rnd() - .5) * 120; T.step(35, () => { T.move(Math.round(w), 0); }); T.up(); const d = Math.hypot(s.x - x, s.y - y); way += d; if (d < .05) stuck++; } return { stuck, way }; }); row(`${query} with real keys`, `${q.way.toFixed(1)} m, stood still ${q.stuck} of 16`, 'over 10 m', q.way > 10); await K.done(g, 'stuck, ' + query);
	}
});
