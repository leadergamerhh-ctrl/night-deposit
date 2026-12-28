// Cars: bodies that lean, wheels that turn, lamps that light the rain, and the camera behind yours.
import { THREE, U, at, lights } from './gfx.js';
import { opt, clamp, lerp, ease, rand } from './core.js';
const V3 = THREE.Vector3, WHITE = [1, .86, .62], F = 'id kind model x y yaw speed steer turn roll pitch heave slip slide gas gear rpm hit hitX hitY brake flags health ground bags by'.split(' '), I = Object.fromEntries(F.map((k, i) => [k, i]));
export { I as CARS };
export class Cars {
	constructor(view, fx) { this.v = view; this.fx = fx; this.all = new Map(); this.stamp = 0; this.p = new V3(); this.d = new V3(); this.look = new V3(); this.eye = new V3(); this.make = null; this.shake = 0; this.near = []; this.set = false; }
	one(id, model) { let c = this.all.get(id); if (c && c.model !== model) { c.o.parent?.remove(c.o); c = null; } if (!c) { const o = this.make(model); if (!o) return null; o.rotation.order = 'YXZ'; this.v.scene.add(o); c = { o, model, wheels: o.userData.wheels || [], stamp: 0, smoke: 0, skid: 0, x: 0, y: 0, speed: 0, yaw: 0, flags: 0, rev: 0, slip: 0, id }; this.all.set(id, c); } return c; }
	handle(id, model) { let c = this.all.get(id); if (c && c.model !== model) { c.h.remove(); c = null; } if (!c) { const h = this.dist.cars.add(['SM_Sedan', 'SM_Sedan_Maroon', 'SM_Taxi', 'SM_PoliceCar', 'SM_DeliveryTruck'][model] || 'SM_Sedan', { seed: (id * .618) % 1 }); if (!h) return null; c = { h, model, stamp: 0, smoke: 0, skid: 0, x: 0, y: 0, speed: 0, yaw: 0, flags: 0, rev: 0, slip: 0, id }; this.all.set(id, c); } return c; }
	update(dt, R, eye, hooks = {}) {
		this.stamp++; this.near.length = 0; const t = U.uTime.value; let shown = 0;
		R.cars((H, p) => {
			const x = H[p + I.x], y = H[p + I.y], dx = x - eye.x, dy = -y - eye.z, dd = dx * dx + dy * dy, id = H[p], own = H[p + I.flags] & 16; if (dd > 130 * 130) return; const by = H[p + I.by]; if (hooks.parked && by === 0 && hooks.parked(id, x, y, H[p + I.yaw])) return; // standing cars are drawn by the district
			const c = this.dist ? this.handle(id, H[p + I.model]) : this.one(id, H[p + I.model]); if (!c) return; c.stamp = this.stamp; shown++; const o = c.o, yaw = H[p + I.yaw], fl = H[p + I.flags]; Object.assign(c, { x, y, yaw, speed: H[p + I.speed], flags: fl, rev: H[p + I.rpm], slip: Math.max(H[p + I.slip], H[p + I.slide]), gas: H[p + I.gas], dd, own, by });
			if (c.h) { c.h.show(true); c.h.set(x, y, yaw + Math.PI / 2, (H[p + I.ground] ? 0 : -.13) + H[p + I.heave]); c.h.lights(fl & 2 ? 2 : fl & 1 && by ? 1 : 0); } else { o.visible = true; o.position.set(x, (H[p + I.ground] ? 0 : -.13) + H[p + I.heave], -y); o.rotation.set(H[p + I.pitch], yaw, H[p + I.roll] * -1); for (const w of c.wheels) { w.steer.rotation.y = w.front ? H[p + I.steer] : 0; w.roll.rotation.x = -H[p + I.turn]; } }
			const fx = -Math.sin(yaw), fy = Math.cos(yaw), L = (f, s, h) => this.p.set(x + fx * f + fy * s, h, -(y + fy * f - fx * s));
			if (fl & 1 && dd < 60 * 60 && by) { this.d.set(fx, -.10, -fy).normalize(); lights.offer(L(2.5, 0, .72), WHITE, own ? 26 : 9, own ? 34 : 20, 0, this.d, .74); } if (H[p + I.brake] > .1 && dd < 900) lights.offer(L(-2.8, 0, .7), [1, .05, .03], 1.4, 5, 0);
			if (fl & 2) { const s = opt.flash ? Math.sin(t * 9 + id) : 1; if (dd < 3600) { this.d.set(Math.cos(t * 6 + id), -.12, Math.sin(t * 6 + id)).normalize(); lights.offer(L(.1, 0, 1.75), [1, .06, .04], 20 * (opt.flash ? .5 + .5 * Math.abs(s) : .6), 22, 0, this.d, .45); } }
			c.skid -= dt; c.smoke -= dt; if (dd < 3600 && c.slip > .35 && c.skid <= 0 && Math.abs(c.speed) > 2) { c.skid = .04; for (const s of [-.75, .75]) this.fx.smoke(L(-1.6, s, .12), [.16, .17, .19], .35, .9, .7, .6); } else if (dd < 1600 && Math.abs(c.speed) > 5 && c.skid <= 0 && hooks.wet) { c.skid = .07; for (const s of [-.75, .75]) this.fx.smoke(L(-1.9, s, .1), [.10, .11, .13], .22, .7, .45, .5); }
			if (fl & 12 && c.smoke <= 0 && dd < 3600) { c.smoke = .09; this.fx.smoke(L(2, rand(-.3, .3), 1), fl & 8 ? [.03, .03, .035] : [.20, .20, .21], .3, 1.6, 1.6, .55); } this.near.push(c);
		});
		for (const [id, c] of this.all) if (c.stamp !== this.stamp) { if (c.h) { c.h.remove(); this.all.delete(id); continue; } c.o.visible = false; if (c.stamp < this.stamp - 900) { this.v.scene.remove(c.o); this.all.delete(id); } } this.near.sort((a, b) => a.dd - b.dd); return shown;
	}
	camera(cam, d, dt, back, rays) { // the rules say where it should be; here it gets speed, weight and a wall check
		const k = this.set ? ease(back ? 40 : 18, dt) : 1; let ex = d.eyeX, ey = d.eyeY, ez = d.eyeZ, lx = d.lookX, ly = d.lookY; if (back) { ex = 2 * d.x - ex; ey = 2 * d.y - ey; lx = 2 * d.x - lx; ly = 2 * d.y - ly; }
		const E = this.p.set(ex, ez, -ey); this.d.set(d.x, 1.35, -d.y); if (rays) { const v = E.clone().sub(this.d), L = v.length(); v.normalize(); const h = rays.cast(this.d, v, L + .3, true); if (h && h.t < L + .3) E.copy(this.d).addScaledVector(v, Math.max(1, h.t - .35)); } this.eye.lerp(E, k); this.look.lerp(this.d.set(lx, d.lookZ, -ly), this.set ? ease(26, dt) : 1); this.set = true;
		const v = Math.abs(d.speed), q = opt.motion ? 0 : opt.shake, t = U.uTime.value, s = (d.shake * .10 + clamp((v - 9) / 20, 0, 1) * .010) * q; cam.position.set(this.eye.x + Math.sin(t * 41) * s, this.eye.y + Math.sin(t * 53 + 1) * s, this.eye.z + Math.sin(t * 47 + 2) * s); cam.up.set(0, 1, 0); cam.lookAt(this.look); if (!opt.motion) cam.rotateZ(d.roll); const f = lerp(d.fov || 62, 62, opt.motion ? .7 : 0); if (Math.abs(cam.fov - f) > .02) { cam.fov = f; cam.updateProjectionMatrix(); }
	}
}
