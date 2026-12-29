// Where your eyes are. On foot, at the safe dial and in the waiting car only Rig sets the view camera; while driving it calls the car's own camera and mixes the way there and back.
// The middle of the picture is always the line the rules shoot along: bob, sway, shake and hits move the eye by centimetres and tilt it, they never turn it.
import { THREE, U, at, lights } from './gfx.js';
import { opt, clamp, lerp, ease, smooth, wrap, rand, Spring } from './core.js';
const V3 = THREE.Vector3, UP = new V3(0, 1, 0), NEAR = .05, SKIN = .01, SEAT = [-.08, .36, 1.28], WINDOW = [-.02, .84, 1.37], HATCH = [.27, .86, 1.715]; // seat and window in the car: forward, left, up from the road. HATCH: the window of the truck, which sits higher and further forward
const bell = (t, a, b) => smooth(t / a) * (1 - smooth((t - b) / (1 - b))), CARH = [1.73, 1.73, 1.87, 2.02, 2.52, 1.73];

// ---- the guard: a ball around the eye that touches nothing ----
const best = { d: 0, x: 0, y: 0, z: 0 }; // signed distance to the nearest surface, and the way out
function nearBox(b, p) { // a box that only turns about the vertical: { x, z, c, s, hx, hy, y0, y1, push }. push: come out of it when inside
	const X = p.x - b.x, Y = b.z - p.z, a = X * b.c + Y * b.s, o = Y * b.c - X * b.s, ca = clamp(a, -b.hx, b.hx), co = clamp(o, -b.hy, b.hy), cy = clamp(p.y, b.y0, b.y1); let da = a - ca, dc = o - co, dy = p.y - cy, d = Math.hypot(da, dc, dy);
	if (d < 1e-6) { if (!b.push) return; const ia = b.hx - Math.abs(a), io = b.hy - Math.abs(o), iy = b.y1 - p.y; if (iy < .25 && iy < ia && iy < io) { d = -iy; da = dc = 0; dy = 1; } else if (ia < io) { d = -ia; da = Math.sign(a) || 1; dc = dy = 0; } else { d = -io; dc = Math.sign(o) || 1; da = dy = 0; } } else { da /= d; dc /= d; dy /= d; }
	if (d < best.d) { best.d = d; best.x = da * b.c - dc * b.s; best.z = -(da * b.s + dc * b.c); best.y = dy; }
}
function nearSet(s, p, home) { // the triangles of one Rays grid
	const { T, N, lo, cell, start, ids, seen } = s, r = Math.max(best.d, 0), c = [0, 0, 0, 0, 0, 0], q = [p.x, p.y, p.z]; for (let a = 0; a < 3; a++) { c[a] = Math.max(0, Math.floor((q[a] - r - lo[a]) / cell)); c[a + 3] = Math.min(N[a] - 1, Math.floor((q[a] + r - lo[a]) / cell)); if (c[a] > c[a + 3]) return; }
	const pass = ++s.pass; for (let z = c[2]; z <= c[5]; z++) for (let y = c[1]; y <= c[4]; y++) for (let x = c[0]; x <= c[3]; x++) { const k = x + N[0] * (y + N[1] * z); for (let e = start[k]; e < start[k + 1]; e++) {
		const i = ids[e]; if (seen[i] === pass) continue; seen[i] = pass; const b = i * 9, ax = T[b], ay = T[b + 1], az = T[b + 2], ux = T[b + 3] - ax, uy = T[b + 4] - ay, uz = T[b + 5] - az, vx = T[b + 6] - ax, vy = T[b + 7] - ay, vz = T[b + 8] - az, px = p.x - ax, py = p.y - ay, pz = p.z - az;
		let nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx; const nn = nx * nx + ny * ny + nz * nz; if (nn < 1e-16) continue; const h = nx * px + ny * py + nz * pz; if (h * h > best.d * best.d * nn) continue; // the plane alone is further away
		const d1 = ux * px + uy * py + uz * pz, d2 = vx * px + vy * py + vz * pz, uu = ux * ux + uy * uy + uz * uz, uv = ux * vx + uy * vy + uz * vz, vv = vx * vx + vy * vy + vz * vz; let f = (vv * d1 - uv * d2) / nn, g = (uu * d2 - uv * d1) / nn;
		if (f < 0 || g < 0 || f + g > 1) { let m = 1e9, F = 0, G = 0; const t = (a, l) => { const dx = px - ux * a - vx * l, dy = py - uy * a - vy * l, dz = pz - uz * a - vz * l, w = dx * dx + dy * dy + dz * dz; if (w < m) { m = w; F = a; G = l; } }; t(clamp(d1 / uu, 0, 1), 0); t(0, clamp(d2 / vv, 0, 1)); const w = clamp((vv - uv + d1 - d2) / Math.max(uu - 2 * uv + vv, 1e-12), 0, 1); t(w, 1 - w); f = F; g = G; }
		const dx = px - ux * f - vx * g, dy = py - uy * f - vy * g, dz = pz - uz * f - vz * g, d = Math.hypot(dx, dy, dz); if (d >= best.d) continue; best.d = d; if (d > 1e-5) { best.x = dx / d; best.y = dy / d; best.z = dz / d; } else { const l = 1 / Math.sqrt(nn) * (nx * (home.x - p.x) + ny * (home.y - p.y) + nz * (home.z - p.z) < 0 ? -1 : 1); best.x = nx * l; best.y = ny * l; best.z = nz * l; }
	} }
}
export function gap(p, r, rays, boxes, home = p) { // how far the nearest surface is, at most r; best holds the way out
	best.d = r; if (rays) { for (const s of rays.sets) nearSet(s, p, home); if (rays.solid) for (const b of rays.solid) if (Math.abs(b.x - p.x) + Math.abs(b.z - p.z) < b.hx + b.hy + 1) nearBox(b, p); rays.city?.gap(p, home, best, nearSet); } if (boxes) for (const b of boxes) nearBox(b, p); return best.d;
}
const step = new V3(), home = new V3();
export function walk(p, to, r, rays, boxes) { // moves the ball from p to `to` in small steps; it slides along what it touches. Returns the free distance at the end
	const n = Math.max(1, Math.ceil(p.distanceTo(to) / .05)); step.copy(to).sub(p).divideScalar(n); let d = r; for (let i = 0; i < n; i++) { home.copy(p); p.add(step); for (let k = 0; k < 8; k++) { d = gap(p, r, rays, boxes, home); if (d >= r - 1e-4) break; const m = Math.min(r - d, 1.2) + 1e-4; p.x += best.x * m; p.y += best.y * m; p.z += best.z * m; } } return d;
}

