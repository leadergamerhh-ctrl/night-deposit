// Moreau's Loans from the inside: baked lamp light in three switchable layers, doors that move, dust in the lamplight.
import { THREE, U, at, lamps, meshes, sized, surface } from './gfx.js';
import { lerp, ease } from './core.js';
export class Shop {
	constructor(view) { this.v = view; this.movers = {}; this.level = [1, 1, 1]; this.bolt = 0; }
	build(room, rb, gear, gb) {
		const S = this.v.scene; this.meta = room; const base = this.base = sized(meshes(room, rb, room.groups, { baked: true }), room); S.add(base);
		for (const l of room.lamps) lamps.add(l.at[0], l.at[1], l.at[2], [1.0, .64, .33], 14, l.circuit === 1 ? 1 : l.at[0] < 0 ? 2 : 3, () => l.circuit === 1 ? U.uPow.value.x : U.uPow.value.y);
		for (const [id, m] of Object.entries(room.movers)) { const o = new THREE.Group(), inner = sized(meshes(room, rb, m.groups, { baked: true }), room), hinge = new THREE.Group(); o.add(hinge); hinge.add(inner); o.position.copy(at(m.at[0], m.at[1], m.at[2])); o.rotation.y = m.yaw * Math.PI / 180; S.add(o); o.updateMatrixWorld(); this.movers[id] = { o, hinge, inner, m, open: 0, goal: 0, r: 5 }; }
		for (const [id, v] of Object.entries(this.movers)) { const p = v.m.on || (id.startsWith('safe_') && ['safe_bolts', 'safe_dial', 'safe_handle'].includes(id) ? 'safe_door' : null); if (p) this.movers[p].hinge.attach(v.o); }
		this.items = {}; for (const n of Object.keys(gear.items)) this.items[n] = () => sized(meshes(gear, gb, gear.items[n], {}), gear);
		this.cones(); this.dust();
	}
	cones() { // soft light under the pendants
		const geo = new THREE.CylinderGeometry(.16, 1.35, 2.3, 40, 1, true); geo.translate(0, -1.15, 0); this.cone = [];
		for (const l of this.meta.lamps) {
			const m = new THREE.ShaderMaterial({ transparent: true, depthWrite: false, side: THREE.DoubleSide, blending: THREE.AdditiveBlending, uniforms: { k: { value: 1 }, uTime: U.uTime }, vertexShader: 'varying vec3 p,n,w; void main(){p=position;n=normalize(mat3(modelMatrix)*normal);vec4 q=modelMatrix*vec4(position,1.);w=q.xyz;gl_Position=projectionMatrix*viewMatrix*q;}',
				fragmentShader: 'varying vec3 p,n,w; uniform float k,uTime; void main(){float f=abs(dot(normalize(cameraPosition-w),n));float d=-p.y/2.3;float s=.8+.2*sin(w.x*5.+w.y*3.+uTime*.3)*sin(w.z*4.-uTime*.2);gl_FragColor=vec4(vec3(1.,.64,.33)*pow(f,2.2)*pow(1.-d,1.9)*.08*k*s,1.);}' });
			const o = new THREE.Mesh(geo, m); o.position.copy(at(l.at[0], l.at[1], l.at[2] - .02)); o.renderOrder = 8; this.v.scene.add(o); this.cone.push({ m, o, c: l.circuit });
		}
	}
	dust() {
		const n = 420, p = new Float32Array(n * 3), s = new Float32Array(n); for (let i = 0; i < n; i++) { const l = this.meta.lamps[i % 7].at, a = Math.random() * 6.28, r = Math.sqrt(Math.random()) * 1.2; p.set([l[0] + Math.cos(a) * r, .4 + Math.random() * 2, -l[1] + Math.sin(a) * r], i * 3); s[i] = Math.random() * 100; }
		const g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.BufferAttribute(p, 3)); g.setAttribute('s', new THREE.BufferAttribute(s, 1));
		const m = new THREE.ShaderMaterial({ transparent: true, depthWrite: false, blending: THREE.AdditiveBlending, uniforms: U, vertexShader: 'attribute float s; uniform float uTime; uniform vec3 uPow; varying float a; void main(){vec3 p=position+vec3(sin(uTime*.13+s)*.25,mod(uTime*-.02+s,2.)-1.,cos(uTime*.11+s*2.)*.25);p.y=mod(p.y,2.5);vec4 v=viewMatrix*vec4(p,1.);a=(.3+.7*pow(.5+.5*sin(uTime*.5+s*7.),3.))*uPow.x*smoothstep(.2,1.,-v.z);gl_Position=projectionMatrix*v;gl_PointSize=min(4.,5./-v.z);}', fragmentShader: 'varying float a; void main(){float d=length(gl_PointCoord-.5);gl_FragColor=vec4(vec3(1.,.7,.4)*a*.22*smoothstep(.5,.1,d),1.);}' });
		const o = this.motes = new THREE.Points(g, m); o.frustumCulled = false; o.renderOrder = 9; this.v.scene.add(o);
	}
	// The steel shutter: only when the shop has learned from a break-in at the front. down: is there one tonight; up: 0 shut, 1 rolled up into its box.
	shutter(down, up = 0, snap = false) {
		if (!down) { if (this.steel) this.steel.o.visible = false; return; } const q = this.steel ||= this.steelwork(); q.o.visible = true; q.goal = up; if (snap) { q.up = up; q.set = false; } if (!q.set) this.roll(0);
	}
	steelwork() { // it fills the doorway where the rules have the shut door: x 1.54 to 2.86, y -0.22
		const o = new THREE.Group(), N = 23, S = .1, P = [[0, 0], [.012, .012], [.021, .034], [.021, .066], [.012, .088], [0, .1]], pos = [], nor = [], W = 1.30, box = (w, h, d, m, x, y, z) => { const b = new THREE.Mesh(new THREE.BoxGeometry(w, h, d), m); b.position.set(x, y, z); o.add(b); return b; };
		for (let i = 0; i < N; i++) for (let k = 0; k < 5; k++) { const [a, b] = P[k], [c, d] = P[k + 1], l = Math.hypot(c - a, d - b), n = [0, -(c - a) / l, (d - b) / l], v = (x, z, y) => { pos.push(x * W / 2, i * S + y, z); nor.push(...n); }; v(-1, a, b); v(1, a, b); v(1, c, d); v(-1, a, b); v(1, c, d); v(-1, c, d); }
		const g = new THREE.BufferGeometry(), at3 = (n, a) => g.setAttribute(n, new THREE.BufferAttribute(new Float32Array(a), 3)), zinc = surface('Prop_shutter', { c: [.21, .22, .23], r: .42, m: .75 }), dark = surface('Prop_shutterbox', { c: [.045, .05, .055], r: .5, m: .6 }), brass = surface('Prop_shutterlock', { c: [.42, .28, .10], r: .35, m: 1 }); at3('position', pos); at3('normal', nor); const m = new THREE.Mesh(g, zinc); m.frustumCulled = false; m.position.z = .205; o.add(m);
		box(1.32, .20, .20, dark, 0, 2.40, .19); for (const x of [-.645, .645]) box(.035, 2.3, .06, dark, x, 1.15, .215); const bar = box(1.26, .05, .05, dark, 0, .035, .215), lock = box(.07, .085, .035, brass, 0, .085, .25); box(.05, .16, .03, dark, .60, 1.12, .255); box(.10, .022, .022, brass, .56, 1.16, .285); // foot rail, padlock, and the crank at the right side
		o.position.copy(at(2.2, 0, 0)); this.v.scene.add(o); return { o, m, bar, lock, up: 0, goal: 0, N, S };
	}
	roll(dt) { const q = this.steel; if (!q || q.set && q.up === q.goal) return; q.set = true; q.up = q.goal > q.up ? Math.min(q.goal, q.up + dt / 1.6) : Math.max(q.goal, q.up - dt / 1.2); const y = q.up * 2.26; q.m.position.y = y + .02; q.m.geometry.setDrawRange(0, Math.max(0, Math.min(q.N, Math.ceil((2.32 - y) / q.S))) * 30); q.bar.position.y = y + .035; q.lock.visible = q.up < .01; }
	reset() { if (this.steel) { this.steel.up = this.steel.goal = 0; this.steel.set = false; this.steel.o.visible = false; } for (const m of Object.values(this.movers)) { m.open = m.goal = 0; m.leaf_ = 0; m.hinge.rotation.set(0, 0, 0); m.hinge.position.set(0, 0, 0); m.o.visible = true; } }
	open(id, k = 1, r = 5, snap = false) { const m = this.movers[id]; if (!m) return; m.goal = k; m.r = r; if (snap) m.open = k; }
	leaf(id, a) { const m = this.movers[id], v = m?.m.move, w = v && v.open - v.closed; if (!m || m.leaf_ === a) return; m.leaf_ = a; m.open = m.goal = Math.min(1, Math.abs(a * 57.29578 / w)); m.hinge.rotation.y = (v.closed + a * 57.29578 * Math.sign(w)) * Math.PI / 180; } // a door leaf stands exactly where the rules have it: a in radians, negative the other way
	show(id, on) { const m = this.movers[id]; if (m) m.o.visible = on; }
	turn(id, a) { const m = this.movers[id]; if (m) m.hinge.rotation.z = a; }
	update(dt, eye) {
		this.roll(dt);
		for (const id in this.movers) { const m = this.movers[id], v = m.m.move; if (!v || Math.abs(m.goal - m.open) < 1e-4) continue; m.open = lerp(m.open, m.goal, ease(m.r, dt)); const a = v.closed + (v.open - v.closed) * m.open; if (v.type === 'slide') m.hinge.position[v.axis === 'X' ? 'x' : 'z'] = v.axis === 'X' ? a : -a; else m.hinge.rotation[{ X: 'x', Y: 'z', Z: 'y' }[v.axis]] = a * Math.PI / 180 * (v.axis === 'Y' ? -1 : 1); }
		const p = U.uPow.value, k = Math.min(1, dt * 14), o = id => this.movers[id]?.open || 0; p.x += (this.level[0] - p.x) * k; p.y += (this.level[1] - p.y) * k; p.z = this.level[2] + this.bolt * 9; U.uDoor.value.set(o('door_office'), o('door_stock'), o('door_connecting'), Math.max(o('street_door_l'), o('street_door_r')));
		const far = eye.x * eye.x + (eye.z + 5) ** 2, near = far < 900; this.base.visible = far < 4900; for (const id in this.movers) if (!this.movers[id].m.on) this.movers[id].hinge.visible = far < 1600; for (const c of this.cone) { c.o.visible = near; c.m.uniforms.k.value = c.c === 1 ? p.x : p.y; } this.motes.visible = near && p.x > .02;
	}
}
