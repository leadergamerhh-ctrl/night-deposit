// Your own two hands. They live in a layer of their own in front of the camera, so a wall never cuts through a gun.
// The clips of arsenal.glb carry what the hands do; everything that follows the body (steps, turns, landings, walls) is laid on top of them here.
import { THREE } from './gfx.js';
import { Spring, clamp, lerp, ease, smooth, opt, rand } from './core.js';
import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js';
import { FirstPerson } from '../data/crew_kit.js';
const V3 = THREE.Vector3, { sin, cos, abs, min, max, PI } = Math, FOV = 54, MASK_T = 1.2; // seconds the mask key is held (MaskTime in the rules)
export const NAMES = ['alderman', 'harbor', 'riveter', 'longshore'], MASKS = ['heron', 'moon', 'furnace', 'clock'];
// kick: back, up and roll that a shot adds to its clip. fov: of the view while aiming. weight: how far the gun trails behind the body. low: length that has to fit in front of a wall, m
const G = [
	{ kick: [.020, .060, .05], fov: 60, weight: .8, low: .62 }, { kick: [.034, .050, .035], fov: 62, weight: 1.15, low: .98 },
	{ kick: [.009, .013, .012], fov: 62, weight: 1.2, low: .92 }, { kick: [.030, .045, .03], fov: 24, weight: 1.25, low: 1.0, scope: true }];
