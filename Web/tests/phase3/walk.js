// On foot through the district, with real keys and the mouse: from place to place and back, along the way the rules find. A picture at each place.
//   node walk.js [part]     parts: shop, home, town (all when left out)
const K = require('../phase2/kit.js'), { row } = K, ONLY = process.argv[2];
const PARTS = {
	shop: ['pawnshop', 'secret_2', 'back', 'truck', 'back', 'front', 'newsstand', 'cafe_till', 'hotel_desk', 'pawnshop'],
	home: ['hideout', 'home_*', 'garage_door', 'hideout', 'secret_1', 'pawnshop'],
	town: ['hideout', 'secret_4', 'secret_3', 'secret_5', 'callbox_2', 'newsstand', 'callbox_1', 'garage_door'],
};
const legs = async () => { // inside the page
	const s = T.s, M = nr.R.m, W = window.W = { gap: 9, in: 0, n: 0, at: null }; nr.roam(); T.step(20); nr.view.fade = 0; W.places = Object.fromEntries((await (await fetch('data/district.json')).json()).places.map(p => [p[0], [p[2], p[3], p[4], p[5]]])); Object.assign(W.places, { back: [2.7, 13.2, 0, -1], front: [2.2, -1.2, 0, 1] });
	T.watch = () => { if (T.n % 3) return; const g = T.gap(); if (g < W.gap) { W.gap = g; W.at = [+s.x.toFixed(1), +s.y.toFixed(1)]; } W.n++; if (g < .02) W.in++; };
	W.put = id => { const p = W.places[id]; nr.R.place(p[0], p[1], 0); nr.R.read(); nr.job.rig.reset(); T.step(5); };
	W.go = id => { // up to six tries: a door that opens or a man in the way may cost one, and is counted
		const [x, y, fx, fy] = W.places[id], t = T.t, from = [s.x, s.y]; let way = 0, tries = 0, left = 99, a = from; const w = T.watch; T.watch = () => { w(); way += Math.hypot(s.x - a[0], s.y - a[1]); a = [s.x, s.y]; };
		while (tries < 6 && left > .6) { tries++; left = T.route(x, y, { keys: ['KeyW', 'ShiftLeft'], n: 700, turn: 160 }); } T.watch = w; T.up(); T.step(6); if (fx || fy) T.face(Math.atan2(-fx, fy), 0); return { id, left, tries, t: T.t - t, way, x: s.x, y: s.y };
	};
};
K.main('walk', async () => {
	const g = await K.open('?title', process.env.BIG ? { w: 1280, h: 720 } : { w: 640, h: 360 }); await g.run(legs); const known = await g.run(() => Object.keys(W.places)); let total = 0, time = 0;
	for (const [part, list] of Object.entries(PARTS)) { if (ONLY && ONLY !== part) continue; const L = list.flatMap(id => id.endsWith('*') ? known.filter(k => k.startsWith(id.slice(0, -1))) : [id]); await g.run(id => W.put(id), L[0]);
		for (let i = 1; i < L.length; i++) { const r = await g.run(id => W.go(id), L[i]); total += r.way; time += r.t; row(`${part}: ${L[i - 1]} to ${L[i]}`, `${r.way.toFixed(0)} m, ${r.t.toFixed(0)} s${r.tries > 1 ? `, ${r.tries} tries` : ''}`, 'there', r.left < .65); if (r.left >= .65) console.log(`      stopped at ${r.x.toFixed(1)} ${r.y.toFixed(1)}, ${r.left.toFixed(1)} m short`); await g.pic(`walk_${part}_${String(i).padStart(2, '0')}_${L[i]}`); } }
	const c = await g.run(() => ({ gap: W.gap, in: W.in, n: W.n, at: W.at })); row('camera to the nearest wall', `${(c.gap * 100).toFixed(0)} cm at ${c.at}`, `never inside, ${c.n} looks`, !c.in); console.log(`      ${total.toFixed(0)} m on foot in ${time.toFixed(0)} s, pictures in ${K.SHOTS}`); await K.done(g, 'walk');
});
