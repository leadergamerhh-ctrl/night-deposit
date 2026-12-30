// Inside Bell and Son while it rains: no drop falls in the garage, on foot and from the car at the lift; the signs to the places he may go to are gone while he is at home; Dot, Sal and Augie stand at theirs.
//   node home.js        BIG=1 for pictures of 1280 by 720
const K = require('../phase2/kit.js'), { row } = K;
const VIEWS = { 'on foot, into the room': [-84, 23, -1.57], 'on foot at the lift, out through the gate': [-77.5, 27.1, 1.57], 'just inside the gate, looking in': [-85.2, 27.1, -1.57], 'just inside the gate, looking out': [-84.9, 27.1, 1.57] };
const looks = () => {
	const W = window.W = {}, S = nr.street; nr.roam(); T.step(30);
	const grab = () => { T.draw(); const c = document.querySelector('#view'), k = document.createElement('canvas'); k.width = c.width; k.height = c.height; const x = k.getContext('2d'); x.drawImage(c, 0, 0); return x.getImageData(0, 0, k.width, k.height); };
	W.rain = () => { // the same picture with and without drops. Outside they may fall; a line longer than a third of the picture is one that was torn. Share: what of the picture has any
		const t = nr.U.uTime.value, a = grab(); nr.U.uTime.value = t; S.ro.layers.disableAll(); const b = grab(); S.ro.layers.enable(0); const w = a.width, h = a.height; let n = 0, run = 0;
		for (let x = 0; x < w; x++) { let r = 0; for (let y = 0; y < h; y++) { const i = (y * w + x) * 4, d = Math.abs(a.data[i] - b.data[i]) + Math.abs(a.data[i + 1] - b.data[i + 1]) + Math.abs(a.data[i + 2] - b.data[i + 2]); if (d > 24) { n++; r++; run = Math.max(run, r); } else r = 0; } }
		return { share: n / w / h, run: run / h }; };
	W.go = (x, y, yaw) => { nr.R.place(x, y, yaw); nr.R.read(); nr.job.yaw = yaw; nr.job.pitch = 0; nr.job.rig.reset(); T.step(40); };
	W.marks = () => { const L = []; const m = nr.job.hud.mark; nr.job.hud.mark = function (p, v, k, t) { if (t) L.push(t); return m.apply(this, arguments); }; T.step(1); nr.job.hud.mark = m; return L; };
	W.crew = () => { const L = {}; nr.R.people((H, p) => { const id = H[p]; if (id >= 100 && id < 103) L[id] = [H[p + 2], H[p + 3]]; }); return L; };
};
K.main('home', async () => {
	const g = await K.open('?title', process.env.BIG ? { w: 1280, h: 720 } : { w: 640, h: 360 }); await g.run(looks); let k = 0;
	await g.run(() => W.go(-93, 24, 1.57)); const out = await g.run(() => W.rain()); row('drops in the street', `${(out.share * 100).toFixed(2)} % of the picture`, 'some', out.share > .0005); row('  the longest line', out.run, 'below .34', out.run < .34); const far = await g.run(() => W.marks()); row('signs in the street', far.join(', '), 'both', far.length >= 2);
	for (const [n, v] of Object.entries(VIEWS)) { await g.run(v => W.go(...v), v); const r = await g.run(() => W.rain()), m = await g.run(() => W.marks()), in_ = v[2] < 0; row(n, `${(r.share * 100).toFixed(3)} % drops, longest ${r.run.toFixed(2)}`, in_ ? 'only through the yard gate, below 0.1 %' : 'only beyond the gate, none longer than .34', r.run < .34 && (!in_ || r.share < .001)); row('  signs to other places', m.join(', ') || 'none', 'none', !m.length); await g.pic(`home_${++k}`); }
	const c = await g.run(async () => { const P = (await (await fetch('data/district.json')).json()).places, L = W.crew(); return ['home_dot', 'home_sal', 'home_augie'].map((n, i) => { const p = P.find(p => p[0] === n), q = L[100 + i]; return q ? Math.hypot(q[0] - p[2], q[1] - p[3]) : 99; }); }); row('Dot, Sal and Augie at their places', c.map(v => v.toFixed(2)).join(', '), 'below 0.1 m', c.every(v => v < .1));
	const d = await g.run(() => { const s = T.s, M = nr.R.m, c_ = nr.street.d; W.go(6, -5, 0); T.step(30); const L = []; for (let i = 0; i < c_.used; i++) if (c_.on[i] && /Sedan|Taxi/.test(c_.names[c_.kind[i]])) L.push([c_.D[i * 8], c_.D[i * 8 + 1], c_.D[i * 8 + 3]]); L.sort((a, b) => Math.hypot(a[0] - 6, a[1] + 5) - Math.hypot(b[0] - 6, b[1] + 5));
		for (const [x, y, a] of L.slice(0, 8)) for (const e of [1, -1]) { const px = x - Math.sin(a) * 1.6 * e, py = y + Math.cos(a) * 1.6 * e; if (!M._nj_free(px, py, M._nj_floor(px, py, 0), 1.75)) continue; W.go(px, py, 0); T.look(x, y, 1, 40); T.down('KeyE'); T.step(120, () => !T.d.in); T.up(); if (T.d.in) { M._nj_car(T.d.homeX, T.d.homeY, -1.57); T.step(90); return true; } } return false; }); row('in the car at the lift', d ? 'yes' : 'no car', 'yes', d);
	if (d) for (const back of [0, 1]) { if (back) await g.run(() => { T.down('KeyQ'); T.step(20); }); const r = await g.run(() => W.rain()), m = await g.run(() => W.marks()); row(back ? '  looking back' : '  from the seat', `${(r.share * 100).toFixed(3)} % drops, longest ${r.run.toFixed(2)}`, 'only beyond the gate, none longer than .34', r.run < .34); row('    signs to other places', m.join(', ') || 'none', 'none', !m.length); await g.pic(`home_car_${back}`); await g.run(() => T.up()); }
	await K.done(g, 'home');
});