// What the hands do while he works on something, by the number of the job (EDo): clip, how, how far up they are held.
// how: 0 the clip repeats, 1 it follows the job from end to end, over 1 that many blows, the last one lands as the job ends, below 0 the job is the part of the clip from a quarter to there. What is left of the clip then plays out by itself.
const USE = ['use', 0, .035], JOBS = { 3: USE, 4: USE, 5: USE, 6: ['smash', 4, .01], 7: USE, 8: USE, 9: USE, 10: USE, 11: ['key', -.8, .03], 12: ['revive', 0, .14], 13: ['revive', 0, .14], 14: ['drill_place', 1, 0], 15: USE, 16: USE, 17: USE, 18: ['smash', 1.01, .01], 19: USE, 20: ['bag_lift', -.7, .10], 21: ['bag_throw', -.45, .01], 22: ['rope', -.84, .07], 23: USE, 24: ['revive', 0, .11], 25: USE, 26: USE, 27: USE, 28: USE, 29: USE };
const swing = u => u < .25 ? .20 * smooth(u * 4) : u < .85 ? lerp(.20, -.12, smooth((u - .25) / .6)) : -.12 * (1 - (u - .85) / .15); // between two blows: through, back up, down again
const bump = (t, a, b) => t > 0 && t < 1 ? smooth(t / a) * (1 - smooth((t - b) / (1 - b))) : 0;
export class Hands {
	constructor(view, fx) {
		this.v = view; this.fx = fx; this.root = new THREE.Group(); this.root.visible = false; view.hands.add(this.root); this.still = []; this.q = new V3(); this.m = new V3(); this.e = new THREE.Euler(0, 0, 0, 'YXZ'); this.w = new THREE.Matrix4(); this.w2 = new THREE.Matrix4(); this.i = -1; this.next = -1; this.up = 0; this.ads = 0; this.kick = 0; this.sinceShot = 9;
		const S = (k, d) => new Spring(k, d); this.s = { lx: S(110, 17), ly: S(110, 17), kz: S(260, 20), kp: S(210, 17), kr: S(160, 14), kx: S(160, 14), drop: S(130, 15) }; this.reset();
	}
	reset() { Object.assign(this, { mode: '', gate: 0, run: 0, near: 0, low: 0, brace: 0, waited: false, ping: 0, crouch: 0, bag: 0, t: 0, amp: 0, step: 0, vx: 0, vf: 0, ve: 0, wx: 0, wf: 0, eye: null, rel: false, relWas: 0, shot: false, maskP: 0, helm: 0, out: 0, job: null, rest: 0, lift: 0 }); for (const k in this.s) this.s[k].x = this.s[k].v = 0; }
	async load(get, gearSurfaces) {
		const [meta, bin] = await Promise.all([fetch('data/arsenal.json').then(r => r.json()), get('data/arsenal.glb')]), g = await new GLTFLoader().parseAsync(bin, ''), sf = this.sf = gearSurfaces(meta), own = []; g.clips = Object.fromEntries(g.animations.map(a => [a.name, a]));
		g.scene.traverse(o => { if (o.isMesh && (o.material.name === 'mask' || o.material.name === 'glow')) own.push([o, o.material.name]); }); sf.dress(g.scene);
		const px = (...c) => { const t = new THREE.DataTexture(new Uint8Array([...c, 255]), 1, 1, THREE.RGBAFormat); t.needsUpdate = true; return t; }, ink = new THREE.TextureLoader().load('data/arsenal_masks_C.jpg'); ink.flipY = false; ink.anisotropy = 8;
		sf.mask = sf.make('mask', ink, sf.T.steel, px(255, 92, 26), .2, .12); sf.glow = sf.make('glow', px(255, 106, 24), sf.T.steel, px(255, 160, 0), .2, 0); sf.glow.uniforms.uGlow.value = 1.4; for (const [o, k] of own) o.material = sf[k];
		this.file = g; this.meta = meta; g.scene.updateMatrixWorld(true); NAMES.forEach((n, i) => { const o = g.scene.getObjectByName(n).clone(true), away = []; o.traverse(c => { if (/_(shell|spent|loader)$/.test(c.name)) away.push(c); c.visible = true; }); away.forEach(c => c.removeFromParent()); o.position.set(0, 0, 0); this.still[i] = o; });
		this.fp = new FirstPerson(g, meta); this.root.add(this.fp.root); this.fp.gun(null); return this;
	}
	world(i) { return this.still[i]?.clone(true) || null; }                                       // the same gun for other people's hands and for the floor
	mask(i) { const o = this.file?.scene.getObjectByName('mask_' + (MASKS[i] || i)); return o ? o.clone(true) : null; } // a mask for a head: faces +z, chin on y 0, the head's axis at 0
	face(i) { this.fp?.face(MASKS[i] || i); }                                                     // the one that you put on yourself
	set_(i) { if (this.i === i && this.fp.g === NAMES[i] && this.mode === 'gun') return; this.i = i; this.fp.gun(NAMES[i]); this.mode = 'gun'; this.rel = false; }
	take(i, quick) { if (this.next === i || this.i === i && this.next < 0) return; if (this.i === i) { this.next = -1; if (this.mode === 'gun') this.fp.play('draw', { fade: .05, seconds: .36, at: .05 }); return; } this.next = i; this.swap = quick ? .10 : .17; if (this.mode === 'gun') { this.rel = false; this.fp.play('away', { fade: .05, seconds: this.swap }); } this.out = this.swap; }
	shoot(i, power = 1) { // called before update(), so the gun moves in the same picture as the flash
		const k = G[i].kick, s = this.s, a = this.ads > .5 ? .55 : 1; if (this.fp) { this.set_(i); this.next = -1; this.gate = this.up = 1; this.rest = 0; const c = this.fp.cur; this.fp.play('fire', { fade: !c || c.k === 'fire' || c.k === 'idle' ? 0 : .05, at: .012 }); this.fp.cur.a.time = .012; this.rel = false; } this.shot = true; this.low = this.run = 0;
		s.kz.hit(k[0] * 26 * a * power); s.kp.hit(k[1] * 16 * a * power); s.kr.hit(rand(-1, 1) * k[2] * 16 * a); s.kx.hit(rand(-1, 1) * k[1] * 5 * a);
	}
	heard() { this.ping = .13; const M = opt.motion ? .35 : 1; this.s.kp.hit(.5 * M); this.s.kz.hit(.35 * M); } // a press that has to wait for the hands: a short jolt says that it arrived
	dry() { if (this.mode === 'gun' && !this.rel) this.fp.play('dry', { fade: .02 }); }
	hit() { if (this.mode === 'gun') { this.rel = false; this.fp.play('melee', { fade: .05 }); } } land(v) { this.s.drop.hit(-v * 1.1); } reload() {}
	toss(far) { this.job = far ? ['toss', -1, 0] : ['use', -1, .035]; this.mode = this.job[0]; this.gate = .6; this.next = -1; this.at = far ? .09 : .1; this.rest = far ? .5 : .55; this.rel = false; this.low = 0; } // throws a tool, or sets it down: the hands move in the very next picture
	point() { const F = this.fp; if (this.mode === 'gun' && !this.rel && !this.shot && this.next < 0 && this.ads < .3 && F.has('point')) F.play('point', { fade: .04, at: .05 }); else this.heard(); }
	throwBag() { if (this.mode === 'gun' && !this.rel && !this.shot) this.fp.play('carry_throw', { fade: .05, at: .15 }); this.bag = 0; }
	// What should the hands be doing? 'gun', a free clip, or nothing.
	want(s, o) {
		if (o.drive?.in && o.car && opt.seat) return 'steer'; if (!('masked' in s) || o.drive?.in || s.inCar || s.dial || s.stage > 3 || s.taken) return ''; const m = this.v.mask;
		if (s.mask > 0 && (!s.masked || s.roam || s.gray)) return s.masked ? 'mask_off' : 'mask_on'; if (m > 0 && m < .5 && !(s.masked && s.aiming) || !s.masked && this.maskP > .02) return s.masked || this.mode === 'mask_on' ? 'mask_on' : ''; if (o.drive?.entering > .04 && !(s.climb > 0) && !s.aiming) return 'use'; const j = s.busyKind > 2 && JOBS[s.busyKind]; if (this.rest > 0 && this.job?.[0] === this.mode && (!s.aiming || this.job[1] === -1) && !(s.climb > 0) && !(s.down > 0)) return this.mode; if (s.climb > 0) return s.masked ? 'gun' : 'vault'; return j ? j[0] : s.masked ? 'gun' : '';
	}
	update(dt, s, o = {}) { // s: numbers of the rules. o: lookX, lookY (this frame), ahead (metres to a wall), drive (state of the drive), car (its body: x y yaw pitch roll heave dome tip steer), into (0..1 while the view moves into the car)
		const F = this.fp, v = this.v; if (!F) return; v.handsOn = true; const M = opt.motion ? .35 : 1, B = opt.bob ? M : 0; this.t += dt; if (this.sinceShot === 0 && !this.shot) this.dry(); this.sinceShot += dt;
		// one thing at a time: what is in the hands goes down before the next comes up, except for a shot, a mask and the wheel
		this.door = smooth((o.drive?.entering || 0) * 1.6); // the hands go to the handle of the car
		const to = this.want(s, o), gun = to === 'gun', now = this.mode; if (v.handCam.fov !== FOV && to !== 'steer') { v.handCam.fov = FOV; v.handCam.updateProjectionMatrix(); }
		if (to !== now) { const fast = !now || to === 'steer' || now === 'steer' || to === 'vault'; this.gate = fast ? 0 : max(0, this.gate - dt / (s.busyKind === 18 || s.busyKind === 20 || s.busyKind === 21 ? .06 : .13)); if (this.gate <= 0) { this.mode = to; this.rel = false; if (gun) { this.i = this.next >= 0 ? this.next : s.gun; this.next = -1; F.gun(NAMES[this.i]); F.play('draw', { fade: 0, seconds: G[this.i].low > .7 ? .42 : .34 }); this.gate = 1; } else if (to) this.gate = to === 'mask_on' || to === 'vault' || to === 'steer' ? 1 : .01; } }
		else if (to && !gun) this.gate = min(1, this.gate + dt / .14);
		if (gun && this.mode === 'gun' && this.next < 0 && s.gun !== this.i && !this.shot) this.take(s.gun, s.down > 0);
		if (this.next >= 0 && this.mode === 'gun' && (this.out -= dt) <= 0) { const n = this.next; this.next = -1; this.i = n; F.gun(NAMES[n]); F.play('draw', { fade: 0, seconds: s.down > 0 ? .24 : .36 }); }
		this.up = this.mode === 'gun' ? this.gate : 0; const show = this.root.visible = !!this.mode; if (!show) { this.settle(dt, s, o); this.shot = false; this.ads = 0; return; }
		if (this.mode === 'steer') return this.drive(dt, o); if (this.root.matrixAutoUpdate === false) { this.root.matrixAutoUpdate = true; this.root.position.set(0, 0, 0); this.root.quaternion.identity(); this.root.scale.set(1, 1, 1); }
		this.settle(dt, s, o); if (this.mode === 'gun') this.gunClips(dt, s); else this.freeClips(dt, s); this.pose(s, M, B); F.update(dt, { aim: this.ads }); this.shot = false; if (this.scoped) v.handsOn = false; // the eye is at the glass
	}
	gunClips(dt, s) {
		const F = this.fp, k = F.cur?.k, climb = s.climb > 0, bag = s.bagKind > 0, free = !F.busy || k === 'carry_in' || k === 'carry_out', quiet = this.next < 0 && k !== 'draw' && k !== 'away';
		const a = s.aiming && s.reloadLeft <= 0 && !climb && quiet, own = 'aimIn' in s && s.gun === this.i; this.ads = own && quiet ? 1 - (1 - clamp(s.aimIn, 0, 1)) ** 2 : lerp(this.ads, a ? 1 : 0, ease(a ? 19 : 15, dt)); if (this.ads < .001) this.ads = 0; if (this.ads > .999) this.ads = 1;
		const busy = s.aiming || s.reloadLeft > 0 || this.sinceShot < .9 || s.down > 0, carry = bag && !busy && !climb, run = s.sprinting && s.speed > 3.8 && !busy && !climb && !(s.slide > 0) && !carry; F.base = carry ? 'carry' : run ? 'sprint' : 'idle';
		if (climb) { F.scrub('vault', s.climb, { fade: .07 }); this.vault = true; return; } if (this.vault) { this.vault = false; if (F.cur?.k === 'vault') F.play(F.base, { fade: .12 }); }
		if (s.reloadLeft > 0 && s.gun === this.i && quiet) { // the clock of the rules drives the clip, so hands and magazine agree at any speed
			const T = max(.1, s.reloadTime), fresh = !this.rel, shell = this.i === 1; if (fresh) { this.rel = true; this.empty = s.mag < 1; } const id = shell ? 'reload_shell' : this.empty ? 'reload_empty' : 'reload'; if (fresh || F.cur.k !== id) F.play(id, { fade: shell ? .17 : .10 }); F.scrub(id, (1 - s.reloadLeft / T) * F.length(id)); return;
		}
		if (this.rel) { this.rel = false; if (!this.shot && /^reload/.test(F.cur.k)) { if (this.i === 1) F.play(this.empty ? 'reload_out_empty' : 'reload_out', { fade: .08 }); else F.play(F.base, { fade: .14 }); } }
		if (free && quiet && !this.shot) { const c = F.cur.k; if (carry && c !== 'carry' && c !== 'carry_in') F.play('carry_in', { fade: .05, then: 'carry' }); else if (!carry && (c === 'carry' || c === 'carry_in')) F.play('carry_out', { fade: .05 }); else if (!F.busy && c !== F.base) F.play(F.base, { fade: F.base === 'sprint' ? .20 : .11 }); }
		if (F.cur.k === 'sprint') F.scrub('sprint', B_(s, this) * F.length('sprint'));
	}
	freeClips(dt, s) {
		const F = this.fp, m = this.mode, P = clamp(s.busy || 0, 0, 1), hold = clamp((s.mask || 0) / MASK_T, 0, 1), id = 'free_' + m; this.ads = 0;
		if (m === 'mask_on') { if (s.masked) F.scrub(id, .92 + clamp(this.v.mask / .5, 0, 1) * .28); else { this.maskP = s.mask > 0 ? hold : max(0, this.maskP - dt * 3.2); F.scrub(id, this.maskP * .92, { fade: 0 }); } if (s.masked) this.maskP = 0; return; } this.maskP = 0;
		if (m === 'mask_off') return F.scrub(id, hold * F.length(id), { fade: 0 }); if (m === 'vault') return F.scrub(id, s.climb, { fade: 0 });
		const j = JOBS[s.busyKind], L = F.length(id), n = j?.[1] || 0; if (j?.[0] === m && !(this.rest > 0 && j !== this.job)) { this.job = j; const hit = F.meta.clips[id].events.hit || 0, u = P * Math.floor(n), i = min(Math.floor(u), Math.floor(n) - 1);
			this.at = !n ? 0 : n === 1 ? P * L : n < 0 ? lerp(.25, -n, P) * L : i < 1 ? u * hit : hit + swing(u - i) * L; this.rest = n && n !== 1 && P > .4 ? L - this.at : 0; } else if (this.rest > 0) { this.rest -= dt; this.at += dt; }
		if (this.job?.[1] && this.job[0] === m) F.scrub(id, this.at, { fade: 0 }); else if (F.cur?.k !== id) F.play(id, { fade: 0 });
	}
	drive(dt, o) { // the eye of the clips is the driver's head at rest, bolted to the car; the real camera leans away from it
		const F = this.fp, v = this.v, c = o.car, a = -c.steer * 7, hold = 1.05 * Math.tanh(a / 1.05), T = c.tip, piv = T ? .62 : .42, truck = c.model === 4; this.ads = 0; this.helm = hold; c.held = v.handsOn = (o.into ?? 1) >= .6; F.scrub('free_steer', 1 + clamp(hold / 1.2566, -1, 1) * .995, { fade: 0 });
		F.sway.p.set(0, 0, 0); F.sway.q.identity(); F.update(dt, { aim: 0 }); F.n.item_wheel.rotateZ(-(a - hold)); this.q.set(-.36, (truck ? 1.82 : 1.30) - piv, truck ? -.30 : .12); this.w.makeRotationFromEuler(this.e.set(c.pitch, c.yaw, -c.roll - T)); this.m.set(c.x, (T ? c.lift : c.heave + piv) + c.dome, -c.y); this.q.applyMatrix4(this.w).add(this.m); this.w.setPosition(this.q);
		v.cam.updateMatrix(); this.root.matrixAutoUpdate = false; this.root.matrix.copy(v.cam.matrix).invert().multiply(this.w); this.root.matrixWorldNeedsUpdate = true; if (abs(v.handCam.fov - v.cam.fov) > .01) { v.handCam.fov = v.cam.fov; v.handCam.updateProjectionMatrix(); } this.shot = false;
	}
	settle(dt, s, o) { // slow states of the body
		const S = this.s, M = opt.motion ? .35 : 1, L = (k, to, r) => this[k] = lerp(this[k], to, ease(r, dt)), cap = .06, Q = this.v.cam.quaternion, room = G[max(0, this.i)].low;
		L('near', clamp((room - (o.ahead ?? 9)) / .45, 0, 1), (o.ahead ?? 9) < room ? 16 : 9); L('low', s.stun > 0 || s.busyKind > 2 && this.mode === 'gun' ? 1 : 0, 12); L('crouch', s.crouched ? 1 : 0, 11); L('bag', s.bagKind > 0 ? 1 : 0, 7); this.ping = max(0, this.ping - dt); L('brace', s.wait || this.ping ? 1 : 0, s.wait || this.ping ? 26 : 8); if (s.wait && !this.waited) { S.kp.hit(.5 * M); S.kz.hit(.35 * M); } this.waited = !!s.wait; L('amp', s.climb > 0 || s.slide > 0 || s.air ? 0 : clamp(s.speed / 3.3, 0, 1.5), 9); this.step = B_(s, this, dt);
		S.lx.hit(clamp((o.lookX || 0) * 1.5, -cap, cap) * 9 * M); S.ly.hit(clamp((o.lookY || 0) * 1.5, -cap, cap) * 9 * M); for (const k in S) S[k].step(dt); this.kick = S.kp.x;
		this.q.set(1, 0, 0).applyQuaternion(Q); const rx = this.q.x, rz = this.q.z, n = Math.hypot(rx, rz) || 1, vx = ((s.velX || 0) * rx - (s.velY || 0) * rz) / n, vf = ((s.velX || 0) * rz + (s.velY || 0) * rx) / n; this.vx = clamp(vx, -7, 7); this.vf = clamp(vf, -7, 7); L('wx', this.vx, 10); L('wf', this.vf, 10);
		const e = 'eyeH' in s ? s.eyeH + s.floor : null; if (e !== null) { const u = this.eye === null || dt <= 0 ? 0 : clamp((e - this.eye) / dt, -4, 4); this.eye = e; L('ve', abs(u) > 3.9 && !s.air && !(s.climb > 0) ? 0 : u, 16); }
	}
	pose(s, M, B) { // everything the body adds; each part fades out toward the sights
		const S = this.s, A = smooth(this.ads), f = 1 - A, g = G[max(0, this.i)], W = g.weight, w = this.amp * B * (this.fp.cur?.k === 'sprint' ? .35 : 1) * (1 - A * .93) * (1 + this.bag * .25), b = this.step * 2 * PI, lag = f * .94 + .06, near = this.near * f, low = this.low, R = 1 - smooth(this.gate), lean = (s.lean || 0) * f, brace = this.brace * f, slide = bump(s.slide || 0, .2, .7) * f * (1 - brace), breathe = sin(this.t * 1.7) * .0014 * M * f, down = s.down > 0 ? 1 : 0, dx = clamp((this.wx - this.vx) * .0075, -.028, .028) * M * f * W, dz = clamp((this.vf - this.wf) * .006, -.022, .022) * M * f * W;
		const c = b - .55, x = -sin(c) * .0075 * w + S.lx.x * .16 * lag + dx + near * .03 - lean * .03, y = -(.5 + .5 * cos(2 * c)) * .0095 * w + .004 * w + breathe - S.ly.x * .13 * lag + S.drop.x * .022 * f - clamp(this.ve * .0075, -.026, .026) * M * f - near * .050 - low * .24 - R * .26 + this.crouch * .006 * f - this.bag * .006 * f + slide * .012 + brace * .014, z = S.kz.x * .5 + dz + near * .06 + this.crouch * .012 * f + R * .05;
		const rx = S.kp.x * .34 * (1 - A * .6) + S.drop.x * .05 * f + near * .80 - low * .7 - R * .75 - S.ly.x * .5 * f + cos(2 * c) * .006 * w + clamp(this.ve, -3, 3) * .010 * M * f + slide * .06 - down * .02 * f, ry = S.lx.x * .55 * f + S.kx.x * .5 * f - near * .10 - sin(c) * .009 * w, rz = S.kr.x * .5 * (1 - A * .7) - S.lx.x * .9 * f - this.wx * .0085 * M * f + this.crouch * .055 * f - lean * .30 + slide * .20 - near * .06 - sin(c) * .010 * w;
		const u = this.rel && this.i === 0 ? 1 - s.reloadLeft / max(.1, s.reloadTime) : 0, tip = smooth(clamp((u - .06) / .10, 0, 1)) * (1 - smooth(clamp((u - .30) / .09, 0, 1))); // the revolver: the arm that empties it stays under the crosshair
		const P = this.fp.sway; P.eye = A; P.p.set(x + tip * .04, y - tip * .125, z); P.q.setFromEuler(this.e.set(rx, ry, rz)); if (this.mode !== 'gun') { const up = this.job?.[0] === this.mode ? this.job[2] : this.mode === 'use' ? .035 : 0; P.p.set(x * .5, S.drop.x * .02 - R * .30 + up + this.door * .05 + this.brace * .022, -this.door * .13 + S.kz.x * .5); P.q.setFromEuler(this.e.set(-R * .3 + S.kp.x * .34, 0, 0)); P.eye = 0; }
	}
	at_(k, z, out) { const F = this.fp; if (!F || this.mode !== 'gun' || !F.g || !this.meta.guns[F.g][k]) return null; const c = this.v.cam, h = this.v.handCam; F.world(k, this.q).project(h); out.set(this.q.x, this.q.y, .5).unproject(c).sub(c.position).normalize().multiplyScalar(z).add(c.position); return out; } // where a point on the gun appears in the world
	muzzle(out) { return this.at_('muzzle', this.i === 0 ? .62 : .85, out); } eject(out) { return this.i === 0 ? null : this.at_('eject', .5, out); }
	get scoped() { return this.mode === 'gun' && !!G[this.i]?.scope && this.ads > .93; } get fov() { return G[this.i]?.fov || 62; }
}
const B_ = (s, h, dt = 0) => 'stride' in s ? s.stride % 1 : h.step = (h.step + dt * clamp(s.speed, 0, 6) * .42) % 1; // place in the double step, the same that moves the camera
