// Draws Moreau's Loans: baked lamp light in three switchable layers, live torches on top, then a film-like finish.
import * as THREE from 'three';
import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js';

export const at = (x, y, h = 0) => new THREE.Vector3(x, h, -y); // rules (x, y) to screen space
const LIGHTS = 4;

export const U = { // shared by every surface
	uPow: { value: new THREE.Vector3(1, 1, 1) }, uTime: { value: 0 },
	uLamp: { value: [] }, uLampOn: { value: [] },
	uL: { value: Array.from({ length: LIGHTS }, () => new THREE.Vector4()) },      // torches and flashes: place, reach
	uLd: { value: Array.from({ length: LIGHTS }, () => new THREE.Vector4()) },     // direction, cone (-1 = all round)
	uLc: { value: Array.from({ length: LIGHTS }, () => new THREE.Vector4()) },     // colour, room (0 anywhere)
	uDoor: { value: new THREE.Vector3() }, uFog: { value: 0.012 }, uDark: { value: 0 }
};
const COMMON = /* glsl */`
uniform vec3 uPow, uDoor; uniform float uTime, uFog; uniform vec4 uLamp[7]; uniform vec4 uL[${LIGHTS}], uLd[${LIGHTS}], uLc[${LIGHTS}];
uniform vec3 uColor; uniform float uRough, uMetal, uGlow, uAlpha, uGlowOn; uniform sampler2D uMap, uNor, uRgh;
varying vec3 vP, vN; varying vec4 vB; varying vec2 vU;
const vec3 SHOP = vec3(1.0, .64, .33), BACK = vec3(1.0, .60, .30), NIGHT = vec3(.42, .60, 1.0);
float room(vec3 p) { float y = -p.z; return y < 6.74 ? 1. : (p.x < 0. ? 2. : 3.); }
// A torch does not shine through a wall, but it does through an open door.
float passes(float a, float b) { if (a < .5 || abs(a - b) < .1) return 1.; float s = a + b; return s < 3.1 ? uDoor.x : s < 4.1 ? uDoor.y : uDoor.z; }
vec3 bump(vec3 n, vec2 uv, vec3 m) { vec3 a = dFdx(vP), b = dFdy(vP); vec2 c = dFdx(uv), d = dFdy(uv); vec3 p = cross(b, n), q = cross(n, a); vec3 T = p * c.x + q * d.x, B = p * c.y + q * d.y; float k = inversesqrt(max(max(dot(T, T), dot(B, B)), 1e-12)); return normalize(mat3(T * k, B * k, n) * m); }
float ggx(float nh, float a) { float a2 = a * a, d = nh * nh * (a2 - 1.) + 1.; return a2 / (3.1416 * d * d + 1e-5); }
`;
const VERT = /* glsl */`
#include <common>
#include <skinning_pars_vertex>
attribute vec4 lit; attribute vec2 tuv; uniform float uTuv; varying vec3 vP, vN; varying vec4 vB; varying vec2 vU;
void main() {
	vec3 transformed = position; vec3 objectNormal = normal;
	#ifdef USE_SKINNING
	#include <skinbase_vertex>
	#include <skinnormal_vertex>
	#include <skinning_vertex>
	#endif
	vec4 w = modelMatrix * vec4(transformed, 1.); vP = w.xyz; vN = normalize(mat3(modelMatrix) * objectNormal);
	#ifdef BAKED
	vB = vec4(lit.rgb * lit.rgb * 2.2, 1.); vU = tuv * uTuv;
	#else
	vB = vec4(0.); vU = vec2(0.);
	#endif
	gl_Position = projectionMatrix * viewMatrix * w;
}`;
const FRAG = COMMON + /* glsl */`
uniform float uAmb, uShine;
void main() {
	vec3 V = normalize(cameraPosition - vP), N = normalize(vN); if (dot(N, V) < 0. && !gl_FrontFacing) N = -N;
	vec3 col = uColor; float r = uRough;
	#ifdef TEXTURED
	col *= pow(texture2D(uMap, vU).rgb, vec3(2.2)); r = clamp(texture2D(uRgh, vU).g, .12, 1.); N = bump(N, vU, texture2D(uNor, vU).xyz * 2. - 1.);
	#endif
	#ifndef BAKED
	col = min(col, vec3(.40)); // white paint in the hand must not outshine the lamps
	#endif
	float nv = max(dot(N, V), .04), a = max(r * r, .012); vec3 F0 = mix(vec3(.04), col, uMetal), dif = col * (1. - uMetal * .85), light = vec3(0.), spec = vec3(0.);
	float here = room(vP - vec3(0., 0., 0.));
	#ifdef BAKED
	light = SHOP * vB.r * uPow.x + BACK * vB.g * uPow.y + NIGHT * vB.b * uPow.z;
	#else
	light = vec3(uAmb) * (here < 1.5 ? SHOP * uPow.x : BACK * uPow.y) + NIGHT * .014 * uPow.z;
	#endif
	float eye = length(cameraPosition - vP); light += vec3(.0085, .0115, .019) * (.65 + .35 * N.y) + vec3(.020, .021, .026) * max(dot(N, V), 0.) / (1. + eye * eye * .55); // eyes used to the dark
	for (int i = 0; i < 7; i++) {
		float shop = step(uLamp[i].w, 1.5), on = mix(uPow.y, uPow.x, shop); if (on < .01) continue;
		vec3 d = uLamp[i].xyz - vP; float q = dot(d, d); vec3 l = d * inversesqrt(q), h = normalize(l + V); float nl = max(dot(N, l), 0.);
		#ifdef BAKED
		float vis = clamp(mix(vB.g, vB.r, shop) * 9., 0., 1.);
		#else
		float vis = passes(shop > .5 ? 1. : (uLamp[i].x < 0. ? 2. : 3.), here) * smoothstep(.2, .34, l.y); light += (shop > .5 ? SHOP : BACK) * on * vis * (nl * .85 + .15) * 1.7 / (q + .25);
		#endif
		spec += (F0 + (1. - F0) * pow(1. - max(dot(h, V), 0.), 5.)) * min(ggx(max(dot(N, h), 0.), a), 90.) * nl * vis * on * SHOP * .42 / (q + .3);
	}
	for (int i = 0; i < ${LIGHTS}; i++) {
		if (uL[i].w <= 0.) continue; vec3 d = uL[i].xyz - vP; float q = dot(d, d), len = sqrt(q); if (len > uL[i].w) continue; vec3 l = d / len, h = normalize(l + V);
		float cone = uLd[i].w < -.5 ? 1. : smoothstep(uLd[i].w, mix(uLd[i].w, 1., .45), dot(-l, uLd[i].xyz)), edge = 1. - len / uL[i].w, k = cone * edge * edge * passes(uLc[i].w, here) / (q + .35), nl = max(dot(N, l), 0.);
		light += uLc[i].rgb * k * nl; spec += (F0 + (1. - F0) * pow(1. - max(dot(h, V), 0.), 5.)) * min(ggx(max(dot(N, h), 0.), a), 60.) * nl * k * uLc[i].rgb * .3;
	}
	vec3 R = reflect(-V, N); float fre = pow(1. - nv, 5.); // a dim echo of the room keeps metal and lacquer alive
	spec += (F0 + (1. - F0) * fre * (1. - r)) * (light * 1.1 + SHOP * .01 * uPow.x) * (.35 + .65 * smoothstep(-.4, .9, R.y)) * mix(1.4, .25, r);
	
	#ifdef BAKED
	spec = min(spec, vec3(.42));
	#else
	spec = min(spec, vec3(.12 + uShine * uMetal));
	#endif
	// beads and bevels glint, they do not burn
	vec3 c = dif * light + spec + uColor * uGlow * uGlowOn;
	float f = 1. - exp(-uFog * length(cameraPosition - vP)); c = mix(c, vec3(.010, .011, .016) * (.4 + uPow.x), f);
	gl_FragColor = vec4(c, uAlpha);
}`;

