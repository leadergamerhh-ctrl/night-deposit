// Finds what a bullet, a shell or the chase camera touches in the picture: a grid over the still triangles.
import { THREE } from './gfx.js';
const KINDS = [['glass', /Glass|Mica|Lens/], ['wood', /Walnut|Mahogany|Oak|Pine|Board|Wood|Plank|Beech|Crate|Door|Sash/], ['metal', /Steel|Iron|Brass|Nickel|Chrome|Metal|Safe|Tin|Gilt|Silver|Gold|Olive|Black|Cast|Vh[A-Z]|Paint|Enamel|Green(?!r)/], ['stone', /Brick|Stone|Concrete|Asphalt|Sidewalk|Lino|Porcelain|Cobble|Ground/], ['cloth', /Cloth|Velvet|Felt|Leather|Seat|Awning|Curtain|Canvas|Paper|Cash/]];
export const kindOf = n => (KINDS.find(k => k[1].test(n)) || ['plaster'])[0];
function grid(T, cell, lo, hi) { // which triangles lie in which cube of space
	const n = T.length / 9, N = lo.map((l, a) => Math.max(1, Math.ceil((hi[a] - l) / cell + .001))), start = new Uint32Array(N[0] * N[1] * N[2] + 1), span = (i, f) => { const b = [0, 0, 0, 0, 0, 0]; for (let a = 0; a < 3; a++) { const x = T[i * 9 + a], y = T[i * 9 + 3 + a], z = T[i * 9 + 6 + a]; b[a] = Math.max(0, Math.floor((Math.min(x, y, z) - lo[a]) / cell)); b[a + 3] = Math.min(N[a] - 1, Math.floor((Math.max(x, y, z) - lo[a]) / cell)); } for (let z = b[2]; z <= b[5]; z++) for (let y = b[1]; y <= b[4]; y++) for (let x = b[0]; x <= b[3]; x++) f(x + N[0] * (y + N[1] * z)); };
	for (let i = 0; i < n; i++) span(i, c => { start[c + 1]++; }); for (let c = 0; c < start.length - 1; c++) start[c + 1] += start[c]; const fill = start.slice(), ids = new Uint32Array(start[start.length - 1]); for (let i = 0; i < n; i++) span(i, c => { ids[fill[c]++] = i; });
	return { T, N, lo, hi, cell, start, ids, seen: new Uint32Array(n), pass: 0 };
}
function trace(s, o, d, best, skipGlass) { // how far along a unit direction the first triangle of one grid is, or best; s.tri says which
	const { T, N, lo, cell, start, ids, seen } = s, pass = ++s.pass, O = [o.x, o.y, o.z], D = [d.x, d.y, d.z]; let t0 = 0, t1 = best;
	for (let a = 0; a < 3; a++) { const h = lo[a] + N[a] * cell; if (Math.abs(D[a]) < 1e-9) { if (O[a] < lo[a] || O[a] > h) t1 = -1; continue; } let p = (lo[a] - O[a]) / D[a], q = (h - O[a]) / D[a]; if (p > q) [p, q] = [q, p]; t0 = Math.max(t0, p); t1 = Math.min(t1, q); } if (t0 > t1) return best;
	const c = [0, 1, 2].map(a => Math.min(N[a] - 1, Math.max(0, Math.floor((O[a] + D[a] * (t0 + 1e-5) - lo[a]) / cell)))), st = D.map(Math.sign), dt = D.map(x => Math.abs(cell / x)), nx = [0, 1, 2].map(a => D[a] === 0 ? 1e9 : (lo[a] + (c[a] + (D[a] > 0 ? 1 : 0)) * cell - O[a]) / D[a]);
	for (let g = 0; g < 900; g++) {
		const k = c[0] + N[0] * (c[1] + N[1] * c[2]); for (let e = start[k]; e < start[k + 1]; e++) {
			const i = ids[e]; if (seen[i] === pass) continue; seen[i] = pass; const b = i * 9, ax = T[b], ay = T[b + 1], az = T[b + 2], e1x = T[b + 3] - ax, e1y = T[b + 4] - ay, e1z = T[b + 5] - az, e2x = T[b + 6] - ax, e2y = T[b + 7] - ay, e2z = T[b + 8] - az, px = d.y * e2z - d.z * e2y, py = d.z * e2x - d.x * e2z, pz = d.x * e2y - d.y * e2x, det = e1x * px + e1y * py + e1z * pz; if (Math.abs(det) < 1e-10) continue; const f = 1 / det, tx = o.x - ax, ty = o.y - ay, tz = o.z - az, u = (tx * px + ty * py + tz * pz) * f; if (u < 0 || u > 1) continue; const qx = ty * e1z - tz * e1y, qy = tz * e1x - tx * e1z, qz = tx * e1y - ty * e1x, w = (d.x * qx + d.y * qy + d.z * qz) * f; if (w < 0 || u + w > 1) continue; const t = (e2x * qx + e2y * qy + e2z * qz) * f;
			if (t > .001 && t < best && !(skipGlass && s.list[s.M[i]].kind === 'glass')) { best = t; s.tri = i; }
		}
		const a = nx[0] < nx[1] ? nx[0] < nx[2] ? 0 : 2 : nx[1] < nx[2] ? 1 : 2; if (nx[a] > Math.min(best, t1)) break; c[a] += st[a]; if (c[a] < 0 || c[a] >= N[a]) break; nx[a] += dt[a];
	}
	return best;
}
export class Rays {
	constructor() { this.sets = []; this.city = null; this.hit = { t: 0, p: new THREE.Vector3(), n: new THREE.Vector3(), kind: '', name: '', mesh: null, tri: 0 }; }
	add(root, cell) { // meshes must not move afterwards
		root.updateMatrixWorld(true); const list = []; let n = 0; root.traverse(o => { if (o.isMesh && o.geometry.index && !o.isInstancedMesh) { list.push([o, n]); n += o.geometry.index.count / 3; } }); if (!n) return; const T = new Float32Array(n * 9), M = new Uint16Array(n), S = new Int32Array(n), v = new THREE.Vector3(), lo = [1e9, 1e9, 1e9], hi = [-1e9, -1e9, -1e9]; let t = 0;
		list.forEach(([o], k) => { const p = o.geometry.attributes.position, I = o.geometry.index.array, P = new Float32Array(p.count * 3); for (let i = 0; i < p.count; i++) { v.fromBufferAttribute(p, i).applyMatrix4(o.matrixWorld); P[i * 3] = v.x; P[i * 3 + 1] = v.y; P[i * 3 + 2] = v.z; } for (let i = 0; i < I.length; i += 3, t++) { M[t] = k; S[t] = i; for (let c = 0; c < 3; c++) for (let a = 0; a < 3; a++) { const x = P[I[i + c] * 3 + a]; T[t * 9 + c * 3 + a] = x; if (x < lo[a]) lo[a] = x; if (x > hi[a]) hi[a] = x; } } });
		this.sets.push({ ...grid(T, cell, lo, hi), M, S, list: list.map(([o]) => ({ o, kind: kindOf(o.name) })) });
	}
	boxes(list) { this.solid = list.filter(b => b[7] !== 3).map(b => ({ x: b[0], z: -b[1], c: Math.cos(b[2]), s: Math.sin(b[2]), hx: b[3], hy: b[4], y0: b[5], y1: b[6], kind: b[7] === 2 ? 'metal' : b[7] === 1 ? 'wood' : 'stone' })); }
	sight(o, d, max) { const h = this.cast(o, d, max, false), t = h ? h.t : max; return this.city ? this.city.cast(o, d, t) : t; } // how far an eye could go: everything drawn counts, glass too
	outside(o, d, best) { // the street as the rules know it: turned boxes and the ground
		const H = this.hit; let win = null; if (d.y < -1e-4) { let t = (-.13 - o.y) / d.y, z = -(o.z + d.z * t); if (z > -4.1 || z < -16.1) t = -o.y / d.y; const x = o.x + d.x * t; z = -(o.z + d.z * t); if (t > .01 && t < best && !(Math.abs(x) < 4.4 && z > -.2 && z < 11.2)) { best = t; win = H; H.n.set(0, 1, 0); H.kind = 'stone'; } }
		for (const b of this.solid) { const X = o.x - b.x, Y = -(o.z - b.z), px = X * b.c + Y * b.s, py = -X * b.s + Y * b.c, dx = d.x * b.c - d.z * b.s, dy = -d.x * b.s - d.z * b.c; let t0 = .001, t1 = best, ax = -1, sg = 1; const f = (p, v, l, h, a) => { if (Math.abs(v) < 1e-9) { if (p < l || p > h) t1 = -1; return; } let q = (l - p) / v, r = (h - p) / v, k = -1; if (q > r) { const w = q; q = r; r = w; k = 1; } if (q > t0) { t0 = q; ax = a; sg = k; } if (r < t1) t1 = r; }; f(px, dx, -b.hx, b.hx, 0); if (t1 < t0) continue; f(py, dy, -b.hy, b.hy, 1); if (t1 < t0) continue; f(o.y, d.y, b.y0, b.y1, 2); if (t1 < t0 || ax < 0 || t0 >= best) continue; best = t0; win = H; H.kind = b.kind; if (ax === 2) H.n.set(0, sg, 0); else if (ax) H.n.set(-b.s * sg, 0, -b.c * sg); else H.n.set(b.c * sg, 0, -b.s * sg); }
		if (win) { H.t = best; H.p.copy(o).addScaledVector(d, best); H.name = 'street'; H.mesh = null; H.set = null; } return win;
	}
	cast(o, d, max, skipGlass = false) { // nearest thing along a unit direction, or null
		let best = max, win = null, tri = 0; for (const s of this.sets) { const t = trace(s, o, d, best, skipGlass); if (t < best) { best = t; win = s; tri = s.tri; } }
		if (this.solid) { const q = this.outside(o, d, best); if (q) return q; } if (!win) return null; const H = this.hit, T = win.T, b = tri * 9, m = win.list[win.M[tri]]; H.t = best; H.p.copy(o).addScaledVector(d, best); H.n.set((T[b + 4] - T[b + 1]) * (T[b + 8] - T[b + 2]) - (T[b + 5] - T[b + 2]) * (T[b + 7] - T[b + 1]), (T[b + 5] - T[b + 2]) * (T[b + 6] - T[b]) - (T[b + 3] - T[b]) * (T[b + 8] - T[b + 2]), (T[b + 3] - T[b]) * (T[b + 7] - T[b + 1]) - (T[b + 4] - T[b + 1]) * (T[b + 6] - T[b])).normalize(); if (H.n.dot(d) > 0) H.n.negate(); H.kind = m.kind; H.name = m.o.name; H.mesh = m.o; H.tri = win.S[tri]; H.set = win; H.at = tri; return H;
	}
}
// The city as it is drawn: one grid for every model, asked in the frame of each thing that stands near. Eyes stay out of it; the rules know only plain boxes there.
const SKIP = /Street_|Intersection|Junction|Alley_|Yards|Pigeon|AlleyCat|Name_|Neon|Laundry|Cables|WaterTower|TrainCar/, L = new THREE.Vector3(), W = new THREE.Vector3(), H = new THREE.Vector3();
export class City {
	constructor(d) { this.d = d; this.grids = new Map(); this.list = []; this.at = null; this.off = false; const [a, n] = d.meta.cars; this.all = []; for (let i = 0; i < d.n; i++) if ((i < a || i >= a + n) && !SKIP.test(d.names[d.kind[i]])) this.all.push(i); }
	grid(i) { // turned upright, in metres, stretched like the thing itself; its place and turn stay outside
		const d = this.d, k = d.kind[i], sx = d.D[i * 8 + 4], sy = d.D[i * 8 + 5], key = k + ' ' + sx + ' ' + sy; let g = this.grids.get(key); if (g) return g; const l = d.sets[k].lods[0], p = l.share[0], I = l.ix.array, m = d.sets[k].m.s, T = new Float32Array(I.length * 3), lo = [1e9, 1e9, 1e9], hi = [-1e9, -1e9, -1e9];
		for (let j = 0, t = 0; j < I.length; j++) for (const v of [p.getX(I[j]) * m * sx, p.getZ(I[j]) * m, -p.getY(I[j]) * m * sy]) { const a = t % 3; if (v < lo[a]) lo[a] = v; if (v > hi[a]) hi[a] = v; T[t++] = v; } this.grids.set(key, g = grid(T, d.list[k].r > 4 ? .4 : .2, lo, hi)); return g;
	}
	warm() { for (const i of this.all) this.grid(i); }
	near(p, r) { // what stands within r metres; asked again only after half a metre
		const d = this.d, C = d.C; if (this.at && this.r >= r && Math.hypot(p.x - this.at[0], p.z - this.at[1]) < .5 && this.was === d.n) return this.list; this.at = [p.x, p.z]; this.r = r; this.was = d.n; this.list = []; for (const i of this.all) if (Math.hypot(C[i * 4] - p.x, C[i * 4 + 1] + p.z) < C[i * 4 + 3] + r + .5) { const k = i * 8, t = d.D[k + 3]; this.list.push({ i, g: this.grid(i), x: d.D[k], y: d.D[k + 2], z: -d.D[k + 1], c: Math.cos(t), s: Math.sin(t) }); } return this.list;
	}
	into(o, p, out) { const x = p.x - o.x, z = p.z - o.z; return out.set(x * o.c - z * o.s, p.y - o.y, x * o.s + z * o.c); }
	gap(p, home, best, ask) { if (this.off) return; for (const o of this.near(p, 1.6)) { const was = best.d; ask(o.g, this.into(o, p, L), this.into(o, home, H)); if (best.d < was) { const x = best.x, z = best.z; best.x = x * o.c + z * o.s; best.z = z * o.c - x * o.s; } } }
	cast(o, d, max) { let best = max; if (!this.off) for (const q of this.near(o, 9)) { if (Math.hypot(o.x - q.x, o.z - q.z) - 26 > best) continue; W.set(d.x * q.c - d.z * q.s, d.y, d.x * q.s + d.z * q.c); best = trace(q.g, this.into(q, o, L), W, best, false); } return best; }
}
// Panes: separate sheets of glass inside one mesh, so a single one can fall out of its frame.
export class Panes {
	constructor() { this.all = []; }
	add(root) {
		root.updateMatrixWorld(true); root.traverse(o => { if (!o.isMesh || !/Glass/.test(o.name) || /Edge|Lit|Dim/.test(o.name)) return; const p = o.geometry.attributes.position, I = o.geometry.index.array, key = new Map(), id = new Int32Array(p.count), par = [], v = new THREE.Vector3(), find = a => { while (par[a] !== a) a = par[a] = par[par[a]]; return a; };
			for (let i = 0; i < p.count; i++) { v.fromBufferAttribute(p, i).applyMatrix4(o.matrixWorld); const k = Math.round(v.x * 250) + ',' + Math.round(v.y * 250) + ',' + Math.round(v.z * 250); let q = key.get(k); if (q === undefined) { q = par.length; par.push(q); key.set(k, q); } id[i] = q; }
			for (let i = 0; i < I.length; i += 3) { const a = find(id[I[i]]), b = find(id[I[i + 1]]), c = find(id[I[i + 2]]); par[b] = a; par[find(c)] = find(a); }
			const by = new Map(); for (let i = 0; i < I.length; i += 3) { const r = find(id[I[i]]); let g = by.get(r); if (!g) by.set(r, g = { mesh: o, tris: [], box: new THREE.Box3(), gone: false }); g.tris.push(i); for (let c = 0; c < 3; c++) g.box.expandByPoint(v.fromBufferAttribute(p, I[i + c]).applyMatrix4(o.matrixWorld)); } this.all.push(...by.values()); });
	}
	near(p, r) { const b = new THREE.Box3(), t = g => !g.gone && b.copy(g.box).expandByScalar(r ?? .06).containsPoint(p); return r === undefined ? this.all.find(t) : this.all.filter(t); } // the pane at a point, or all panes in reach
	smash(g) { if (g.gone) return; g.gone = true; const x = g.mesh.geometry.index; g.old = g.tris.map(i => [x.array[i], x.array[i + 1], x.array[i + 2]]); for (const i of g.tris) x.array[i] = x.array[i + 1] = x.array[i + 2] = 0; x.needsUpdate = true; }
	mend() { for (const g of this.all) if (g.gone) { g.gone = false; const a = g.mesh.geometry.index; g.tris.forEach((i, k) => a.array.set(g.old[k], i)); a.needsUpdate = true; } }
}