// ---- a car seen from its own seat: the same model without its panes, and rain running down where they were ----
class Cabin {
	constructor(view) { this.v = view; this.made = {}; this.at = { value: new THREE.Vector4() }; this.now = null; }
	make(dist, name) {
		const k = dist.names?.indexOf(name) ?? -1; if (k < 0 || !dist.sets?.[k]) return null; const S = dist.sets[k], L = S.lods[0], A = L.share[1], I = L.ix.array, pal = dist.meta.pal, glass = pal.map(c => c[3] < .08 && c[4] < .1 && !c[5] && c[0] < .02 && c[2] > c[0] * 1.4), body = [], panes = []; for (let i = 0; i < I.length; i += 3) (glass[A.getX(I[i])] ? panes : body).push(I[i], I[i + 1], I[i + 2]);
		const buf = new THREE.InstancedInterleavedBuffer(new Float32Array([0, 0, 0, 0, 1, 1, .5, 0]), 8), geo = ix => { const g = new THREE.InstancedBufferGeometry(); ['position', 'ma', 'nw', 'st'].forEach((n, i) => g.setAttribute(n, L.share[i])); g.setAttribute('ia', new THREE.InterleavedBufferAttribute(buf, 4, 0)); g.setAttribute('ib', new THREE.InterleavedBufferAttribute(buf, 4, 4)); g.setIndex(ix); g.instanceCount = 1; return g; }, o = new THREE.Group(), add = (g, m, n) => { const q = new THREE.Mesh(g, m); q.frustumCulled = false; q.matrixAutoUpdate = false; q.renderOrder = n; o.add(q); return q; };
		add(geo(body), S.M[0], 0); add(geo(panes), new THREE.ShaderMaterial({ transparent: true, depthWrite: false, side: THREE.DoubleSide, blending: THREE.AdditiveBlending, uniforms: { uTime: U.uTime, uRain: U.uRain, uTown: U.uTown, uSize: { value: S.m.s }, k: this.at },
			vertexShader: 'uniform float uSize; uniform vec4 k; varying vec2 g; varying float e; void main(){vec3 p=position*uSize;float c=cos(k.w),s=sin(k.w);vec3 w=vec3(p.x*c-p.y*s+k.x,p.z+k.z,-(p.x*s+p.y*c+k.y));g=vec2(p.y+p.x*.9,p.z);e=length(cameraPosition-w);gl_Position=projectionMatrix*viewMatrix*vec4(w,1.);}',
			fragmentShader: 'uniform float uTime,uRain; uniform vec3 uTown; varying vec2 g; varying float e; float h(vec2 p){p=fract(p*vec2(123.34,456.21));p+=dot(p,p+45.32);return fract(p.x*p.y);} void main(){float a=0.;vec2 q=g*vec2(58.,58.),i=floor(q);float r=h(i),l=fract(uTime*(.05+.1*r)+r*9.);vec2 d=fract(q)-.3-.4*vec2(h(i+7.),h(i+3.));a+=step(.62,r)*smoothstep(.24,.05,length(d))*(1.-l)*(.35+.65*smoothstep(.0,.2,d.y+.1));float x=g.x*26.,c=floor(x),n=h(vec2(c,4.)),y=fract(g.y*1.3+uTime*(.10+.22*n)+n*5.);a+=step(.55,n)*smoothstep(.16,.02,abs(fract(x)-.5+.12*sin(g.y*40.+n*20.)))*smoothstep(.0,.03,y)*smoothstep(.22,.03,y)*.5;gl_FragColor=vec4((vec3(.050,.036,.022)*uTown.x+vec3(.012,.015,.022))*a*uRain+vec3(.0012,.0015,.0020),1.);}' }), 7);
		this.v.scene.add(o); return { o, buf };
	}
	show(dist, name, x, y, h, turn) { const m = this.made[name] ??= this.make(dist, name); if (this.now && this.now !== m) this.now.o.visible = false; this.now = m; if (!m) return false; m.o.visible = true; m.buf.array.set([x, y, h, turn]); m.buf.needsUpdate = true; this.at.value.set(x, y, h, turn); return true; }
	hide() { if (this.now) this.now.o.visible = false; this.now = null; }
}