const TEX = {};
function texture(name, kind) {
	const key = name + kind; if (TEX[key]) return TEX[key];
	const t = new THREE.TextureLoader().load(`data/T_${name}_${kind}.jpg`); t.wrapS = t.wrapT = THREE.RepeatWrapping; t.anisotropy = 8; return TEX[key] = t;
}
const cache = new Map();
export function surface(name, d, opt = {}) {
	const key = name + JSON.stringify(opt); if (cache.has(key)) return cache.get(key);
	const m = new THREE.ShaderMaterial({ vertexShader: VERT, fragmentShader: FRAG, transparent: d.a < 1, depthWrite: d.a >= 1, side: opt.skin || d.a < 1 ? THREE.DoubleSide : THREE.FrontSide,
		defines: { ...(opt.baked ? { BAKED: 1 } : {}), ...(d.tex && opt.baked !== undefined ? { TEXTURED: 1 } : {}) },
		uniforms: { ...U, uColor: { value: new THREE.Vector3(...d.c) }, uRough: { value: d.r }, uMetal: { value: d.m }, uGlow: { value: Math.min(d.g, 9) }, uAlpha: { value: d.a ?? 1 }, uAmb: { value: opt.amb ?? .05 }, uShine: { value: opt.shine ?? .3 },
			uGlowOn: { value: 1 }, uTuv: { value: 32767 / 1500 }, uMap: { value: d.tex && texture(d.tex, 'C') }, uNor: { value: d.tex && texture(d.tex, 'N') }, uRgh: { value: d.tex && texture(d.tex, 'R') } } });
	cache.set(key, m); return m;
}
function meshes(meta, bin, groups, opt) {
	const out = new THREE.Group();
	for (const g of groups) {
		const b = new THREE.InterleavedBuffer(new Int16Array(bin, g.v, g.nv * 10), 10), b8 = new THREE.InterleavedBuffer(new Int8Array(bin, g.v, g.nv * 20), 20), bu = new THREE.InterleavedBuffer(new Uint8Array(bin, g.v, g.nv * 20), 20), geo = new THREE.BufferGeometry();
		geo.setAttribute('position', new THREE.InterleavedBufferAttribute(b, 3, 0, true)); geo.setAttribute('normal', new THREE.InterleavedBufferAttribute(b8, 3, 8, true));
		geo.setAttribute('lit', new THREE.InterleavedBufferAttribute(bu, 4, 12, true)); geo.setAttribute('tuv', new THREE.InterleavedBufferAttribute(b, 2, 8, true));
		geo.setIndex(new THREE.BufferAttribute(g.wide ? new Uint32Array(bin, g.i, g.ni) : new Uint16Array(bin, g.i, g.ni), 1));
		const m = new THREE.Mesh(geo, surface(g.m, meta.materials[g.m], opt)); m.name = g.m; m.frustumCulled = false; if (meta.materials[g.m].a < 1) m.renderOrder = 5; out.add(m);
	}
	return out;
}
const sized = (o, meta) => { o.scale.setScalar(32767 / meta.scale); return o; };

