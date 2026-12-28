// Sweeps the view through every corner and counts the pictures in which it stands inside or behind something solid.
// Asked twice for each frame: the rules (nj_gap, nj_sees) and the triangles that are really drawn (gap in camera.js, Rays.cast).
const K = require('./kit.js'), { row } = K, PART = process.argv[2];
const guard = async () => { // counts from now on, in every step
	const cam = await import('/src/camera.js'), V = nr.THREE.Vector3, R = nr.R, M = R.m, rays = nr.parts.rays, e = new V(), b = new V(), d = new V(), q = new V(); const N = T.sum = { n: 0, inside: 0, behind: 0, near: 0, min: 9, bad: [] };
	T.watch = () => {
		const c = nr.view.cam, s = R.s, D = R.d, x = c.position.x, y = -c.position.z, z = c.position.y; N.n++; c.updateMatrixWorld(); const inCar = !!D.in, own = inCar || D.entering > 0 || (T.carFor = (T.carFor || 0) - 1) > 0; if (inCar) T.carFor = 40; let g = own ? 1 : M._nj_gap(x, y, z); const boxes = own ? null : nr.job.near;
		e.copy(c.position); g = Math.min(g, cam.gap(e, .5, rays, boxes)); if (g < N.min) { N.min = g; N.at = [x, y, z].map(v => +v.toFixed(2)); }
		const t = Math.tan(c.fov * .00873), a = c.aspect; let near = 9; for (const [i, j] of [[-1, -1], [1, -1], [1, 1], [-1, 1]]) { q.set(i * t * a * c.near, j * t * c.near, -c.near).applyMatrix4(c.matrixWorld); near = Math.min(near, cam.gap(q, .3, rays, boxes)); if (!own) near = Math.min(near, M._nj_gap(q.x, -q.z, q.y)); }
		b.set(inCar ? D.x : s.x, own ? 1.35 : z, -(inCar ? D.y : s.y)); d.copy(e).sub(b); const L = d.length(); let behind = false; if (L > .02) { d.divideScalar(L); const h = rays.cast(b, d, L, true); behind = !!h && h.t < L - .005; } if (!own) behind ||= !M._nj_sees(b.x, -b.z, b.y, x, y, z) && M._nj_gap(b.x, -b.z, b.y) > .001;
		const w = g < .004 ? 'inside' : behind ? 'behind' : near < .001 ? 'near' : ''; if (w) { N[w]++; if (N.bad.length < 400) N.bad.push([w, T.place, +x.toFixed(2), +y.toFixed(2), +z.toFixed(2), +g.toFixed(3), inCar ? 'car' : s.climb ? 'climb' : s.slide ? 'slide' : s.lean ? 'lean' : 'walk']); }
	};
};
const sweep = () => { // pushes into everything around while looking everywhere
	const s = T.s, y0 = nr.job.yaw; for (let k = 0; k < 6; k++) { const yaw = y0 + k * Math.PI / 3; T.face(yaw, 0, 12); T.down('ShiftLeft', 'KeyW'); T.step(16); if (k % 3 === 1) { T.down('KeyC'); T.step(4); T.up('KeyC'); } T.step(6, i => { T.move(0, i < 3 ? 160 : -160); }); T.up(); T.down('Mouse2', k % 2 ? 'KeyA' : 'KeyD'); T.step(12, i => { T.move(k % 2 ? 55 : -55, i % 6 < 3 ? -90 : 90); }); T.up(); T.step(2); } if (s.crouched) { T.tap('KeyC'); T.step(6); }
};
const say = (name, q) => { row(name, `${q.inside} inside, ${q.behind} behind, ${q.near} cut`, `0 of ${q.n} pictures`, !q.inside && !q.behind && !q.near); row(name + ': nearest solid', q.min < 1 ? (q.min * 100).toFixed(1) + ' cm' : 'far', 'over 4 cm', q.min > .04); const seen = {}; for (const b of q.bad) { const k = b[0] + ' ' + b[1] + ' ' + b[6]; (seen[k] ||= { n: 0, b }).n++; } for (const [k, v] of Object.entries(seen).slice(0, 10)) console.log(`      ${k} x${v.n}, first eye at ${v.b.slice(2, 5).join(' ')}, gap ${v.b[5]}`); };
K.main('camera', async () => {
	if (PART !== 'city') {
		const g = await K.open('?room', { w: 320, h: 180 }); await g.run(guard); await g.run(`window.sweep = ${sweep}`);
		const caught = await g.run(() => { const c = nr.view.cam.position, o = []; T.at('door', 5); for (const [x, y, z] of [[43, 32, 1.5], [45.5, 33.5, 1.5], [44.5, 33.5, 1.5]]) { T.sum.n = T.sum.inside = T.sum.behind = 0; c.set(x, z, -y); T.watch(); o.push(T.sum.inside ? 'inside' : T.sum.behind ? 'behind' : 'free'); } return o.join(', '); }); row('the sweep notices a wall, a doorway, behind a wall', caught, 'inside, free, behind', caught === 'inside, free, behind'); await g.run(guard);
		await g.run(() => { for (const [id] of nr.room.data.stations) { T.place = id; T.at(id, 3); sweep(); } }); say('gray room on foot', await g.run(() => T.sum)); await g.run(guard);
		// the ways through: vault, slide, stairs, crawl, corridor, lean, each while the mouse moves
		await g.run(() => { const go = (id, keys, n, f) => { T.place = id; T.at(id, 3); T.down(...keys); T.step(n, i => { T.move(Math.round(40 * Math.sin(i * .7)), Math.round(50 * Math.sin(i * .31))); f?.(i); }); T.up(); T.step(5); if (T.s.crouched) { T.tap('KeyC'); T.step(5); } }; go('sill', ['ShiftLeft', 'KeyW'], 80); go('walls', ['ShiftLeft', 'KeyW'], 80); go('climb', ['ShiftLeft', 'KeyW'], 200); go('steps', ['KeyW'], 160); go('slope', ['KeyW'], 120); go('drop', ['ShiftLeft', 'KeyW'], 90); go('corridor', ['KeyW'], 110); go('crawl', ['KeyC', 'KeyW'], 150); go('track', ['ShiftLeft', 'KeyW'], 130, i => { if (i === 90) T.down('KeyC'); if (i === 94) T.up('KeyC'); }); go('corner', ['Mouse2'], 60); go('cover', ['KeyC', 'Mouse2'], 60); }); say('climbing, sliding, leaning', await g.run(() => T.sum)); await g.run(guard);
		// the car in the yard, into walls and corners
		await g.run(() => { T.place = 'yard'; T.at('yard', 5); T.look(68, 30.5, 1); T.down('KeyE'); T.step(120, () => !T.d.in); T.up(); T.inCar = !!T.d.in; for (let k = 0; k < 9; k++) { T.down(k % 3 === 2 ? 'KeyS' : 'KeyW', ...(k % 2 ? ['KeyA'] : k % 4 ? ['KeyD'] : [])); T.step(80, i => { T.move(k % 2 ? 30 : -30, i % 40 < 20 ? 10 : -10); }); T.up(); } T.down('Space'); T.step(90, () => Math.abs(T.d.speed) > .4); T.up(); T.tap('KeyE'); T.step(60); }); row('got into the car', String(await g.run(() => T.inCar)), 'true', await g.run(() => T.inCar)); say('the car in the yard', await g.run(() => T.sum)); await K.done(g, 'camera, gray room');
	}
	if (PART !== 'room') {
		const g = await K.open('?roam', { w: 320, h: 180 }); await g.run(guard); await g.run(`window.sweep = ${sweep}`);
		for (const [name, list] of Object.entries({ 'the shop': [[-3, 1.2], [3.2, 2.2], [-.8, 3], [1.2, 3.6], [3.6, 5.8], [-3.3, 7.6], [-2.9, 9.4], [2.8, 9.8], [1, 8.5], [-1.6, 6]], 'the street': [[2.2, -1.2], [-3, -1], [7, -2], [-9, -15], [12, -3.4], [-14, -2]], 'the alley and beyond': [[2.7, 12.6], [-4, 13], [10, 14], [-12, 15], [25.8, -1.2], [29.5, 2]] })) { const q = await g.run(L => { T.sum.n = T.sum.inside = T.sum.behind = T.sum.near = 0; T.sum.min = 9; T.sum.bad = []; for (const [x, y] of L) { T.place = x + ',' + y; T.up(); nr.R.place(x, y, 0); nr.R.read(); nr.job.yaw = 0; nr.job.rig.reset(); T.step(3); sweep(); } return T.sum; }, list); say(name, q); }
		await K.done(g, 'camera, city');
	}
});