// ---- the rig ----
export class Rig {
	constructor(view) {
		this.v = view; this.c = view.cam; this.cabin = new Cabin(view); this.p = new V3(); this.q = new THREE.Quaternion(); this.f = 78; this.goal = new V3(); this.base = new V3(); this.a = new V3(); this.w = new V3(); this.e = new THREE.Euler(0, 0, 0, 'YXZ'); this.tq = new THREE.Quaternion(); this.from = { p: new V3(), q: new THREE.Quaternion(), f: 78 }; this.slip = new V3(); this.wide = new Float32Array(8).fill(1.6); this.boxes = [];
		this.kx = new Spring(230, 22); this.ky = new Spring(130, 16); this.kz = new Spring(260, 24); this.kr = new Spring(190, 18); this.reset();
	}
	reset() { for (const k of [this.kx, this.ky, this.kz, this.kr]) k.x = k.v = 0; Object.assign(this, { mode: '', k: 1, T: 0, soft: 0, floor: null, amp: 0, phase: 0, foot: -1, roll: 0, add: 0, tight: 0, turn: 0, trauma: 0, pullP: 0, pullY: 0, kickP: 0, kickY: 0, ahead: 9, stepped: false, landed: 0, dark: 0, door: false, inside: false, x: null, y: null, train: 0, was: 0 }); this.slip.set(0, 0, 0); this.cabin.hide(); this.c.up.copy(UP); }
	// things that happen to the head
	shake(a) { this.trauma = Math.min(1, Math.sqrt(this.trauma * this.trauma + a * 9)); }
	shot(gun) { const k = [.30, .52, .10, .46][gun] || .2; this.kz.v = Math.min(this.kz.v + k, 1.1); this.kr.hit(rand(-1, 1) * k * .22); }
	hit(fx, fy, v, yaw) { const a = Math.atan2(-(fx - this.x), fy - this.y) - yaw, k = clamp(v / 26, .35, 1.2); this.kx.v = clamp(this.kx.v + Math.sin(a) * k * .8, -1.2, 1.2); this.kz.v = clamp(this.kz.v + Math.cos(a) * k * .7, -1.2, 1.2); this.kr.v = clamp(this.kr.v - (Math.sin(a) || .3) * k * .85, -1.2, 1.2); this.ky.v = clamp(this.ky.v - k * .35, -1.5, 1.5); } // from the left (a > 0) it pushes to the right
	land(fell) { this.ky.v = clamp(this.ky.v - Math.sqrt(34 * fell) * .48, -4.4, 1.5); }
	// The gun climbs, the hand pulls against it. What the hand has already taken back must not be taken back a second time when the gun settles.
	pulled(dy, dp) { if (dp * this.kickP < 0) this.pullP = clamp(this.pullP + dp, -Math.abs(this.kickP), Math.abs(this.kickP)); if (dy * this.kickY < 0) this.pullY = clamp(this.pullY + dy, -Math.abs(this.kickY), Math.abs(this.kickY)); }
	settle(s, dt) { // returns what to add to pitch and yaw this frame
		const one = (was, now, pull) => { const fell = Math.abs(now) < Math.abs(was) ? was - now : 0; if (!pull || pull * was >= 0) return [0, 0]; const back = Math.sign(fell) * Math.min(Math.abs(fell), Math.abs(pull)); return [back, Math.abs(now) < 1e-4 ? 0 : pull + back]; }; const [p, a] = one(this.kickP, s.kickP, this.pullP), [y, b] = one(this.kickY, s.kickY, this.pullY); this.pullP = a; this.pullY = b; this.kickP = s.kickP; this.kickY = s.kickY; return [y, p];
	}
	go(mode, T) { if (mode === this.mode) return false; if (this.mode && T) { this.from.p.copy(this.p); this.from.q.copy(this.q); this.from.f = this.f; this.k = 0; this.T = T; } else this.k = 1; this.was = this.mode; this.mode = mode; this.door = false; return true; }
	// s: the numbers of nj_state. o: { yaw, pitch, side (keys left and right), ads 0..1, aimFov, scoped, boxes, dial, seat: { x, y, yaw, h, name, dist }, entering 0..1 }
	update(dt, s, rays, o) {
		this.stepped = false; this.landed = 0; this.dark = 0; this.rays = rays; this.boxes = o.boxes || []; const M = opt.motion ? 0 : 1, X = s.x, Y = s.y; let cut = false; if (this.x !== null) { const dx = X - this.x, dy = Y - this.y, d = Math.hypot(dx, dy); if (d > 1.2 && !s.climb) cut = this.mode === 'foot' && !o.seat; else if (d > Math.max(s.speed, 1.5) * dt * 1.6 + .03 && this.mode === 'foot' && !s.climb) { const k = 1 - Math.max(s.speed, 1.5) * dt / d; this.slip.x -= dx * k; this.slip.z += dy * k; } } this.x = X; this.y = Y; if (cut) { this.slip.set(0, 0, 0); this.floor = null; this.soft = 0; this.k = 1; this.mode = ''; }
		this.shakes(dt, M); if (o.seat) return this.sit(dt, s, o, M); if (o.dial) return this.dial(dt); return this.walkOn(dt, s, o, M);
	}
	shakes(dt, M) { const q = M * opt.shake, t = U.uTime.value; this.trauma = Math.max(0, this.trauma - dt * 1.5); const n = this.trauma * this.trauma * q; this.sx = this.kx.step(dt) * q + n * .035 * Math.sin(t * 47 + 1); this.sy = this.ky.step(dt) * M + n * .035 * Math.sin(t * 59); this.sz = this.kz.step(dt) * q; this.sr = this.kr.step(dt) * q + n * .030 * Math.sin(t * 41 + 2); if (this.train > 0) { this.train -= dt; const k = Math.min(1, this.train) * q; this.sy += Math.sin(t * 61) * .0035 * k; this.sr += Math.sin(t * 37) * .0012 * k; } }
	walkOn(dt, s, o, M) {
		const blind = this.mode === 'drive' && this.inside; if (this.go('foot', this.mode === 'seat' ? .75 : blind ? 0 : this.mode === 'drive' ? .6 : .32)) { this.door = this.was === 'seat'; this.dark = blind ? 1 : 0; if (this.door) this.sideIn = this.sideOf(s.x, s.y); } this.cabinTill(); const c = this.c, up = s.floor, down = s.down > 0, slide = s.slide > 0 ? s.slide : 0, climb = s.climb > 0 ? s.climb : 0, ads = smooth(o.ads || 0), run = s.sprinting && s.speed > 3.6 ? 1 : 0;
		// height: the rules bend the knees and swing the legs over things; here only a step of the floor is softened
		if (this.floor === null) this.floor = up; const jump = up - this.floor, own = Math.max(s.speed, .5) * dt * .25; if (Math.abs(jump) > own && !climb && !s.air) this.soft -= Math.sign(jump) * (Math.abs(jump) - own); this.soft *= 1 - ease(9.5, dt); this.floor = up; if (jump < -.09 && s.speed > 1 && !climb && !s.air) this.landed = .6; const h = up + this.soft + s.eyeH;
		// steps: lowest when a foot comes down. Distance drives it, so feet and eye agree at any speed
		const calm = 1 - .5 * this.tight, A = clamp(s.speed / 3.3, 0, 1.55) * (opt.bob ? M : 0) * (1 - .92 * ads) * calm * (slide || climb || down || s.air ? 0 : 1) * (s.crouched ? .8 : 1); this.amp = lerp(this.amp, A, ease(A > this.amp ? 9 : 7, dt)); this.phase = s.stride * 2; const n = Math.floor(this.phase) % 2; if (n !== this.foot) { this.foot = n; if (s.speed > .4 && !slide && !climb && !s.air) this.stepped = true; }
		const b = this.phase * Math.PI, bx = Math.sin(b) * .015 * this.amp, by = -(.5 + .5 * Math.cos(2 * b)) * .030 * this.amp, t = U.uTime.value, idle = Math.sin(t * 1.55) * .0022 * (opt.bob ? M : 0) * (1 - .8 * ads) + (s.breath ? Math.sin(t * 5.4) * .006 * (opt.bob ? M : 0) * (1 - .7 * ads) : 0);
		const reach = (o.entering || 0) > 0 ? smooth(o.entering) : 0;
		const cy = Math.cos(o.yaw), sy = Math.sin(o.yaw), side = s.lean + bx + this.sx, back = this.sz; this.slip.multiplyScalar(1 - ease(11, dt));
		const roll = (down ? .40 : 0) - (o.side || 0) * .011 * M * calm * (s.speed > 1 ? 1 : 0) * (1 - ads) - s.lean * .16 * (M ? 1 : .3) + (slide ? .045 * bell(slide, .2, .7) * M : 0) + (climb ? .06 * bell(climb, .4, .6) * M : 0); this.roll = lerp(this.roll, roll, ease(down ? 6 : 9, dt));
		// the guard walks from where the rules have your head to where the picture wants it
		this.wideFov(dt, s, o, M, run, slide, ads); const r = this.corner(this.fw) * NEAR + SKIN + (down ? .10 : 0); const p = this.base.set(s.x, h, -s.y); this.goal.set(p.x + side * cy + back * sy + this.slip.x, Math.max(h + by + idle + this.sy - reach * .16, up + .2), p.z - side * sy + back * cy + this.slip.z); this.a.copy(p); walk(this.a, this.a, r, this.rays, this.boxes); const free = walk(this.a, this.goal, r, this.rays, this.boxes);
		this.e.set(clamp(o.pitch + s.kickP, -1.5, 1.5), o.yaw + s.kickY, this.roll + this.sr + Math.sin(b) * .0035 * this.amp * run, 'YXZ'); this.tq.setFromEuler(this.e); this.free = free; this.put(dt, this.a, this.tq, this.fw, free); this.look(dt, s, o);
	}
	wideFov(dt, s, o, M, run, slide, ads) { const base = opt.fov, add = M * (run * 5 * (1 - .6 * this.tight) + (slide ? 7 * bell(slide, .12, .55) : 0)); this.add = lerp(this.add, add, ease(add > this.add ? 8 : 6, dt)); this.scope = lerp(this.scope || 0, o.scoped ? 1 : 0, ease(38, dt)); if (this.scope < .002) this.scope = 0; this.fw = lerp(lerp(base + this.add, Math.min(base, o.aimFov || 60), ads), 17, this.scope); }
	corner(f) { const t = Math.tan(f * .008727), a = this.c.aspect; return Math.sqrt(1 + t * t * (1 + a * a)); } // how much further than its middle the corner of the near plane is
	dial(dt) { this.go('dial', .38); this.cabinTill(); this.floor = null; this.put(dt, at(-3.10, 9.53, 1.075 + this.sy), this.tq.setFromEuler(this.e.set(-.17, .11, this.sr, 'YXZ')), 46, 1); this.x = null; this.mode = 'dial'; }
	sit(dt, s, o, M) { // the front seat of the car that waits
		const q = o.seat, first = this.go('seat', .75), f = V(q.yaw), t = U.uTime.value, h = q.h ?? -.13; this.seat = q; if (first) this.door = true; if (first || !this.sideIn) this.sideIn = this.sideOf(this.from.p.x, -this.from.p.z); this.cabin.show(q.dist, q.name, q.x, q.y, h, q.yaw + Math.PI / 2); this.floor = null;
		const [a, b, z] = SEAT, neck = .05; this.goal.set(q.x + f.x * a - f.y * b - Math.sin(o.yaw) * neck, h + z + Math.sin(t * 23) * .0006 * M + this.sy, -(q.y + f.y * a + f.x * b + Math.cos(o.yaw) * neck)); this.tq.setFromEuler(this.e.set(clamp(o.pitch + s.kickP, -.9, .7), o.yaw + s.kickY, this.sr, 'YXZ')); this.fw = Math.min(opt.fov, 70); U.uCar?.value.set(q.x, q.y, q.yaw, 1); lights.offer(this.w.set(q.x + f.x * .12 + f.y * .12, h + 1.3, -(q.y + f.y * .12 - f.x * .12)), [1, .66, .36], .13, 1.4, 0); this.put(dt, this.goal, this.tq, this.fw, .13); this.ahead = 9;
	}
	sideOf(x, y) { const q = this.seat, f = V(q.yaw); return (y - q.y) * f.x - (x - q.x) * f.y >= 0 ? 1 : -1; }
	cabinTill() { if (this.cabin.now && (this.mode !== 'foot' || this.k > .97)) this.cabin.hide(); }
	drive(dt, set, seat) { // set(): the car's own camera puts itself into view.cam. seat: { x, y, yaw, model } of the car
		this.dark = 0; const was = this.mode, first = this.go('drive', was === 'foot' ? opt.seat ? .75 : .6 : was === 'seat' && opt.seat ? .3 : 0); this.seat = seat; if (first) { this.inside = opt.seat; this.door = was === 'foot' && opt.seat; if (this.door) this.sideIn = this.sideOf(this.from.p.x, -this.from.p.z); else if (was === 'seat' && !opt.seat) this.dark = 1; } else this.inside = opt.seat; this.cabinTill(); this.shakes(dt, opt.motion ? 0 : 1); set(); const c = this.c; this.a.copy(c.position); this.tq.copy(c.quaternion); this.floor = null; this.soft = 0; this.x = null; this.ahead = 9; this.amp = 0; this.put(dt, this.a, this.tq, c.fov, 1); this.mode = 'drive';
	}
	put(dt, p, q, f, free) { // the last step for everybody: mix with where we came from, then set the camera
		const c = this.c, F = this.from; if (this.k < 1) { this.k = Math.min(1, this.k + dt / this.T); const k = smooth(this.k);
			if (this.door && this.seat) { const Q = this.seat, u = V(Q.yaw), [a, b, z] = Q.model === 4 ? HATCH : WINDOW, l = b * this.sideIn, W = this.w.set(Q.x + u.x * a - u.y * l, (Q.h ?? -.13) + z, -(Q.y + u.y * a + u.x * l)); W.multiplyScalar(2).addScaledVector(F.p, -.5).addScaledVector(p, -.5); this.p.copy(F.p).multiplyScalar((1 - k) * (1 - k)).addScaledVector(W, 2 * k * (1 - k)).addScaledVector(p, k * k); free = .1; } // in and out through the open window
			else { this.w.copy(F.p).lerp(p, k); if (this.mode === 'dial') this.p.copy(this.w); else free = walk(this.p, this.w, .12, this.rays, this.boxes); if (this.k >= 1) this.p.copy(p); }
			this.q.copy(F.q).slerp(q, k); this.f = lerp(F.f, f, k);
		} else { this.p.copy(p); this.q.copy(q); this.f = f; }
		c.position.copy(this.p); c.quaternion.copy(this.q); const near = clamp((free - SKIN * .6) / this.corner(this.f), .01, NEAR); if (Math.abs(this.f - c.fov) > .01 || Math.abs(near - c.near) > .002) { c.fov = this.f; c.near = near; c.updateProjectionMatrix(); }
	}
	look(dt) { // the wall in front (for the gun), and one more look around for how narrow it is here
		const f = this.w.set(0, 0, -1).applyQuaternion(this.q), h = this.rays ? this.rays.sight(this.p, f, 1.4) : 9; let a = h < 1.4 ? h : 9; for (const b of this.boxes) a = Math.min(a, hitBox(b, this.p, f, a)); this.ahead = a; const i = this.turn = (this.turn + 1) % 8, g = i * .7854; this.a.set(this.p.x, Math.max(this.p.y - .35, .3), this.p.z); f.set(Math.sin(g), 0, Math.cos(g)); this.wide[i] = this.rays ? this.rays.sight(this.a, f, 1.6) : 1.6; let m = 0; for (const x of this.wide) m += x; this.tight = lerp(this.tight, 1 - smooth((m / 8 - .55) / .75), ease(3, dt));
	}
}
const dir = { x: 0, y: 0 }, V = yaw => { dir.x = -Math.sin(yaw); dir.y = Math.cos(yaw); return dir; };
function hitBox(b, o, d, max) { const X = o.x - b.x, Y = b.z - o.z, p = [X * b.c + Y * b.s, Y * b.c - X * b.s, o.y], v = [d.x * b.c - d.z * b.s, -d.x * b.s - d.z * b.c, d.y], l = [-b.hx, -b.hy, b.y0], h = [b.hx, b.hy, b.y1]; let t0 = 0, t1 = max; for (let a = 0; a < 3; a++) { if (Math.abs(v[a]) < 1e-9) { if (p[a] < l[a] || p[a] > h[a]) return max; continue; } const q = (l[a] - p[a]) / v[a], r = (h[a] - p[a]) / v[a]; t0 = Math.max(t0, Math.min(q, r)); t1 = Math.min(t1, Math.max(q, r)); } return t0 <= t1 ? t0 : max; }
// Boxes for things that move: a car is a low long box and a cabin on top; a door leaf is its own box where it stands now.
export function carBoxes(list, x, y, yaw, model, h = -.13) { const a = yaw + Math.PI / 2, c = Math.cos(a), s = Math.sin(a), L = model === 4, top = h + CARH[model] || 1.6, add = (f, hx, hy, y0, y1) => list.push({ x: x + c * f, z: -(y + s * f), c, s, hx, hy, y0, y1, push: true }); add(0, L ? 3.02 : 2.7, L ? 1.08 : .97, 0, h + (L ? 1.45 : 1.12)); add(L ? -1.05 : -.52, L ? 2.1 : 1.5, L ? 1.04 : .74, 0, top); }
const box = new THREE.Box3(), mid = new V3();
export function doorBoxes(list, movers, x, y) { // every leaf within reach
	for (const id in movers) { const m = movers[id], v = m.m.move; if (!v || v.type !== 'hinge' || v.axis !== 'Z' || !m.o.visible) continue; if (!m.leaf) { m.o.updateMatrixWorld(true); const inv = m.hinge.matrixWorld.clone().invert(), q = new THREE.Matrix4(); box.makeEmpty(); m.inner.traverse(o => { if (o.isMesh) { o.geometry.computeBoundingBox(); const b = o.geometry.boundingBox.clone().applyMatrix4(q.multiplyMatrices(inv, o.matrixWorld)); box.union(b); } }); m.leaf = { c: box.getCenter(new V3()), hx: (box.max.x - box.min.x) / 2, hy: (box.max.z - box.min.z) / 2, h: (box.max.y - box.min.y) / 2 }; }
		m.hinge.updateWorldMatrix(true, false); const e = m.hinge.matrixWorld.elements, L = m.leaf; mid.copy(L.c).applyMatrix4(m.hinge.matrixWorld); if (Math.hypot(mid.x - x, -mid.z - y) > 1.6) continue; list.push({ x: mid.x, z: mid.z, c: e[0], s: -e[2], hx: L.hx, hy: L.hy, y0: mid.y - L.h, y1: mid.y + L.h, push: true }); }
}