async function get(url, say) { // real progress, for slow lines
	const r = await fetch(url); if (!r.ok) throw new Error(url + ' ' + r.status); const rd = r.body.getReader(), parts = []; let n = 0;
	for (;;) { const { done, value } = await rd.read(); if (done) break; parts.push(value); n += value.length; say(n); }
	const all = new Uint8Array(n); n = 0; for (const p of parts) { all.set(p, n); n += p.length; } return all.buffer;
}

export class World {
	constructor(canvas) {
		this.canvas = canvas; const r = this.r = new THREE.WebGLRenderer({ canvas, antialias: false, powerPreference: 'high-performance' });
		r.autoClear = false; r.toneMapping = THREE.NoToneMapping; r.outputColorSpace = THREE.LinearSRGBColorSpace;
		this.scene = new THREE.Scene(); this.hands = new THREE.Scene(); this.cam = new THREE.PerspectiveCamera(74, 1, .03, 60); this.handCam = new THREE.PerspectiveCamera(56, 1, .01, 5);
		this.movers = {}; this.guards = []; this.level = new THREE.Vector3(1, 1, 1); this.flash = 0; this.lightning = 0; this.scale = 1; this.noir = 0; this.hurt = 0; this.fade = 0; this.items = {};
		this.finish();
	}
	async load(say) {
		const got = {}, size = { room: 13e6, gear: 1.7e6, g: 2.2e6, d: 2.2e6 }, total = 19.1e6, tick = k => n => { got[k] = Math.min(n, size[k]); say(Object.values(got).reduce((a, b) => a + b, 0) / total); }, js = u => fetch(u).then(r => r.json());
		const [room, rb, gear, gb, people, g, d] = await Promise.all([js('data/room.json'), get('data/room.bin', tick('room')), js('data/gear.json'), get('data/gear.bin', tick('gear')), js('data/people.json'), get('data/SK_Guard.glb', tick('g')), get('data/SK_Detective.glb', tick('d'))]);
		this.meta = room; U.uLamp.value = room.lamps.map(l => new THREE.Vector4(l.at[0], l.at[2], -l.at[1], l.circuit));
		const base = sized(meshes(room, rb, room.groups, { baked: true }), room); this.scene.add(base);
		for (const [id, m] of Object.entries(room.movers)) {
			const o = new THREE.Group(), inner = sized(meshes(room, rb, m.groups, { baked: true }), room), hinge = new THREE.Group(); o.add(hinge); hinge.add(inner); o.position.copy(at(m.at[0], m.at[1], m.at[2])); o.rotation.y = m.yaw * Math.PI / 180;
			this.scene.add(o); o.updateMatrixWorld(); this.movers[id] = { o, hinge, inner, m, open: 0 };
		}
		for (const [id, v] of Object.entries(this.movers)) { const p = v.m.on || (id.startsWith('safe_') && ['safe_bolts', 'safe_dial', 'safe_handle'].includes(id) ? 'safe_door' : null); if (p) this.movers[p].hinge.attach(v.o); }
		this.gear = { meta: gear, bin: gb }; for (const n of Object.keys(gear.items)) this.items[n] = () => sized(meshes(gear, gb, gear.items[n], {}), gear);
		const L = new GLTFLoader(), parse = b => new Promise((y, n) => L.parse(b, '', y, n)); this.people = people; this.cast = { guard: await parse(g), police: await parse(d) };
		this.lampShades(); this.dust(); this.street(); this.blob = this.makeBlob();
	}
	lampShades() { // soft light cones under the pendants
		const geo = new THREE.CylinderGeometry(.16, 1.35, 2.3, 40, 1, true); geo.translate(0, -1.15, 0); this.cones = [];
		for (const l of this.meta.lamps) {
			const m = new THREE.ShaderMaterial({ transparent: true, depthWrite: false, side: THREE.DoubleSide, blending: THREE.AdditiveBlending, uniforms: { k: { value: 1 }, uTime: U.uTime }, vertexShader: 'varying vec3 p,n,w; void main(){p=position;n=normalize(mat3(modelMatrix)*normal);vec4 q=modelMatrix*vec4(position,1.);w=q.xyz;gl_Position=projectionMatrix*viewMatrix*q;}',
				fragmentShader: 'varying vec3 p,n,w; uniform float k,uTime; void main(){float f=abs(dot(normalize(cameraPosition-w),n));float d=-p.y/2.3;float s=.8+.2*sin(w.x*5.+w.y*3.+uTime*.3)*sin(w.z*4.-uTime*.2);gl_FragColor=vec4(vec3(1.,.64,.33)*pow(f,2.2)*pow(1.-d,1.9)*.10*k*s,1.);}' });
			const o = new THREE.Mesh(geo, m); o.position.copy(at(l.at[0], l.at[1], l.at[2] - .02)); o.renderOrder = 8; this.scene.add(o); this.cones.push({ m, circuit: l.circuit });
		}
	}
	dust() {
		const n = 420, p = new Float32Array(n * 3), s = new Float32Array(n); for (let i = 0; i < n; i++) { const l = this.meta.lamps[i % 7].at, a = Math.random() * 6.28, r = Math.sqrt(Math.random()) * 1.2; p.set([l[0] + Math.cos(a) * r, .4 + Math.random() * 2, -l[1] + Math.sin(a) * r], i * 3); s[i] = Math.random() * 100; }
		const g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.BufferAttribute(p, 3)); g.setAttribute('s', new THREE.BufferAttribute(s, 1));
		const m = new THREE.ShaderMaterial({ transparent: true, depthWrite: false, blending: THREE.AdditiveBlending, uniforms: U, vertexShader: 'attribute float s; uniform float uTime; uniform vec3 uPow; varying float a; void main(){vec3 p=position+vec3(sin(uTime*.13+s)*.25,mod(uTime*-.02+s,2.)-1.,cos(uTime*.11+s*2.)*.25);p.y=mod(p.y,2.5);vec4 v=viewMatrix*vec4(p,1.);a=(.3+.7*pow(.5+.5*sin(uTime*.5+s*7.),3.))*uPow.x*smoothstep(.2,1.,-v.z);gl_Position=projectionMatrix*v;gl_PointSize=min(4.,5./-v.z);}',
			fragmentShader: 'varying float a; void main(){float d=length(gl_PointCoord-.5);gl_FragColor=vec4(vec3(1.,.7,.4)*a*.22*smoothstep(.5,.1,d),1.);}' });
		const o = new THREE.Points(g, m); o.frustumCulled = false; o.renderOrder = 9; this.scene.add(o);
	}
	street() { // what you glimpse through the front window: neon, rain and wet road
		const m = new THREE.ShaderMaterial({ uniforms: { uTime: U.uTime, rain: this.rain = { value: 1 }, L: this.boltU = { value: 0 }, train: this.trainU = { value: 0 } }, vertexShader: 'varying vec2 u; void main(){u=uv;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}',
			fragmentShader: `varying vec2 u; uniform float uTime,rain,L,train; float h(vec2 p){return fract(sin(dot(p,vec2(41.3,289.1)))*43758.5);}
			void main(){vec2 p=vec2(u.x*3.,u.y);float g=.24;vec3 c=mix(vec3(.010,.014,.024),vec3(.02,.03,.055),u.y)*(1.+L*22.);vec2 b=floor(vec2(p.x*9.,p.y*15.));float win=step(.35,p.y)*step(.86,h(b))*step(.25,fract(p.x*9.))*step(.3,fract(p.y*15.))*step(.3,h(vec2(floor(p.x*1.3),7.)));c+=vec3(1.,.55,.22)*win*.16;
			float q=p.y<g?g+(g-p.y)*2.2:p.y;float wob=p.y<g?sin(p.y*260.+uTime*5.)*.012*(1.+rain):0.;float nx=abs(p.x+wob-1.75);float ny=abs(q-.62);float fl=.86+.14*step(.08,fract(sin(floor(uTime*9.))*91.));
			vec3 neon=vec3(1.,.06,.07)*fl*(.05/(pow(max(nx-.16,0.),2.)*14.+pow(max(ny-.05,0.),2.)*30.+.05))*.5+vec3(.08,.7,.7)*(.05/(pow(p.x+wob-.55,2.)*22.+pow(max(abs(q-.7)-.12,0.),2.)*30.+.05))*.28;c+=neon*(p.y<g?.42:1.);
			float tr=train*step(.86,q)*step(q,.95)*step(.3,fract(p.x*4.-uTime*3.));c+=vec3(1.,.7,.35)*tr*.8;
			float s=h(vec2(floor(u.x*420.),1.));float d=fract(u.y*2.2+uTime*(2.4+s)+s*9.);c+=vec3(.45,.55,.7)*rain*step(.55,s)*smoothstep(.12,0.,d)*.09;gl_FragColor=vec4(c,1.);}` });
		const o = new THREE.Mesh(new THREE.PlaneGeometry(26, 9), m); o.position.set(0, 2.6, 6.5); o.rotation.y = Math.PI; this.scene.add(o); this.backdrop = o;
		const sky = new THREE.Mesh(new THREE.PlaneGeometry(26, 26), new THREE.MeshBasicMaterial({ color: 0x05070c })); sky.rotation.x = Math.PI / 2; sky.position.set(0, 9, -5); this.scene.add(sky);
		// rain on and past the skylight
		const n = 260, p = new Float32Array(n * 6), k = new Float32Array(n * 2); for (let i = 0; i < n; i++) { const x = 1.2 + (Math.random() - .5) * 1.3, y = 3.1 + (Math.random() - .5) * 1.7, s = Math.random(); p.set([x, 0, -y, x, .12, -y], i * 6); k[i * 2] = k[i * 2 + 1] = s; }
		const g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.BufferAttribute(p, 3)); g.setAttribute('s', new THREE.BufferAttribute(k, 1));
		const rm = new THREE.ShaderMaterial({ transparent: true, depthWrite: false, blending: THREE.AdditiveBlending, uniforms: { uTime: U.uTime, rain: this.rain, open: this.skyOpen = { value: 0 } }, vertexShader: 'attribute float s; uniform float uTime,open; varying float a; void main(){float f=fract(s*7.3+uTime*(1.4+s));float lo=mix(4.55,0.02,open);vec3 p=position;p.y+=mix(7.5,lo,f);a=step(lo-.05,p.y);gl_Position=projectionMatrix*modelViewMatrix*vec4(p,1.);}', fragmentShader: 'uniform float rain; varying float a; void main(){gl_FragColor=vec4(vec3(.5,.62,.85)*.16*a*rain,1.);}' });
		const l = new THREE.LineSegments(g, rm); l.frustumCulled = false; this.scene.add(l);
	}
	makeBlob() { return new THREE.ShaderMaterial({ transparent: true, depthWrite: false, polygonOffset: true, polygonOffsetFactor: -2, polygonOffsetUnits: -2, uniforms: { k: { value: .75 } }, vertexShader: 'varying vec2 u; void main(){u=uv*2.-1.;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}', fragmentShader: 'varying vec2 u; uniform float k; void main(){float d=length(u);gl_FragColor=vec4(0.,0.,0.,k*smoothstep(1.,.1,d));}' }); }

	person(kind) {
		const src = this.cast[kind], root = new THREE.Group(), body = cloneSkinned(src.scene), mix = new THREE.AnimationMixer(body), clips = {};
		body.traverse(o => { if (o.isMesh) { const n = o.material.name.replace(/^M_/, '').replace(/\.\d+$/, ''), d = this.people[n] || { c: [.1, .1, .1], r: .8, m: 0, g: 0 }, skin = /Skin|Lip|Nail/.test(n); o.material = surface(n, { ...d, tex: null, a: /Lens/.test(n) ? .3 : 1, c: d.c.map(v => Math.min(v * (d.tex ? 1 : 1.25), 1)) }, { skin: true, amb: skin ? .075 : .055 }); o.frustumCulled = false; } });
		for (const c of src.animations) { const a = mix.clipAction(c); if (/Punch|HitReact|KnockedOut/.test(c.name)) { a.setLoop(THREE.LoopOnce); a.clampWhenFinished = true; } clips[c.name] = a; }
		const shade = new THREE.Mesh(new THREE.PlaneGeometry(1.1, 1.1), this.blob); shade.rotation.x = -Math.PI / 2; shade.position.y = .012; shade.renderOrder = 2; root.add(body, shade);
		const beam = new THREE.Mesh(beamGeo(), beamMat()); beam.visible = false; root.add(beam); const torch = this.items.SM_Torch(); torch.visible = false; root.add(torch);
		this.scene.add(root); return { root, body, mix, clips, shade, beam, torch, now: null };
	}
	picture(name, w = 240, h = 180) { // a studio photo of a gadget for the case board
		const o = this.items[name](), sc = new THREE.Scene(), c = new THREE.PerspectiveCamera(30, w / h, .01, 10), rt = new THREE.WebGLRenderTarget(w, h, { samples: 4 }), px = new Uint8Array(w * h * 4), b = new THREE.Box3().setFromObject(o), m = b.getCenter(new THREE.Vector3()), s = b.getSize(new THREE.Vector3()).length();
		sc.add(o); c.position.copy(m).add(new THREE.Vector3(.75, .62, 1).normalize().multiplyScalar(s * 1.75)); c.lookAt(m); const keep = U.uPow.value.clone(), L = U.uL.value, D = U.uLd.value, C = U.uLc.value; U.uPow.value.set(0, 0, 1); [[1, 1.4, 1, 1, .8, .55], [-1.4, .3, .4, .35, .5, .8], [.2, .4, -1.2, .7, .5, .3]].forEach((q, i) => { L[i].set(m.x + q[0] * s * 1.6, m.y + q[1] * s * 1.6, m.z + q[2] * s * 1.6, 99); D[i].w = -1; const k = (s * s * 3.4 + .35) * 2.1; C[i].set(q[3] * k, q[4] * k, q[5] * k, 0); });
		this.r.setRenderTarget(rt); this.r.setClearColor(0, 0); this.r.clear(); this.r.render(sc, c); this.r.readRenderTargetPixels(rt, 0, 0, w, h, px); for (const l of L) l.w = 0; U.uPow.value.copy(keep); rt.dispose();
		const v = document.createElement('canvas'); v.width = w; v.height = h; const x = v.getContext('2d'), I = x.createImageData(w, h); for (let y = 0; y < h; y++) for (let i = 0; i < w; i++) { const a = (y * w + i) * 4, d = ((h - 1 - y) * w + i) * 4; for (let k = 0; k < 3; k++) I.data[d + k] = 255 * Math.pow(Math.min(1, px[a + k] / 255), .4545); I.data[d + 3] = px[a + 3]; } x.putImageData(I, 0, 0); return v.toDataURL();
	}
	gone(p) { this.scene.remove(p.root); }

	finish() { // bloom, tone, grain, vignette
		const q = new THREE.PlaneGeometry(2, 2), quad = (f, u, d = {}) => { const m = new THREE.Mesh(q, new THREE.ShaderMaterial({ depthTest: false, depthWrite: false, uniforms: u, defines: d, vertexShader: 'varying vec2 u; void main(){u=uv;gl_Position=vec4(position.xy,0.,1.);}', fragmentShader: f })); m.frustumCulled = false; return m; };
		this.flat = new THREE.OrthographicCamera(); const T = () => ({ value: null });
		this.qDown = quad('varying vec2 u; uniform sampler2D t; uniform vec2 px; uniform float first; void main(){vec3 c=vec3(0.);for(int i=0;i<4;i++){vec2 o=vec2(float(i%2)*2.-1.,float(i/2)*2.-1.);vec3 s=min(texture2D(t,u+o*px).rgb,vec3(12.));if(first>.5){float l=max(s.r,max(s.g,s.b));s*=smoothstep(.55,1.6,l)/(1.+l*.12);}c+=s;}gl_FragColor=vec4(c*.25,1.);}', { t: T(), px: { value: new THREE.Vector2() }, first: { value: 0 } });
		this.qUp = quad('varying vec2 u; uniform sampler2D t; uniform vec2 px; void main(){vec3 c=texture2D(t,u).rgb*4.;for(int i=0;i<4;i++){vec2 o=vec2(float(i%2)*2.-1.,float(i/2)*2.-1.);c+=texture2D(t,u+o*px).rgb*2.+texture2D(t,u+vec2(o.x*(i<2?1.:0.),o.y*(i<2?0.:1.))*px*2.).rgb;}gl_FragColor=vec4(c/16.,1.);}', { t: T(), px: { value: new THREE.Vector2() } }); this.qUp.material.blending = THREE.AdditiveBlending; this.qUp.material.transparent = true;
		this.fin = { t: T(), b: T(), uTime: U.uTime, noir: { value: 0 }, hurt: { value: 0 }, fade: { value: 0 }, focus: { value: 0 }, exp: { value: 7.5 }, asp: { value: 1 }, grain: { value: 1 }, heat: { value: 0 } };
		this.qFin = quad(`varying vec2 u; uniform sampler2D t,b; uniform float uTime,noir,hurt,fade,focus,exp,asp,grain,heat; float h(vec2 p){return fract(sin(dot(p,vec2(12.99,78.23))+uTime*7.)*43758.5);}
		vec3 aces(vec3 x){return clamp(x*(2.51*x+.03)/(x*(2.43*x+.59)+.14),0.,1.);}
		void main(){vec2 d=(u-.5)*vec2(asp,1.);float r=length(d);vec2 ca=(u-.5)*r*.0035*(1.+hurt*3.);vec3 c=vec3(texture2D(t,u+ca).r,texture2D(t,u).g,texture2D(t,u-ca).b);if(focus>.01){vec3 s=vec3(0.);for(int i=0;i<8;i++){float a=float(i)*.785;s+=texture2D(t,u+vec2(cos(a),sin(a)*asp)*.0065*focus).rgb;}c=mix(c,s/8.,focus*smoothstep(.22,.5,r));}
		c=c*exp+texture2D(b,u).rgb*exp*.16;c=aces(c*.8);float l=dot(c,vec3(.3,.59,.11));c=mix(c,mix(vec3(l)*vec3(.92,.98,1.1),c,smoothstep(0.,.35,l)),.35);
		float red=smoothstep(.12,.4,c.r-max(c.g,c.b)*1.35);vec3 bw=vec3(pow(l,1.08)*1.12);c=mix(c,mix(bw,vec3(c.r*1.15,c.g*.35,c.b*.35),red),noir);
		c*=1.-smoothstep(.38,1.05,r)*(.72+heat*.12);c=mix(c,vec3(.32,.01,.015)*(.4+l),hurt*smoothstep(.12,.8,r));c=pow(max(c,0.),vec3(1./2.2));c+=(h(u*vec2(931.,617.))-.5)*.032*grain*(1.-l*.5);gl_FragColor=vec4(c*(1.-fade),1.);}`, this.fin);
		this.fq = new THREE.Scene();
	}
	size(w, h, q) { const s = Math.min(devicePixelRatio || 1, q > 1 ? 2 : q ? 1.25 : 1) * (q ? 1 : .72) * this.scale; if (this.W === w && this.H === h && this.S === s) return; Object.assign(this, { W: w, H: h, S: s }); this.r.setPixelRatio(s); this.r.setSize(w, h, false); const W = Math.round(w * s), H = Math.round(h * s), o = { type: THREE.HalfFloatType, depthBuffer: false }; this.rt?.dispose(); this.bl?.forEach(b => b.dispose()); this.rt = new THREE.WebGLRenderTarget(W, H, { type: THREE.HalfFloatType, samples: q ? 4 : 0 }); this.bl = []; for (let i = 1; i <= 5; i++) this.bl.push(new THREE.WebGLRenderTarget(Math.max(2, W >> i), Math.max(2, H >> i), o)); this.cam.aspect = this.handCam.aspect = w / h; this.cam.updateProjectionMatrix(); this.handCam.updateProjectionMatrix(); this.fin.asp.value = w / h; }
	pass(q, to, clear = true) { this.fq.children.length = 0; this.fq.add(q); this.r.setRenderTarget(to); if (clear) this.r.clear(); this.r.render(this.fq, this.flat); }
	draw(dt, hands) {
		U.uTime.value += dt; const r = this.r, p = U.uPow.value; p.x += (this.level.x - p.x) * Math.min(1, dt * 14); p.y += (this.level.y - p.y) * Math.min(1, dt * 14); p.z = this.level.z + this.lightning * 9; this.boltU.value = this.lightning;
		for (const c of this.cones || []) c.m.uniforms.k.value = c.circuit === 1 ? p.x : p.y;
		for (const m of cache.values()) if (m.uniforms.uGlow.value > 0) m.uniforms.uGlowOn.value = Math.max(p.x, .0);
		r.setRenderTarget(this.rt); r.setClearColor(0x020305, 1); r.clear(); r.render(this.scene, this.cam); if (hands) { const c = this.cam, h = this.hands; h.position.copy(c.position); h.quaternion.copy(c.quaternion); this.handCam.position.copy(c.position); this.handCam.quaternion.copy(c.quaternion); r.clearDepth(); r.render(this.hands, this.handCam); }
		this.post();
	}
	post() {
		let src = this.rt; const D = this.qDown.material.uniforms, P = this.qUp.material.uniforms; this.bl.forEach((b, i) => { D.t.value = src.texture; D.px.value.set(.5 / b.width, .5 / b.height); D.first.value = i ? 0 : 1; this.pass(this.qDown, b); src = b; });
		for (let i = this.bl.length - 1; i > 0; i--) { P.t.value = this.bl[i].texture; P.px.value.set(1 / this.bl[i].width, 1 / this.bl[i].height); this.pass(this.qUp, this.bl[i - 1], false); }
		const F = this.fin; F.b.value = null; F.t.value = this.rt.texture; F.b.value = this.bl[0].texture; F.noir.value = this.noir; F.hurt.value = this.hurt; F.fade.value = this.fade; this.pass(this.qFin, null);
	}
}
function cloneSkinned(src) { // shares geometry, gives each copy its own bones
	const map = new Map(), out = src.clone(true), a = [], b = []; src.traverse(o => a.push(o)); out.traverse(o => b.push(o)); a.forEach((o, i) => map.set(o, b[i]));
	b.forEach((o, i) => { if (o.isSkinnedMesh) { const s = a[i].skeleton; o.skeleton = new THREE.Skeleton(s.bones.map(x => map.get(x)), s.boneInverses); o.bindMatrix.copy(a[i].bindMatrix); o.bindMatrixInverse.copy(a[i].bindMatrixInverse); } }); return out;
}
let bg, bm; function beamGeo() { if (!bg) { bg = new THREE.CylinderGeometry(.03, 1.5, 4.6, 28, 1, true); bg.translate(0, -2.3, 0); bg.rotateX(-Math.PI / 2); } return bg; }
function beamMat() { return bm ||= new THREE.ShaderMaterial({ transparent: true, depthWrite: false, side: THREE.DoubleSide, blending: THREE.AdditiveBlending, vertexShader: 'varying vec3 n,w; varying float d; void main(){d=-position.z/4.6;d=abs(d);n=normalize(mat3(modelMatrix)*normal);vec4 q=modelMatrix*vec4(position,1.);w=q.xyz;gl_Position=projectionMatrix*viewMatrix*q;}', fragmentShader: 'varying vec3 n,w; varying float d; void main(){float f=abs(dot(normalize(cameraPosition-w),n));gl_FragColor=vec4(vec3(1.,.86,.62)*pow(f,2.)*pow(1.-d,2.2)*.13,1.);}' }); }
export { THREE };
