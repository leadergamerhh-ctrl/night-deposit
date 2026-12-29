// Q at every moment of a gun change and the trigger at every moment of a slide: the very next picture has to show that the press was heard, and no press may be lost.
const K = require('./kit.js'), { row } = K;
K.main('gun', async () => {
	const g = await K.open('?room', { w: 320, h: 180 });
	const out = await g.run(() => {
		const s = T.s, F = nr.parts.hands, look = () => { const v = [], h = nr.view.hands; h.updateMatrixWorld(true); let n = 0; h.traverseVisible(o => { if (n++ < 60) { const e = o.matrixWorld.elements; v.push(e[12], e[13], e[14], e[0], e[5], e[10]); } }); v.push(n); return v; }; // where every part of the hands and the gun stands before the eye
		const seeded = f => { const save = Math.random; let q = 1; Math.random = () => (q = q * 16807 % 2147483647) / 2147483647; try { return f(); } finally { Math.random = save; } };
		const play = (at, before, press, n) => seeded(() => { T.up(); nr.room.station(at); nr.R.gun(0); T.step(50); before(); const L = [look()]; for (let i = 0; i < n; i++) { if (i === 0) press?.(); T.step(1); L.push(look()); } const end = { slot: s.slot, i: F.i }; T.up(); T.step(40); if (s.crouched) T.tap('KeyC'); T.step(14); return { L, end }; });
		const R = { swap: [], lost: 0, slide: [], shot: [], turn: 0, calm: 0 };
		const first = (at, before, press) => { const a = play(at, before, null, 4).L, c = play(at, before, null, 4).L, b = play(at, before, press, 4), calm = a[0].map((_, i) => Math.max(1.5e-3, 4 * Math.max(...a.map((q, k) => Math.abs(q[i] - (c[k][i] ?? 9)))))); R.calm = Math.max(R.calm, calm[calm.length >> 1]); for (let k = 1; k < a.length; k++) if (a[k].length !== b.L[k].length || a[k].some((v, i) => Math.abs(v - b.L[k][i]) > calm[i])) return { k, end: b.end }; return { k: 99, end: b.end }; };
		for (let k = 0; k < 36; k++) { const q = first('range', () => { T.tap('KeyQ', 1); T.step(k); }, () => T.down('KeyQ')); R.swap.push(q.k); R.lost += q.end.slot !== 0; }
		for (let k = 0; k < 36; k += 3) { const q = play('range', () => { T.tap('KeyQ', 1); T.step(k); T.tap('KeyQ', 1); T.step(50); }, null, 1).end; R.turn += q.i !== s.gun || q.slot !== 0; } // in the end the hands hold the gun that the rules shoot with
		for (const gun of [0, 1]) for (let k = 0; k < 34; k++) { let mag = 0, t = 0; const run = () => { if (gun) { T.tap('KeyQ', 1); T.step(45); } if (s.mag < 3) { T.tap('KeyR'); T.step(260); } T.down('ShiftLeft', 'KeyW'); T.step(80); T.down('KeyC'); T.step(k + 1); mag = s.mag; }; const q = first('track', run, () => T.down('Mouse0')); R.slide.push(q.k); play('track', run, () => { T.down('Mouse0'); }, 1); nr.room.station('track'); T.up(); T.step(20); seeded(() => { run(); T.down('Mouse0'); t = T.step(40, () => s.mag === mag); T.up(); T.step(30); }); R.shot.push(t); if (s.crouched) T.tap('KeyC'); T.step(20); }
		return R;
	});
	const most = (L, n) => `${Math.max(...L)} at most, late ${L.filter(k => k > n).length} times`; row('Q at each moment of a change: picture', most(out.swap, 1), '1', Math.max(...out.swap) <= 1); row('Q lost in a change', out.lost, `0 of ${out.swap.length}`, !out.lost); row('hands and rules end with other guns', out.turn, '0', !out.turn);
	row('trigger at each moment of a slide: picture', most(out.slide, 1), '1', Math.max(...out.slide) <= 1); K.within('from the trigger in a slide to the shot', Math.max(...out.shot) / 60, 0, .28, 's'); console.log('      ' + JSON.stringify(out)); await K.done(g, 'gun');
});
