// Loads arsenal.glb and crew.glb: shared materials, first-person arms and guns, people with split upper and lower body.
import * as THREE from 'three';
import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js';

export const GRAIN = 4; // the second UV set covers 4 m from -1 to 1
export function palette(rows) { // [name, r, g, b, rough, metal] in sRGB bytes -> two 16 x 16 pictures
	const c = new Uint8Array(1024).fill(255), o = new Uint8Array(1024).fill(255);
	rows.forEach((r, i) => { c.set([r[1], r[2], r[3], 255], i * 4); o.set([255, r[4], r[5], 255], i * 4); });
	const t = (d, srgb) => { const x = new THREE.DataTexture(d, 16, 16, THREE.RGBAFormat); x.magFilter = x.minFilter = THREE.NearestFilter; if (srgb) x.colorSpace = THREE.SRGBColorSpace; x.needsUpdate = true; return x; };
	return { map: t(c, true), orm: t(o, false), data: c, index: Object.fromEntries(rows.map((r, i) => [r[0], i])) };
}
export function tint(pal, colours) { // a copy of the palette with some materials repainted: {Ch_Suit: [r, g, b]}, bytes
	const d = pal.data.slice(); for (const k in colours) if (k in pal.index) d.set(colours[k], pal.index[k] * 4);
	const x = pal.map.clone(); x.image = { data: d, width: 16, height: 16 }; x.needsUpdate = true; return { ...pal, map: x, data: d };
}
// The materials every mesh of the two files uses, by name. dir ends with a slash. aniso: 1 to 8.
export function materials(meta, dir = 'data/', aniso = 4) {
	const L = new THREE.TextureLoader(), P = palette(meta.palette), g = meta.grain;
	const tex = (n, kind, srgb) => { const t = L.load(dir + 'arsenal_' + n + '.jpg'); t.wrapS = t.wrapT = THREE.RepeatWrapping; t.channel = 1; t.repeat.setScalar(GRAIN / g[kind]); t.anisotropy = aniso; if (srgb) t.colorSpace = THREE.SRGBColorSpace; return t; };
	const base = (n, s) => ({ vertexColors: true, map: P.map, roughnessMap: P.orm, metalnessMap: P.orm, roughness: 1, metalness: 1, normalMap: n, normalScale: new THREE.Vector2(s, s) });
	const w = tex('walnut_N', 'walnut'), wr = tex('walnut_R', 'walnut'); g.wood ??= g.walnut;
	const paint = L.load(dir + 'arsenal_masks_C.jpg'); paint.colorSpace = THREE.SRGBColorSpace; paint.flipY = false; paint.anisotropy = aniso;
	const m = {
		mask: new THREE.MeshStandardMaterial({ vertexColors: true, map: paint, roughness: .36, metalness: .12, normalMap: tex('steel_N', 'steel'), normalScale: new THREE.Vector2(.12, .12) }), glow: new THREE.MeshStandardMaterial({ color: 0x000000, emissive: 0xff6a18, emissiveIntensity: 1.6, side: THREE.DoubleSide }),
		hard: new THREE.MeshStandardMaterial(base(tex('steel_N', 'steel'), .13)), cloth: new THREE.MeshStandardMaterial(base(tex('twill_N', 'twill'), .8)), leather: new THREE.MeshStandardMaterial(base(tex('leather_N', 'leather'), .32)),
		people: new THREE.MeshStandardMaterial(base(tex('twill_N', 'twill'), .7)), wood: new THREE.MeshStandardMaterial({ vertexColors: true, map: tex('walnut_C', 'walnut', true), normalMap: w, roughnessMap: wr, roughness: 1, metalness: 0, normalScale: new THREE.Vector2(.5, .5) })
	};
	for (const k in m) m[k].name = k; m.palette = P; return m;
}
export async function open(url, mats, get = u => fetch(u).then(r => r.arrayBuffer())) {
	const g = await new GLTFLoader().parseAsync(await get(url), ''); g.scene.traverse(o => { if (o.isMesh) o.material = mats[o.material.name] || o.material; });
	g.clips = Object.fromEntries(g.animations.map(a => [a.name, a])); return g;
}

