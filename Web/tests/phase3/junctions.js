// What a stranger sees at every main junction, on foot (eye 1.62 m) and from the car, and whether the place he wants can be read there.
//   node junctions.js            all of them            node junctions.js canal home   only names with one of these words
//   SHOTS=folder pictures in colour and gray; EXTRA=folder as in ../phase2/kit.js; W, H size of the picture (960 x 540)
// How it judges: the same moment is drawn with and without the destination. What changes is what one can see of it: its height, its area, and how far its gray stands out from what is behind it.
const fs = require('fs'), path = require('path'), kit = require('../phase2/kit.js'), { open, row, done, main, SHOTS } = kit, only = process.argv.slice(2);
const QX = -94.26, UX = -25.82, RX = 52.72; // where a driver going north sits
// name, on foot [x, y], in the car [x, y] or null, looks at [x, y, z], what he wants, who draws it (a part of ways.js, or +name of a model of the district), smallest height in degrees
const LOOKS = [
	['garage gate: the way to work', [-77.5, 27.1], [-79, 27.1], [-106, 27.1, 4], 'the first board to the shop', 'adverts', 2.5],
	['quay road, south: turn to the shop', [-89, 8], [-98, 20], [-86, -10, 4], 'the shop', 'adverts', 6],
	['quay road, north: turn to the shop', [-91, -32], [QX, -32], [-88, -12, 4], 'the shop', 'adverts', 6],
	['start of the job: the door', [7.6, -2.2], null, [-4, .5, 3], 'the shop door', '+SM_Bld_Pawnshop', 20],
	['across from the shop', [-9.5, -17.4], [-14, -12], [2, -1, 5.5], 'the shop', 'shop', 8],
	['canal and union, east: to the shop', [-34, -18.4], [-36, -12], [10, -9, 4.5], 'the shop', 'shop', 6],
	['union from the south: turn to the shop', [-22, -24], [UX, -21], [2, -4, 5], 'the shop', 'adverts', 6],
	['union from the north: turn to the shop', [-22, 6], [-29.6, 1], [0, -10, 5], 'the shop', 'adverts', 6],
	['canal and railway, west: to the shop', [60, -1.8], [62, -8.2], [10, -9, 4.5], 'the shop', 'shop', 5],
	['canal and foundry, west: to the shop', [100, -1.8], [104, -8.2], [40, -9, 4], 'the shop street', 'railway', .8],
	['front of the shop: the walkway', [9.6, -9.5], null, [5.6, 2, 3], 'the second way in', 'walkway', 5],
	['in the walkway: the alley', [5.6, 2.4], null, [5.6, 14, 3], 'the alley', 'walkway', 4],
	['alley from railway: to the back door', [43, 14.2], [46, 14.2], [0, 14.2, 4], 'the back of the shop', 'lampLine', 4],
	['alley from union: to the back door', [-18.5, 14.2], [-22, 14.2], [20, 14.2, 4], 'the back of the shop', 'lampLine', 4],
	['alley at the back door: the way home', [2, 14.4], [6, 14.2], [-30, 14.2, 4], 'the way home', 'bells', 1.5],
	['alley mouth at union: the way home', [-20, 14.2], [-19, 14.2], [-60, 14.2, 5], 'the way home', 'bells', 3],
	['canal and union, west: the way home', [-22, -1.8], [-18, -8.2], [-96, -9, 5], 'the way home', 'pointers', 2],
	['canal at bells court: the way home', [-52, -6], [-54.6, -10], [-54, 6, 6], 'the hideout', 'bells', 6],
	['bells court: the hideout', [-52, 27], [-60, 27.1], [-86, 26, 9], 'the hideout', 'hideout', 5],
	['canal and quay, north: the hideout', [-89, -19], [QX, -21], [-92, 24, 8], 'the hideout', 'hideout', 6],
	['cannery and quay, north: the hideout', [-101, -70], [QX, -72], [-94, 24, 6], 'the hideout', 'hideout', 2.5],
	['chandler and quay, south: the hideout', [-101, 50], [-98, 54], [-92, 24, 7], 'the hideout', 'hideout', 6],
	['chandler and union, west: the way home', [-19.5, 53], [-18, 60.2], [-96, 57, 5], 'the way home', 'pointers', 2],
	['chandler and railway, west: the way home', [60.5, 53.2], [62, 60.2], [-20, 54, 5], 'the way home', 'bells', 1],
	['cannery and union, north: to canal street', [-34, -86], [UX, -74], [-23, -61, 4.8], 'the board of the shop', 'turns', 5],
	['cannery and railway, north: under the tracks', [58, -86.6], [54.6, -72], [59, -61, 4.8], 'the board of the shop', 'turns', 5],
	['chandler and foundry, east: to canal street', [96, 52.5], [94, 56.4], [119, 58.3, 6], 'Canal Street to the right', 'turns', 5],
	['chandler and foundry, north: the way home', [104, 40], [111.1, 40], [109.2, 68, 7], 'the way home', 'pointers', 5],
	['cannery and foundry, north: the bank', [116, -86.6], [111.1, -72], [88, -30, 26], 'the tower of the bank', '+SM_Bld_Bank', 8],
	['canal and railway, east: the bank', [45, -18.4], [42, -12], [84, -18, 10], 'Lantern Square', '+SM_Bld_Bank', 8],
	['canal street, west end', [-60, -1.8], [-50, -8.2], [-106, -10, 14], 'the clock of the Ferry House', '+SM_Bld_Ferry', 8],
	['canal street, east end', [70, -18.4], [80, -12], [119, -10, 16], 'the power station', '+SM_Bld_Power', 8],
	['union avenue, south end', [-34, -50], [-29.6, -52], [-27, -88, 14], 'the crane at the pier', '+SM_Bld_Pier', 8],
	['quay road, south end', [-99, -9], [-98, -2], [-97, -90, 20], 'the gas holder', 'corners', 5],
	['quay road, north end', [-104, 30], [QX, 30], [-96, 90, 20], 'the lighthouse', 'corners', 5],
	['foundry road, south end', [102, -20], [107.2, -18], [110, -90, 20], 'the water tower', 'corners', 5],
	['foundry road, north end', [101, 5], [111, -4], [111, 80, 20], 'the bridge', 'corners', 5],
	['chandler street, east end', [68, 50.6], [66, 56.4], [130, 58, 20], 'the bridge', 'corners', 5],
	['cannery street, west end', [-33, -72], [-40, -76.6], [-120, -78, 18], 'the ship', 'corners', 5],
	['cannery street, east end', [59, -85], [66, -80.4], [130, -78, 20], 'the foundry', 'corners', 5],
	['lantern square: the bank', [66, -19], null, [84, -26, 14], 'the bank', '+SM_Bld_Bank', 15],
	['street name from 25 metres', [-59.5, -18], null, [-34, -17.5, 4.5], 'Union Avenue, Canal Street', 'plates', 1.2],
	['blade of the shop from 60 metres', [-56, -14], null, [3.6, -1.5, 9], 'PAWN', 'shop', 6],
	['end of the cut: the square', [12.5, -29], null, [12.5, -40, 3.6], 'Lantern Square', 'turns', 5],
	['goods yard, east: a way out', [19.8, 20], null, [30.5, 21.6, 3.6], 'Railway Avenue', 'turns', 5],
	['goods yard, north: a way out', [15.6, 26], null, [15.2, 36, 3.6], 'Union Avenue', 'turns', 5],
	['the cut, north: the shop', [12, -30], [12, -33], [5, 0, 9], 'the shop', 'shop', 6],
];
// ---- in the page ----
function look([name, foot, car, at, , key], inCar) {
	const a = nr, v = a.view, c = v.cam, st = a.street, w = st.ways, d = st.d, p = inCar ? car : foot, dir = Math.atan2(at[1] - p[1], at[0] - p[0]), back = inCar ? 6.4 : 0; v.fade = 0; for (const e of document.querySelectorAll('#hud, .banner, #cap')) e.style.visibility = 'hidden';
	const eye = [p[0] - Math.cos(dir) * back, p[1] - Math.sin(dir) * back, inCar ? 2.0 : 1.62], set = () => { c.up.set(0, 1, 0); c.position.set(eye[0], eye[2], -eye[1]); c.lookAt(at[0], Math.min(at[2], eye[2] + Math.hypot(at[0] - p[0], at[1] - p[1]) * .22), -at[1]); const f = inCar ? 66 : 78; if (c.fov !== f) { c.fov = f; c.updateProjectionMatrix(); } };
	if (inCar) { window.mine ||= d.cars.add('SM_Sedan'); mine.show(1); mine.set(p[0], p[1], dir); mine.lights(1); } else window.mine?.show(0);
	const near = Math.min(...a.R.boxes().map(q => { const [x, y, , hx, hy, z0, h, k] = [q[0], q[1], q[2], q[3], q[4], q[5], q[6], q[7]], C = Math.cos(q[2] || 0), S = Math.sin(q[2] || 0), X = (eye[0] - x) * C + (eye[1] - y) * S, Y = (eye[1] - y) * C - (eye[0] - x) * S; return h > eye[2] && z0 < eye[2] ? Math.hypot(Math.max(0, Math.abs(X) - hx), Math.max(0, Math.abs(Y) - hy)) : 9; }));
	const grab = wet => { set(); a.lights.begin(); a.parts.cars.update(0, a.R, c.position, { wet: true, parked: a.parked }); set(); st.boltAt = 99; st.bolt = 0; const o = { rain: a.R.s.rain, lamps: 1, neon: 1, flash: false, quality: 1, clock: 3 }; st.update(0, o); a.parts.fx.update(0); v.draw(0, false, wet); const W = v.r.domElement.width, H = v.r.domElement.height, G = grab.c ||= document.createElement('canvas'); G.width = 480; G.height = 270; const g = G.getContext('2d', { willReadFrequently: true }); g.drawImage(v.r.domElement, 0, 0, W, H, 0, 0, 480, 270); const D = g.getImageData(0, 0, 480, 270).data, L = new Float32Array(480 * 270); for (let i = 0; i < L.length; i++) L[i] = (D[i * 4] * .3 + D[i * 4 + 1] * .59 + D[i * 4 + 2] * .11) / 255; return L; };
	grab(true); const A = grab(false), off = []; let miss = false; if (key[0] === '+') { const k = d.names.indexOf(key.slice(1)); miss = k < 0; for (let i = 0; i < d.n; i++) if (d.kind[i] === k && d.on[i]) { d.on[i] = 0; off.push(i); } } else w.hide(key); const B = grab(false); for (const i of off) d.on[i] = 1; w.hide();
	let n = 0, s = 0, y0 = 999, y1 = -1, x0 = 999, x1 = -1; const rows = new Uint16Array(270); for (let i = 0; i < A.length; i++) { const e = Math.abs(A[i] - B[i]); if (e > .05) { n++; s += e; const x = i % 480, y = i / 480 | 0; rows[y]++; x0 = Math.min(x0, x); x1 = Math.max(x1, x); } } for (let y = 0; y < 270; y++) if (rows[y] > 1) { y0 = Math.min(y0, y); y1 = Math.max(y1, y); }
	grab(true); const I = v.r.info.render; return { miss, calls: I.calls, tris: I.triangles, near, area: n / A.length * 100, contrast: n ? s / n : 0, high: y1 < y0 ? 0 : (y1 - y0 + 1) / 270 * c.fov, mid: [(x0 + x1) / 960, (y0 + y1) / 540] };
}
// Nothing of ways.js may stand in anybody's way: below 2.4 m it lies flat on the ground or on a wall. Outside the town nobody comes.
function low() { const w = nr.street.ways, g = w.mesh.geometry, P = g.attributes.position, B = nr.R.boxes(), bad = []; for (let i = 0; i < P.count; i++) { const x = P.getX(i), z = P.getY(i), y = -P.getZ(i); if (z > 2.4 || z < .03 || x < -106 || x > 119 || y < -88.4 || y > 68.2) continue; const near = Math.min(...B.map(q => { const C = Math.cos(q[2] || 0), S = Math.sin(q[2] || 0), X = (x - q[0]) * C + (y - q[1]) * S, Y = (y - q[1]) * C - (x - q[0]) * S; return Math.hypot(Math.max(0, Math.abs(X) - q[3]), Math.max(0, Math.abs(Y) - q[4]), Math.max(0, q[5] - z, z - q[6])); })); if (near > .06) bad.push([x, y, z].map(v => +v.toFixed(2))); } return { bad, tris: w.tris }; }
main('junctions', async () => {
	const g = await open('?roam', { w: +process.env.W || 960, h: +process.env.H || 540, wait: 120000 }), slug = s => s.replace(/[^a-z]+/g, '_'), list = LOOKS.filter(q => !only.length || only.some(o => q[0].includes(o))), out = [];
	const L = await g.run(`(${low})()`); row('lower than 2.4 m and not flat on a wall'.padEnd(55), `${L.bad.length} ${L.bad.slice(0, 3).join(' | ')}`, '  0', !L.bad.length); row('triangles of all signs, lamps and landmarks here'.padEnd(55), L.tris, '  under 60000', L.tris < 60000);
	for (const q of list) for (const inCar of q[2] ? [false, true] : [false]) {
		const r = await g.run(`(${look})(${JSON.stringify(q)}, ${inCar})`), f = path.join(SHOTS, `j_${String(LOOKS.indexOf(q) + 1).padStart(2, '0')}_${inCar ? 'car' : 'foot'}_${slug(q[0])}.png`); await g.p.screenshot({ path: f }); out.push({ name: q[0], car: inCar, want: q[4], ...r, picture: path.basename(f) });
		const good = !r.miss && r.high >= q[6] && r.contrast >= .10 && r.area >= .05; row(`${q[0]}${inCar ? ', car' : ''}`.slice(0, 54).padEnd(55), r.miss ? 'model missing' : `${r.high.toFixed(1)} deg, ${r.area.toFixed(2)} %, gray ${r.contrast.toFixed(2)}`, `  ${q[4]}: ${q[6]} deg, .05 %, gray .10`, good); if (r.near < .25) row('  the eye stands in something', r.near, 'free', false);
	}
	if (out.length) { const c = Math.max(...out.map(q => q.calls)), t = Math.max(...out.map(q => q.tris)); row('draw calls in the worst picture'.padEnd(55), c, '  under 450', c < 450); row('triangles in the worst picture'.padEnd(55), t, '  under 1600000', t < 1.6e6); }
	fs.writeFileSync(path.join(SHOTS, 'junctions.json'), JSON.stringify(out)); await done(g, 'junctions');
});
