// Bell and Son on screen: the light of its lamps, and which of its places the player stands at. The room itself is drawn by the district, its bodies are in the rules.
// Places come with the district (Art/hideout.py), ids start with home_. Areas, lamps and reach stand here in the house's own frame, the same numbers as there: python3 Art/hideout.py compares them.
//   h.at             the place in reach right now, or null: { id, name, x, y, fx, fy, reach }
//   h.inside(x, y)   is this point in the garage or its shooting lane
//   h.on(id, fn)     what a place does: fn(place) is called by h.use() while the player stands there. h.use() says false where nothing is set
//   h.enter = p => {}  called once whenever another place comes into reach (null when he leaves it)
import { at, lights } from './gfx.js';
const WARM = [1, .74, .44], FAR = 26;
const AREAS = [[-6.7, 6.7, .1, 11.9], [3.22, 6.88, 11.7, 29]]; // x0, x1, y0, y1
const LAMPS = [[-3, 3.2, 3.5, .5], [-3, 8.6, 3.5, .5], [3.4, 5.75, 3.05, .26], [2.9, 9.9, 3.2, .24], [5.2, 9, 3.2, .22], [5, 2.1, 3, .24]]; // x, y, height, strength
const REACH = { home_lift: 1.4, home_table: 1.3, home_safe: 1, home_radio: 1, home_bed: 1, home_dot: 1.5, home_sal: 1.5, home_augie: 1.5, home_gate: 1.5, home_yard: 1.5, home_front: 1, home_side: 1, home_back: 1 }; // 1.2 for all others
export class Hideout {
	constructor(meta) { // meta: the district's own list, street.d.meta
		const L = meta.places || [], h = L.find(p => p[0] === 'hideout') || ['', '', 1e6, 1e6, 1, 0], [, , hx, hy, fx, fy] = h; // the parking place at (-3, 5.4), it looks into the house
		const out = (x, y) => [hx + fx * (y - 5.4) + fy * (x + 3), hy + fy * (y - 5.4) - fx * (x + 3)];
		this.areas = AREAS.map(([a, b, c, d]) => { const p = out(a, c), q = out(b, d); return [Math.min(p[0], q[0]), Math.min(p[1], q[1]), Math.max(p[0], q[0]), Math.max(p[1], q[1])]; });
		this.places = L.filter(p => /^home_/.test(p[0])).map(([id, name, x, y, fx, fy]) => ({ id, name, x, y, fx, fy, reach: REACH[id] || 1.2 }));
		this.lamps = LAMPS.map(([a, b, h, k]) => { const [x, y] = out(a, b); return { p: at(x, y, h - .12), x, y, k, on: 1 }; }); this.at = null; this.does = new Map(); this.enter = null; this.mid = at(...out(0, 6), 1.6); meta.home = { areas: this.areas }; // tells street.js that the garage has its own lamps
	}
	inside(x, y) { return this.areas.some(a => x > a[0] && x < a[2] && y > a[1] && y < a[3]); }
	find(id) { return this.places.find(p => p.id === id) || null; }
	near(x, y, yaw) { // the closest place in reach; with a yaw, what he looks at counts more
		let best = null, least = 9; if (!this.inside(x, y)) return null;
		for (const p of this.places) { const d = Math.hypot(p.x - x, p.y - y); if (d > p.reach) continue; const w = d - (yaw == null ? 0 : .5 * (-Math.sin(yaw) * p.fx + Math.cos(yaw) * p.fy)); if (w < least) { least = w; best = p; } } return best;
	}
	on(id, fn) { this.does.set(id, fn); return this; }
	use() { const f = this.at && this.does.get(this.at.id); if (!f) return false; f(this.at); return true; }
	update(dt, eye, me, yaw) { // every frame while the city is drawn. eye: the camera's place; me: { x, y } on foot, or null in a car
		const p = me ? this.near(me.x, me.y, yaw) : null; if (p !== this.at) { this.at = p; this.enter?.(p); } if (eye.distanceTo(this.mid) > FAR) return;
		for (const l of this.lamps) { const by = p && Math.hypot(l.x - p.x - p.fx, l.y - p.y - p.fy) < 2.2; l.on += ((by ? 1.45 : 1) - l.on) * Math.min(1, dt * 5); lights.offer(l.p, WARM, 24 * l.k * l.on, 11); }
	}
}