// ------------------------------------------------------------------------------------------------- first person
// Arms, guns and held things for one camera. Parent `root` to the hand camera (gaze -Z, metres, eye at 0).
//   const fp = new FirstPerson(glb, meta); fp.gun('riveter'); fp.play('reload'); fp.update(dt, {aim: 0..1})
// sway: a small move p and turn q on top of the clip; `eye` 0 turns about the grip, 1 about the eye. scrub(name, time): a clip run by the caller's own clock.
// play(name): a clip of the current gun ('fire', 'reload', ...), or 'free_drill_place' and the like. Finished one-shot clips fall back to `base`.
const _m = new THREE.Matrix4(), _q = new THREE.Quaternion(), _s = new THREE.Vector3(1, 1, 1), V3 = (x, y, z) => new THREE.Vector3(x, y, z);
export class FirstPerson {
	constructor(glb, meta) {
		this.meta = meta; this.root = glb.scene.getObjectByName('fp'); this.scene = glb.scene; this.mix = new THREE.AnimationMixer(this.root); this.act = {}; this.events = []; this.n = {};
		this.root.traverse(o => { this.n[o.name] = o; if (o.isMesh) { o.frustumCulled = false; o.castShadow = false; } });
		for (const k in glb.clips) if (meta.clips[k]) { const a = this.act[k] = this.mix.clipAction(glb.clips[k]), c = meta.clips[k]; if (!c.loop) { a.setLoop(THREE.LoopOnce); a.clampWhenFinished = true; } }
		this.arm = meta.arm; this.inv = {}; this.aim = 0; this.base = 'idle'; this.sway = { p: V3(0, 0, 0), q: new THREE.Quaternion(), eye: 1 }; this.g = null; this.face('heron'); this.items();
		for (const t of ['r', 'l']) this[t] = { S: V3(...this.arm.shoulder[t === 'l' ? 1 : 0]), P: V3(...this.arm.pole[t === 'l' ? 1 : 0]), left: t === 'l' };
	}
	face(name) { const m = this.scene.getObjectByName('mask_' + name), h = this.n.item_mask; if (!m || !h) return; if (this.own) h.remove(this.own); this.own = m.clone(true); this.own.position.set(0, 0, 0); this.own.rotation.set(0, Math.PI, 0); this.own.traverse(o => { o.frustumCulled = false; }); h.add(this.own); } // the mask that the hands put on
	node(k) { return this.n[this.g + '_' + k] || this.n[k]; }                                   // 'cylinder', 'item_drill', 'hand_l'
	gun(name) { this.g = name; for (const k in this.meta.guns) this.n[k].visible = k === name; for (const k of ['shell', 'spent', 'loader']) if (name && this.n[name + '_' + k]) this.n[name + '_' + k].visible = false; if (name) this.play('idle', { fade: 0 }); }
	items(list = []) { for (const k in this.meta.items) this.n['item_' + k].visible = list.includes(k); }
	has(k) { return !!(this.act[this.g + '_' + k] || this.act[k]); }
	length(k) { return (this.meta.clips[this.g + '_' + k] || this.meta.clips[k]).length; }
	play(k, { fade = .10, speed = 1, seconds = 0, at = 0, then = null } = {}) {                  // seconds: stretch the clip to this time
		const id = this.act[this.g + '_' + k] ? this.g + '_' + k : k, a = this.act[id], c = this.meta.clips[id]; if (!a) return null; const old = this.cur;
		if (old && old.a === a && c.loop) { a.timeScale = seconds ? c.length / seconds : speed; return a; }
		if (id.startsWith('free_')) for (const q in this.meta.guns) this.n[q].visible = false; else if (this.g) this.n[this.g].visible = true;
		this.items(c.items.filter(x => this.meta.items[x])); for (const q of ['shell', 'loader', 'spent']) { const o = this.g && this.n[this.g + '_' + q]; if (o) o.visible = c.items.includes(q); }
		a.reset(); a.time = at; a.timeScale = seconds ? c.length / seconds : speed; a.enabled = true; a.setEffectiveWeight(1); a.play();
		if (old && old.a !== a) { if (fade) { a.fadeIn(fade); old.a.fadeOut(fade); } else old.a.stop(); }
		this.cur = { a, id, k, c, last: at - 1e-4, then }; return a;
	}
	scrub(k, t, o) { if (this.cur?.k !== k) this.play(k, o); const c = this.cur; c.a.paused = true; c.a.time = Math.min(c.c.length - 1e-4, Math.max(0, t)); }
	get busy() { return !!this.cur && !this.cur.c.loop; }
	pose(k, t) { for (const q in this.act) this.act[q].stop(); this.cur = null; this.play(k, { fade: 0 }); this.cur.a.paused = true; this.cur.a.time = t; }
	update(dt, { aim = this.aim } = {}) {
		this.aim = aim; this.events.length = 0; const O = this.n.gun, W = this.raw ||= { p: O.position.clone(), q: O.quaternion.clone() }; O.position.copy(W.p); O.quaternion.copy(W.q); this.mix.update(dt); W.p.copy(O.position); W.q.copy(O.quaternion); const c = this.cur; // the mixer writes only what has changed: without this the sway of a still clip adds up, frame after frame
		if (c) {
			for (const e in c.c.events) { const t = c.c.events[e]; if (t > c.last && t <= c.a.time) this.events.push(e); } c.last = c.a.time;
			if (!c.c.loop && c.a.time >= c.c.length - 1e-5) this.play(c.then || (this.g ? this.base : c.k), { fade: .12 });
		}
		const G = this.n.gun, g = this.g && this.meta.guns[this.g], k = aim * aim * (3 - 2 * aim);
		if (g && k > 0) {                                                                         // keep the movement of the clip, move its rest pose from hip to eye
			const h = this.inv[this.g] ||= new THREE.Matrix4().compose(V3(...g.hip.p), new THREE.Quaternion(...g.hip.q), _s).invert(); _m.compose(G.position, G.quaternion, _s).premultiply(h); const p = V3(), q = new THREE.Quaternion(), s = V3(); _m.decompose(p, q, s); const hush = (!c || c.c.loop ? .94 : .6) * k; p.multiplyScalar(1 - hush); q.slerp(_q.identity(), hush); // breath must not carry the sights off the mark
			const b = V3(...g.hip.p).lerp(V3(...g.aim.p), k), r = new THREE.Quaternion(...g.hip.q).slerp(new THREE.Quaternion(...g.aim.q), k); G.position.copy(p.applyQuaternion(r)).add(b); G.quaternion.copy(r).multiply(q);
		}
		const w = this.sway, e = V3().copy(G.position).multiplyScalar(w.eye).applyQuaternion(w.q); G.position.multiplyScalar(1 - w.eye).add(e).add(w.p); G.quaternion.premultiply(w.q); G.updateMatrix(); this.limb('r'); this.limb('l');
	}
	limb(t) { // same rule as limb() in Art/kit/arsenal.py; while aiming the right elbow hangs lower, so the sleeve stays out of the sights
		const A = this[t], n = this.n, H = n['hand_' + t], L1 = this.arm.upper, L2 = this.arm.fore; H.updateMatrix(); const W = _m.multiplyMatrices(n.gun.matrix, H.matrix), w = V3().setFromMatrixPosition(W), hx = V3().setFromMatrixColumn(W, 0), hy = V3().setFromMatrixColumn(W, 1), S = A.S.clone(), k = A.left ? 0 : this.aim, d = w.clone().sub(S.setY(S.y - .34 * k)), far = (L1 + L2) * .975;
		if (d.length() > far) { S.copy(w).addScaledVector(d.normalize(), -far); d.copy(w).sub(S); }
		const L = Math.max(d.length(), .12), u = d.normalize(), p = A.P.clone().multiplyScalar(.45 + 1.4 * k).add(w.clone().addScaledVector(hx, -L2).sub(S).divideScalar(L1)); p.addScaledVector(u, -p.dot(u)).normalize(); const ca = Math.max(-1, Math.min(1, (L1 * L1 + L * L - L2 * L2) / (2 * L1 * L))), E = S.clone().addScaledVector(u, L1 * ca).addScaledVector(p, L1 * Math.sqrt(1 - ca * ca));
		const x = w.clone().sub(E).normalize(), y = p.clone().multiplyScalar(A.left ? 1 : -1); y.addScaledVector(x, -y.dot(x)).normalize(); const z = x.clone().cross(y); hy.addScaledVector(x, -hy.dot(x)); const a = hy.length() > .15 ? Math.atan2(hy.dot(z), hy.dot(y)) : 0, F = new THREE.Matrix4().makeBasis(x, y, z), q = new THREE.Quaternion().setFromRotationMatrix(F), X = V3(1, 0, 0);
		const xu = E.clone().sub(S).normalize(), yu = y.clone().addScaledVector(xu, -y.dot(xu)).normalize(), U = n['upperarm_' + t], lo = n['lowerarm_' + t], tw = n['twist_' + t]; U.position.copy(S); U.quaternion.setFromRotationMatrix(F.makeBasis(xu, yu, xu.clone().cross(yu)));
		lo.position.copy(E); lo.quaternion.copy(q).multiply(_q.setFromAxisAngle(X, a * .35)); tw.position.copy(w); tw.quaternion.copy(q).multiply(_q.setFromAxisAngle(X, a * .85));
	}
	world(k, out = V3()) { const g = this.meta.guns[this.g]; this.n.gun.updateWorldMatrix(true, false); return out.fromArray(g[k]).applyMatrix4(this.n.gun.matrixWorld); }   // 'muzzle', 'eject'
}
