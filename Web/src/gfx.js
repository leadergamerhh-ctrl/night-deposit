// The picture: one lit surface shader for everything, a wet-street mirror, air that glows around lamps, and the film finish.
import * as THREE from 'three';
export { THREE };
const V3 = THREE.Vector3, V4 = THREE.Vector4;
export const at = (x, y, h = 0) => new V3(x, h, -y), put = (v, x, y, h = 0) => v.set(x, h, -y); // rules (x, y) to screen space
export const LAMPS = 10, LIVE = 8;
export const ROOM = (x, y, h = 1) => y < 0 || y > 11 || x < -4.35 || x > 4.35 || h > 3.7 ? 0 : y < 6.74 ? 1 : x < 0 ? 2 : 3;

const list = n => ({ value: Array.from({ length: n }, () => new V4()) });
export const U = { // shared by every surface
	uTime: { value: 0 }, uPow: { value: new V3(1, 1, 1) }, uTown: { value: new V3(1, 1, 1) }, // shop lamps, back lamps, night | street lamps, neon, sky
	uLamp: list(LAMPS), uLampC: list(LAMPS),          // fixed lamps near the eye: place, room | colour, reach
	uL: list(LIVE), uLd: list(LIVE), uLc: list(LIVE), // moving lights: place, reach | direction, cone (-1 all round) | colour, room (-1 anywhere)
	uDoor: { value: new V4() }, uFog: { value: .010 }, uFogC: { value: new V3(.012, .013, .019) }, uRain: { value: 1 }, uMirror: { value: null }, uMirrorM: { value: new THREE.Matrix4() }, uWet: { value: 1 }, uCar: { value: new THREE.Vector4() }, uRim: { value: .5 }
};
const COMMON = /* glsl */`
uniform vec3 uPow, uTown, uFogC; uniform vec4 uDoor; uniform float uTime, uFog, uRain; uniform vec4 uLamp[${LAMPS}], uLampC[${LAMPS}]; uniform vec4 uL[${LIVE}], uLd[${LIVE}], uLc[${LIVE}];
const vec3 SHOP = vec3(1.0, .64, .33), BACK = vec3(1.0, .60, .30), NIGHT = vec3(.42, .60, 1.0), SODIUM = vec3(1.0, .53, .22), NEON = vec3(1.0, .045, .05);
float room(vec3 p) { float y = -p.z; if (y < 0. || y > 11. || abs(p.x) > 4.35 || p.y > 3.7) return 0.; return y < 6.74 ? 1. : (p.x < 0. ? 2. : 3.); }
// Light does not pass a wall, but it does pass an open door, and some of it passes the shop window.
float passes(float a, float b) { if (a < -.5 || abs(a - b) < .1) return 1.; float lo = min(a, b), s = a + b; if (lo < .5) return s < 1.5 ? .3 + .7 * uDoor.w : 0.; return s < 3.1 ? uDoor.x : s < 4.1 ? uDoor.y : uDoor.z; }
float h21(vec2 p) { p = fract(p * vec2(123.34, 456.21)); p += dot(p, p + 45.32); return fract(p.x * p.y); }
float n21(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3. - 2. * f); return mix(mix(h21(i), h21(i + vec2(1, 0)), f.x), mix(h21(i + vec2(0, 1)), h21(i + vec2(1, 1)), f.x), f.y); }
float ggx(float nh, float a) { float a2 = a * a, d = nh * nh * (a2 - 1.) + 1.; return a2 / (3.1416 * d * d + 1e-5); }
`;
const VERT = /* glsl */`
#include <common>
#include <skinning_pars_vertex>
#ifdef BAKED
attribute vec4 lit; attribute vec2 tuv; uniform float uTuv;
#endif
#ifdef PALETTE
attribute float pal; uniform vec4 uPal[32]; varying vec4 vC; varying float vM;
#endif
#ifdef GEAR
attribute vec4 color;
#ifndef USE_UV1
attribute vec2 uv1;
#endif
varying vec3 vK; varying vec2 vG; uniform float uGrain;
#endif
varying vec3 vP, vN, vO; varying vec4 vB; varying vec2 vU;
void main() {
	vec3 transformed = position; vec3 objectNormal = normal; vO = position;
	#ifdef USE_SKINNING
	#include <skinbase_vertex>
	#include <skinnormal_vertex>
	#include <skinning_vertex>
	#endif
	mat4 M = modelMatrix;
	#ifdef USE_INSTANCING
	M = M * instanceMatrix;
	#endif
	vec4 w = M * vec4(transformed, 1.); vP = w.xyz; vN = mat3(M) * objectNormal; vN = dot(vN, vN) > 1e-8 ? normalize(vN) : vec3(0., 0., 1.);
	#ifdef PALETTE
	vC = uPal[int(pal + .5)]; vM = step(1., vC.w); vC.w = fract(vC.w);
	#endif
	#ifdef BAKED
	vB = vec4(lit.rgb * lit.rgb * 2.2, 1.); vU = tuv * uTuv;
	#else
	vB = vec4(0.); vU = vec2(0.);
	#endif
	#ifdef GEAR
	vK = color.rgb; vG = uv1 * uGrain; vU = uv;
	#endif
	gl_Position = projectionMatrix * viewMatrix * w;
}`;
const FRAG = COMMON + /* glsl */`
uniform vec3 uColor; uniform float uRough, uMetal, uGlow, uAlpha, uGlowOn, uAmb, uShine, uRim, uWet, uHot; uniform sampler2D uMap, uNor, uRgh, uMirror; uniform mat4 uMirrorM;
varying vec3 vP, vN, vO; varying vec4 vB; varying vec2 vU;
#ifdef PALETTE
varying vec4 vC; varying float vM;
#endif
#ifdef GEAR
varying vec3 vK; varying vec2 vG; uniform float uBump;
#endif
vec3 bump(vec3 n, vec2 uv, vec3 m) { vec3 a = dFdx(vP), b = dFdy(vP); vec2 c = dFdx(uv), d = dFdy(uv); vec3 p = cross(b, n), q = cross(n, a); vec3 T = p * c.x + q * d.x, B = p * c.y + q * d.y; float k = inversesqrt(max(max(dot(T, T), dot(B, B)), 1e-12)); return normalize(mat3(T * k, B * k, n) * m); }
#ifdef WET
vec2 rings(vec2 p) { vec2 g = vec2(0.); for (int k = 0; k < 2; k++) { vec2 q = p * (2.6 + float(k) * 1.9) + float(k) * 17.3, i = floor(q); float a = h21(i + float(k) * 3.7), T = uTime * (.9 + a * .5) + a * 9., e = floor(T), l = fract(T); vec2 d = q - i - .3 - .4 * vec2(h21(i + e), h21(i - e * 1.3)); float r = length(d), x = r - l * .55; g += d / (r + 1e-3) * sin(x * 42.) * exp(-x * x * 170.) * (1. - l) * step(.35, h21(i + e * 1.7)); } return g; }
#endif
void main() {
	vec3 V = normalize(cameraPosition - vP), N = normalize(vN + vec3(1e-6)); if (dot(N, V) < 0. && !gl_FrontFacing) N = -N;
	#ifdef PALETTE
	vec3 col = vC.rgb; float r = max(vC.w, .1), metal = vM; col *= .9 + .2 * n21(vO.xy * 240.) + .10 * (n21(vO.xy * 38. + vO.z * 31.) - .5);
	#else
	vec3 col = uColor; float r = uRough, metal = uMetal;
	#endif
	#ifdef TEXTURED
	col *= pow(texture2D(uMap, vU).rgb, vec3(2.2)); r = clamp(texture2D(uRgh, vU).g, .12, 1.); N = bump(N, vU, texture2D(uNor, vU).xyz * 2. - 1.);
	#endif
	#ifdef GEAR
	#ifdef WOODEN
	col = pow(texture2D(uMap, vG).rgb, vec3(2.2)) * vK; r = texture2D(uRgh, vG).g; metal = 0.;
	#else
	col = pow(texture2D(uMap, vU).rgb, vec3(2.2)) * vK; vec3 orm = texture2D(uRgh, vU).rgb; r = orm.g; metal = orm.b;
	#endif
	r = max(r, .13); vec3 gn = texture2D(uNor, vG).xyz * 2. - 1.; N = bump(N, vG, normalize(vec3(gn.xy * uBump, gn.z)));
	#endif
	float here = room(vP), pud = 0.;
	#ifdef WET
	vec3 flatN = normalize(vN); if (here < .5) { pud = smoothstep(.46, .60, n21(vP.xz * .31 + 3.) * .62 + n21(vP.xz * 1.13) * .26 + .10 * n21(vP.xz * 4.7)) * step(.9, flatN.y) * uWet; vec2 g = rings(vP.xz) * uRain * pud; N = normalize(mix(N, normalize(vec3(g.x * .5, 1., g.y * .5)), pud * .94)); col *= mix(1., .42, max(pud, uWet * .55)); r = mix(r * mix(1., .62, uWet), .05, pud); }
	#endif
	#ifndef BAKED
	col = min(col, vec3(.40)); // white paint in the hand must not outshine the lamps
	#endif
	float nv = max(dot(N, V), .04), a = max(r * r, .012); vec3 F0 = mix(vec3(.04), col, metal), dif = col * (1. - metal * .85), light = vec3(0.), spec = vec3(0.);
	#if defined(BAKED) && defined(STREET)
	light = SODIUM * vB.r * uTown.x + NEON * vB.g * uTown.y + NIGHT * vB.b * uTown.z;
	#elif defined(BAKED)
	light = SHOP * vB.r * uPow.x + BACK * vB.g * uPow.y + NIGHT * vB.b * uPow.z;
	#else
	light = here < .5 ? NIGHT * (.030 + .022 * N.y) * uTown.z + SODIUM * .016 * uTown.x : vec3(uAmb) * (here < 1.5 ? SHOP * uPow.x : BACK * uPow.y) + NIGHT * .014 * uPow.z;
	#endif
	float eye = length(cameraPosition - vP); light += vec3(.0085, .0115, .019) * (.65 + .35 * N.y) + vec3(.020, .021, .026) * max(dot(N, V), 0.) / (1. + eye * eye * .55); // eyes used to the dark
	for (int i = 0; i < ${LAMPS}; i++) {
		float reach = uLampC[i].w; if (reach <= 0.) continue;
		vec3 d = uLamp[i].xyz - vP; float q = dot(d, d); if (q > reach * reach) continue; vec3 l = d * inversesqrt(q), h = normalize(l + V); float nl = max(dot(N, l), 0.);
		#ifdef BAKED
		float vis = clamp((vB.r + vB.g) * 6., 0., 1.) * passes(uLamp[i].w, here);
		#else
		float e = 1. - q / (reach * reach), vis = passes(uLamp[i].w, here) * (uLamp[i].w > .5 ? smoothstep(.2, .34, l.y) : 1.) * e * e; light += uLampC[i].rgb * vis * (nl * .85 + .15) * 1.7 / (q + .25);
		#endif
		spec += (F0 + (1. - F0) * pow(1. - max(dot(h, V), 0.), 5.)) * min(ggx(max(dot(N, h), 0.), a), 90.) * nl * vis * uLampC[i].rgb * .42 / (q + .3);
	}
	for (int i = 0; i < LIVE_N; i++) {
		if (uL[i].w <= 0.) continue; vec3 d = uL[i].xyz - vP; float q = dot(d, d), len = sqrt(q); if (len > uL[i].w) continue; vec3 l = d / len, h = normalize(l + V);
		float cone = uLd[i].w < -.5 ? 1. : smoothstep(uLd[i].w, mix(uLd[i].w, 1., .45), dot(-l, uLd[i].xyz)), edge = 1. - len / uL[i].w, k = cone * edge * edge * passes(uLc[i].w, here) / (q + .35), nl = max(dot(N, l), 0.);
		light += uLc[i].rgb * k * nl; spec += (F0 + (1. - F0) * pow(1. - max(dot(h, V), 0.), 5.)) * min(ggx(max(dot(N, h), 0.), a), 60.) * nl * k * uLc[i].rgb * .3;
	}
	vec3 R = reflect(-V, N); float fre = pow(1. - nv, 5.); // a dim echo of the surroundings keeps metal and lacquer alive
	vec3 echo = here < .5 ? mix(SODIUM * .035 * uTown.x, NIGHT * .03, smoothstep(-.1, .5, R.y)) * (.5 + .9 * n21(R.xz * 5. + R.y * 3.)) + NEON * .03 * uTown.y * smoothstep(.55, .95, n21(R.xz * 2.7)) : SHOP * .01 * uPow.x;
	#ifdef GEAR
	float win = smoothstep(.12, .02, abs(R.x * .8 + R.z * .6 - .2)) * smoothstep(-.1, .5, R.y) + .6 * smoothstep(.10, .0, abs(R.x * .5 - R.z * .85 + .3)) * smoothstep(-.4, .3, R.y); echo = echo * 2.4 + (light * 1.6 + vec3(.02)) * win * (1. - r); // a window and a lamp to shine in polished steel
	#endif
	spec += (F0 + (1. - F0) * fre * (1. - r)) * (light * 1.1 + echo) * (.35 + .65 * smoothstep(-.4, .9, R.y)) * mix(1.4, .25, r);
	#ifdef BAKED
	spec = min(spec, vec3(.42));
	#else
	#ifdef GEAR
	spec *= mix(1., here < .5 ? .7 : .22, metal); // under the shop's lamps blued steel stays dark
	#endif
	spec = min(spec, vec3(.12 + uShine * metal)); light += (light + vec3(.01)) * uRim * pow(1. - nv, 3.); // an edge of light so people read against the dark
	#endif
	#ifdef PALETTE
	vec3 c = dif * light + spec + col * uHot;
	#else
	vec3 c = dif * light + spec + uColor * uGlow * uGlowOn + uColor * uHot;
	#endif
	#ifdef WET
	if (here < .5 && uWet > .01) {
		vec4 m = uMirrorM * vec4(vP, 1.); vec2 s = m.xy / m.w; float far = clamp(eye / 26., .12, 1.); vec2 off = N.xz * mix(.10, .035, pud) * mix(1.4, .6, far); float smear = mix(.085, .010, pud) * mix(1., .55, far); vec3 e = vec3(0.); float j = h21(gl_FragCoord.xy + uTime) - .5;
		for (int i = 0; i < 5; i++) e += min(texture2D(uMirror, s + off + vec2(j * .004, (float(i) - 2. + j) * smear)).rgb, vec3(6.)); e *= .2;
		float f = mix(.05, .95, pow(1. - max(dot(flatN, V), 0.), 2.6)) * mix(.42, 1., pud) * step(.9, flatN.y) * uWet; c = c * (1. - f * .7) + e * f;
	}
	#endif
	c = mix(uFogC * (here < .5 ? 1. : .3 + .5 * uPow.x), c, exp(-uFog * eye));
	if (!(c.r + c.g + c.b < 1e4)) c = vec3(0.); gl_FragColor = vec4(c, uAlpha);
}`;

export const quality = { live: 8 };
const TEX = {}, cache = new Map();
export function texture(name, kind) { const key = name + kind; if (TEX[key]) return TEX[key]; const t = new THREE.TextureLoader().load(`data/T_${name}_${kind}.jpg`); t.wrapS = t.wrapT = THREE.RepeatWrapping; t.anisotropy = 8; return TEX[key] = t; }
const WETS = /^(Asphalt|Sidewalk|Gr[A-Z]?.*(Asphalt|Walk|Paving|Cobble|Road|Slab|Concrete)|Cobble|Ground.*)/;
export function surface(name, d, opt = {}) { // d: colour c, roughness r, metal m, glow g, alpha a, texture set tex
	const key = name + JSON.stringify(opt); if (cache.has(key)) return cache.get(key); const wet = opt.street && (d.wet || WETS.test(name)), a = d.a ?? 1;
	const m = new THREE.ShaderMaterial({ vertexShader: VERT, fragmentShader: FRAG, transparent: a < 1, depthWrite: a >= 1, side: opt.two || a < 1 ? THREE.DoubleSide : THREE.FrontSide,
		defines: { LIVE_N: quality.live, ...(opt.baked ? { BAKED: 1 } : {}), ...(opt.street ? { STREET: 1 } : {}), ...(wet ? { WET: 1 } : {}), ...(opt.palette ? { PALETTE: 1 } : {}), ...(d.tex && opt.baked !== undefined ? { TEXTURED: 1 } : {}) },
		uniforms: { ...U, uColor: { value: new V3(...(d.c || [1, 1, 1])) }, uRough: { value: d.r ?? .8 }, uMetal: { value: d.m ?? 0 }, uGlow: { value: Math.min(d.g || 0, opt.street ? 14 : 9) }, uAlpha: { value: a }, uAmb: { value: opt.amb ?? .05 }, uShine: { value: opt.shine ?? .3 }, uRim: { value: opt.rim ?? 0 }, uHot: { value: 0 },
			uGlowOn: { value: 1 }, uTuv: { value: 32767 / 1500 }, uMap: { value: d.tex && texture(d.tex, 'C') }, uNor: { value: d.tex && texture(d.tex, 'N') }, uRgh: { value: d.tex && texture(d.tex, 'R') }, ...(opt.palette ? { uPal: { value: opt.pal } } : {}) } });
	m.name = name; if (!opt.once) cache.set(key, m); return m;
}
// Guns, gloves and tools of Web/data/arsenal.glb and crew.glb: palette pictures, baked shade in the corners, fine grain in the second UV set.
export function gearSurfaces(meta, dir = 'data/') {
	const L = new THREE.TextureLoader(), tile = n => { const t = L.load(dir + 'arsenal_' + n + '.jpg'); t.wrapS = t.wrapT = THREE.RepeatWrapping; t.anisotropy = 8; return t; }, data = i => { const d = new Uint8Array(1024).fill(255); meta.palette.forEach((r, k) => d.set(i ? [255, r[4], r[5], 255] : [r[1], r[2], r[3], 255], k * 4)); const t = new THREE.DataTexture(d, 16, 16, THREE.RGBAFormat); t.needsUpdate = true; return t; };
	const map = data(0), orm = data(1), out = { map, index: Object.fromEntries(meta.palette.map((r, i) => [r[0], i])) }, g = meta.grain, T = { walnut_C: tile('walnut_C'), walnut_N: tile('walnut_N'), walnut_R: tile('walnut_R'), steel: tile('steel_N'), twill: tile('twill_N'), leather: tile('leather_N') };
	const make = (name, C, N, R, grain, bump, opt = {}) => { const m = surface('Gear_' + name, {}, { ...opt, once: true }); Object.assign(m.defines, { GEAR: 1 }, name === 'wood' ? { WOODEN: 1 } : {}); const u = m.uniforms; u.uMap.value = C; u.uNor.value = N; u.uRgh.value = R; u.uGrain = { value: 4 / grain }; u.uBump = { value: bump }; u.uShine.value = opt.shine ?? 1.1; return m; };
	out.make = make; out.hard = make('hard', map, T.steel, orm, g.steel, .13); out.wood = make('wood', T.walnut_C, T.walnut_N, T.walnut_R, g.walnut, .5); out.leather = make('leather', map, T.leather, orm, g.leather, .4); out.cloth = make('cloth', map, T.twill, orm, g.twill, .8, { rim: .3 }); out.T = T; out.orm = orm;
	out.people = (colours = {}) => { const d = map.image.data.slice(); for (const k in colours) if (k in out.index) d.set(colours[k], out.index[k] * 4); const t = new THREE.DataTexture(d, 16, 16, THREE.RGBAFormat); t.needsUpdate = true; return make('people', t, T.twill, orm, g.twill, .7, { rim: .55, shine: .4, amb: .06 }); };
	out.dress = o => o.traverse(m => { if (m.isMesh) { m.material = out[m.material.name] && typeof out[m.material.name] !== 'function' ? out[m.material.name] : out.hard; m.frustumCulled = false; } }); return out;
}
export const surfaces = () => cache.values();
export function meshes(meta, bin, groups, opt) { // see Web/packer.py for the layout
	const out = new THREE.Group();
	for (const g of groups) {
		const b = new THREE.InterleavedBuffer(new Int16Array(bin, g.v, g.nv * 10), 10), b8 = new THREE.InterleavedBuffer(new Int8Array(bin, g.v, g.nv * 20), 20), bu = new THREE.InterleavedBuffer(new Uint8Array(bin, g.v, g.nv * 20), 20), geo = new THREE.BufferGeometry();
		geo.setAttribute('position', new THREE.InterleavedBufferAttribute(b, 3, 0, true)); geo.setAttribute('normal', new THREE.InterleavedBufferAttribute(b8, 3, 8, true));
		geo.setAttribute('lit', new THREE.InterleavedBufferAttribute(bu, 4, 12, true)); geo.setAttribute('tuv', new THREE.InterleavedBufferAttribute(b, 2, 8, true));
		geo.setIndex(new THREE.BufferAttribute(g.wide ? new Uint32Array(bin, g.i, g.ni) : new Uint16Array(bin, g.i, g.ni), 1));
		const d = meta.materials[g.m], m = new THREE.Mesh(geo, surface(g.m, d, opt)); m.name = g.m; m.frustumCulled = !!opt.cull; if (opt.cull) geo.computeBoundingSphere(); if ((d.a ?? 1) < 1) m.renderOrder = 5; out.add(m);
	}
	return out;
}
export const sized = (o, meta) => { o.scale.setScalar(32767 / meta.scale); return o; };
export async function get(url, say = () => {}) { // real progress, for slow lines
	const r = await fetch(url); if (!r.ok) throw new Error(url + ' ' + r.status); const rd = r.body.getReader(), parts = []; let n = 0;
	for (;;) { const { done, value } = await rd.read(); if (done) break; parts.push(value); n += value.length; say(n); }
	const all = new Uint8Array(n); n = 0; for (const p of parts) { all.set(p, n); n += p.length; } return all.buffer;
}

// Moving lights. Lasting ones are offered every frame, flashes live on their own; the eight that matter most are drawn.
export const lights = {
	flashes: Array.from({ length: 12 }, () => ({ t: 0, T: 1, p: new V3(), c: new V3(), reach: 9, room: -1 })), offers: Array.from({ length: 48 }, () => ({ w: 0, p: new V3(), d: new V3(), cone: -1, c: new V3(), reach: 0, room: -1 })), n: 0, at: 0, dim: 1, order: [],
	begin() { this.n = 0; },
	offer(p, c, k, reach, room = -1, dir = null, cone = -1) { if (this.n >= 48) return; const o = this.offers[this.n++]; o.p.copy(p); o.c.set(c[0] * k, c[1] * k, c[2] * k); o.reach = reach; o.room = room; o.cone = cone; if (dir) o.d.copy(dir); },
	flash(p, c, T = .07, reach = 11, room = -1) { const f = this.flashes[this.at = (this.at + 1) % 12]; f.p.copy(p); f.c.set(...c); f.t = f.T = T; f.reach = reach; f.room = room; },
	end(dt, eye) {
		for (const f of this.flashes) if (f.t > 0) { this.offer(f.p, [f.c.x, f.c.y, f.c.z], f.t / f.T * this.dim, f.reach, f.room); f.t -= dt; }
		const A = this.order; A.length = 0; for (let i = 0; i < this.n; i++) { const o = this.offers[i], d = o.p.distanceToSquared(eye); o.w = (o.c.x + o.c.y + o.c.z) * o.reach / (d + 12); A.push(o); } A.sort((a, b) => b.w - a.w);
		for (let i = 0; i < LIVE; i++) { const o = A[i], L = U.uL.value[i]; if (!o || i >= quality.live) { L.w = 0; continue; } L.set(o.p.x, o.p.y, o.p.z, o.reach); U.uLd.value[i].set(o.d.x, o.d.y, o.d.z, o.cone); U.uLc.value[i].set(o.c.x, o.c.y, o.c.z, o.room); }
	}
};
// Fixed lamps: the nearest ten to the eye, faded so none of them pops in.
export const lamps = {
	all: [], order: [],
	add(x, y, h, c, reach, room, gate) { this.all.push({ p: at(x, y, h), c, reach, room, gate, d: 0, on: 1 }); },
	update(eye, fwd) {
		const A = this.order; A.length = 0; for (const l of this.all) { const dx = l.p.x - eye.x, dy = l.p.y - eye.y, dz = l.p.z - eye.z, d = Math.sqrt(dx * dx + dy * dy + dz * dz); l.d = d - (fwd ? (dx * fwd.x + dz * fwd.z) * .45 : 0) + (l.room && ROOM(eye.x, -eye.z) === 0 ? 14 : 0) - l.reach * .3; A.push(l); } A.sort((a, b) => a.d - b.d); const edge = A[LAMPS]?.d ?? 1e9;
		for (let i = 0; i < LAMPS; i++) { const l = A[i], P = U.uLamp.value[i], C = U.uLampC.value[i]; if (!l) { C.w = 0; continue; } const k = Math.min(1, Math.max(0, (edge - l.d) * .4)) * (l.gate ? l.gate() : 1) * l.on; P.set(l.p.x, l.p.y, l.p.z, l.room); C.set(l.c[0] * k, l.c[1] * k, l.c[2] * k, k > .004 ? l.reach : 0); }
	}
};

const D0 = .06; // the gun in your hands uses this first slice of the depth range, so it never cuts into a wall
export class View {
	constructor(canvas) {
		const r = this.r = new THREE.WebGLRenderer({ canvas, antialias: false, powerPreference: 'high-performance' }); r.autoClear = false; r.toneMapping = THREE.NoToneMapping; r.outputColorSpace = THREE.LinearSRGBColorSpace; r.info.autoReset = false; r.shadowMap.enabled = false;
		this.scene = new THREE.Scene(); this.hands = new THREE.Scene(); this.scene.matrixWorldAutoUpdate = true; this.cam = new THREE.PerspectiveCamera(74, 1, .05, 320); this.handCam = new THREE.PerspectiveCamera(54, 1, .01, 6); this.mirror = new THREE.PerspectiveCamera(74, 1, .1, 200); this.road = .055;
		Object.assign(this, { scale: 1, noir: 0, hurt: 0, fade: 0, mask: 0, bars: 0, rush: 0, focus: 0, exp: 7.5, handsOn: true, calls: 0, tris: 0 }); this.finish();
	}
	finish() {
		const q = new THREE.PlaneGeometry(2, 2), quad = (f, u) => { const m = new THREE.Mesh(q, new THREE.ShaderMaterial({ depthTest: false, depthWrite: false, uniforms: u, vertexShader: 'varying vec2 u; void main(){u=uv;gl_Position=vec4(position.xy,0.,1.);}', fragmentShader: f })); m.frustumCulled = false; return m; }, T = () => ({ value: null });
		this.flat = new THREE.OrthographicCamera(); this.fq = new THREE.Scene();
		this.qDown = quad('varying vec2 u; uniform sampler2D t; uniform vec2 px; uniform float first; void main(){vec3 c=vec3(0.);for(int i=0;i<4;i++){vec2 o=vec2(float(i%2)*2.-1.,float(i/2)*2.-1.);vec3 s=min(texture2D(t,u+o*px).rgb,vec3(12.));if(first>.5){float l=max(s.r,max(s.g,s.b));s*=smoothstep(.55,1.6,l)/(1.+l*.12);}c+=s;}gl_FragColor=vec4(c*.25,1.);}', { t: T(), px: { value: new THREE.Vector2() }, first: { value: 0 } });
		this.qUp = quad('varying vec2 u; uniform sampler2D t; uniform vec2 px; void main(){vec3 c=texture2D(t,u).rgb*4.;for(int i=0;i<4;i++){vec2 o=vec2(float(i%2)*2.-1.,float(i/2)*2.-1.);c+=texture2D(t,u+o*px).rgb*2.+texture2D(t,u+vec2(o.x*(i<2?1.:0.),o.y*(i<2?0.:1.))*px*2.).rgb;}gl_FragColor=vec4(c/16.,1.);}', { t: T(), px: { value: new THREE.Vector2() } }); this.qUp.material.blending = THREE.AdditiveBlending; this.qUp.material.transparent = true;
		// Air: how much each lamp lights the mist along the view ray, worked out exactly, plus soft contact shadow in the alpha channel. thick: rainy street, dry room, moving lights. The sum bends so that mist never hides what stands in it.
		this.air = { z: T(), inv: { value: new THREE.Matrix4() }, eye: { value: new V3() }, nf: { value: new THREE.Vector2() }, px: { value: new THREE.Vector2() }, thick: { value: new V3(.018, .0020, .00015) }, ao: { value: 1 }, asp: { value: new THREE.Vector2() }, uLamp: U.uLamp, uLampC: U.uLampC, uL: U.uL, uLc: U.uLc, uLd: U.uLd, uTime: U.uTime };
		this.qAir = quad(`varying vec2 u; uniform sampler2D z; uniform mat4 inv; uniform vec3 eye; uniform vec2 nf,px,asp; uniform vec3 thick;uniform float ao,uTime; uniform vec4 uLamp[${LAMPS}],uLampC[${LAMPS}],uL[${LIVE}],uLc[${LIVE}],uLd[${LIVE}];
		float h(vec2 p){return fract(sin(dot(p,vec2(12.99,78.23)))*43758.5);} float lin(float d){d=(d-${D0})/${1 - D0};return d<0.?.4:nf.x*nf.y/(nf.y-d*(nf.y-nf.x));}
		float room(vec3 p){float y=-p.z;return y<0.||y>11.||abs(p.x)>4.35||p.y>3.7?0.:y<6.74?1.:p.x<0.?2.:3.;}
		float along(vec3 o,vec3 r,float L,vec3 p){vec3 q=o-p;float b=dot(q,r),c=sqrt(max(dot(q,q)-b*b,1e-3)+.02);return (atan((L+b)/c)-atan(b/c))/c;}
		void main(){vec4 f=inv*vec4(u*2.-1.,1.,1.);vec3 ray=f.xyz/f.w-eye;float k=length(ray);ray/=k;float dz=lin(texture2D(z,u).r),far=k/nf.y,L=dz*far;vec3 a=vec3(0.);float here=room(eye);
		for(int i=0;i<${LAMPS};i++){float R=uLampC[i].w;if(R<=0.)continue;float w=uLamp[i].w;a+=uLampC[i].rgb*min(along(eye,ray,L,uLamp[i].xyz),14.)*(w<.5?thick.x:abs(w-here)<.1?thick.y:thick.y*.25);}
		for(int i=0;i<${LIVE};i++){if(uL[i].w<=0.||uLd[i].w>-.5)continue;a+=uLc[i].rgb*min(along(eye,ray,L,uL[i].xyz),6.)*thick.z;}
		a/=1.+max(a.r,max(a.g,a.b))*2.5;
		float o=1.;if(ao>.01&&dz>.6&&dz<60.){float s=0.,n=0.,rot=h(gl_FragCoord.xy)*6.28,rad=clamp(.42/dz,.004,.09);for(int i=0;i<9;i++){float g=rot+float(i)*2.4,e=sqrt((float(i)+.6)/9.);vec2 d=vec2(cos(g)/asp.x,sin(g))*rad*e;float q=lin(texture2D(z,u+d).r),x=dz-q,m=lin(texture2D(z,u-d).r);float bend=q+m-2.*dz;s+=step(.02*dz*.35,-bend*.5)*smoothstep(1.1,.15,abs(x));n+=1.;}o=1.-ao*s/n*.95;}
		gl_FragColor=vec4(a,o);}`, this.air);
		this.fin = { t: T(), b: T(), a: T(), uTime: U.uTime, noir: { value: 0 }, hurt: { value: 0 }, fade: { value: 0 }, focus: { value: 0 }, exp: { value: 7.5 }, asp: { value: 1 }, grain: { value: 1 }, heat: { value: 0 }, mask: { value: 0 }, bars: { value: 0 }, rush: { value: 0 }, apx: { value: new THREE.Vector2() }, airOn: { value: 1 }, wetEye: { value: 0 } };
		this.qFin = quad(`varying vec2 u; uniform sampler2D t,b,a; uniform float uTime,noir,hurt,fade,focus,exp,asp,grain,heat,mask,bars,rush,airOn,wetEye; uniform vec2 apx; float h(vec2 p){return fract(sin(dot(p,vec2(12.99,78.23))+uTime*7.)*43758.5);}
		vec3 aces(vec3 x){return clamp(x*(2.51*x+.03)/(x*(2.43*x+.59)+.14),0.,1.);}
		float hole(vec2 p){p.x=abs(p.x)-.335;p.x*=.92;p.y+=p.x*.16;vec2 q=abs(p)/vec2(.245,.150);return pow(pow(q.x,2.5)+pow(q.y,2.2),.42)-1.;}
		void main(){vec2 d=(u-.5)*vec2(asp,1.);float r=length(d);vec2 w=u;
		if(wetEye>.01)for(int k=0;k<2;k++){float s=5.+float(k)*4.;vec2 g=vec2(u.x*asp,u.y)*s,i=floor(g);float n=fract(sin(dot(i,vec2(41.3,289.1)))*43758.5),l=fract(uTime*.09+n*7.);vec2 c=g-i-.25-.5*vec2(n,fract(n*17.)+.4*(1.-l)-.2);float R=.13*n*smoothstep(1.,.55,l)*step(.72,n);if(R>.004)w-=c*(1.-smoothstep(R*.4,R,length(c)))*.10*wetEye;}
		vec2 ca=(w-.5)*r*(.0030+hurt*.012+rush*.006);vec3 c=vec3(texture2D(t,w+ca).r,texture2D(t,w).g,texture2D(t,w-ca).b);
		if(focus>.01){vec3 s=vec3(0.);for(int i=0;i<8;i++){float g=float(i)*.785;s+=texture2D(t,w+vec2(cos(g),sin(g)*asp)*.0065*focus).rgb;}c=mix(c,s/8.,focus*smoothstep(.22,.5,r));}
		if(rush>.01){vec3 s=c;for(int i=1;i<7;i++)s+=min(texture2D(t,w-(w-.5)*float(i)*.012*rush).rgb,vec3(8.));c=mix(c,s/7.,smoothstep(.16,.6,r)*rush);}
		if(airOn>.5){vec4 s=(texture2D(a,w+apx*vec2(.5,.25))+texture2D(a,w+apx*vec2(-.25,.5))+texture2D(a,w+apx*vec2(-.5,-.25))+texture2D(a,w+apx*vec2(.25,-.5)))*.25;c=c*s.a+s.rgb;}
		c=c*exp+texture2D(b,w).rgb*exp*.16;c=aces(c*.8);float l=dot(c,vec3(.3,.59,.11));c=mix(c,mix(vec3(l)*vec3(.90,.98,1.12),c,smoothstep(0.,.35,l)),.35);
		float red=smoothstep(.12,.4,c.r-max(c.g,c.b)*1.35);c=mix(c,mix(vec3(pow(l,1.08)*1.12),vec3(c.r*1.15,c.g*.35,c.b*.35),red),noir);
		c*=1.-smoothstep(.38,1.05,r)*(.62+heat*.2);c=mix(c,vec3(.32,.01,.015)*(.4+l),hurt*smoothstep(.12,.8,r));
		if(mask>.001){float m=mask,S=mix(.36,2.7,smoothstep(.45,1.,m)),y=mix(1.7,.0,smoothstep(0.,.34,m));vec2 p=vec2(d.x,d.y-y)/S;float e=hole(p),x=smoothstep(-.03,.05,e)*smoothstep(1.02,.86,m);float lip=smoothstep(.34,.0,e);vec3 k=vec3(.030,.026,.024)*(.45+.55*h(floor(p*260.)))*(.35+lip*1.6);k+=vec3(.55,.42,.28)*lip*lip*.10;c=mix(c,k,x*step(d.y-y,1.35*S));c*=1.-.35*smoothstep(-.35,.0,e)*smoothstep(1.02,.8,m);}
		c=pow(max(c,0.),vec3(1./2.2));c+=(h(u*vec2(931.,617.))-.5)*.030*grain*(1.-l*.5);c*=1.-fade;c*=step(bars*.115,u.y)*step(u.y,1.-bars*.115);gl_FragColor=vec4(c,1.);}`, this.fin);
	}
	size(w, h, q) {
		const s = Math.min(devicePixelRatio || 1, q > 1 ? 2 : q ? 1.25 : 1) * (q ? 1 : .70) * this.scale; if (w < 2 || h < 2 || this.W === w && this.H === h && this.S === s && this.qual === q) return false; Object.assign(this, { W: w, H: h, S: s, qual: q });
		this.r.setPixelRatio(s); this.r.setSize(w, h, false); const W = Math.max(8, Math.round(w * s)), H = Math.max(8, Math.round(h * s)), o = { type: THREE.HalfFloatType, depthBuffer: false }, half = q > 1 ? 2 : q ? 2 : 3;
		for (const t of [this.rt, this.at, this.mt, ...(this.bl || [])]) { t?.depthTexture?.dispose(); t?.dispose(); }
		this.rt = new THREE.WebGLRenderTarget(W, H, { type: THREE.HalfFloatType, samples: q ? 4 : 0 }); const z = this.rt.depthTexture = new THREE.DepthTexture(W, H, THREE.UnsignedIntType); z.minFilter = z.magFilter = THREE.NearestFilter;
		this.at = new THREE.WebGLRenderTarget(W >> 1, H >> 1, o); this.mt = new THREE.WebGLRenderTarget(Math.max(8, W / half | 0), Math.max(8, H / half | 0), { type: THREE.HalfFloatType }); U.uMirror.value = this.mt.texture;
		this.bl = []; for (let i = 1; i <= 5; i++) this.bl.push(new THREE.WebGLRenderTarget(Math.max(2, W >> i), Math.max(2, H >> i), o)); this.cam.aspect = this.handCam.aspect = w / h; this.cam.updateProjectionMatrix(); this.handCam.updateProjectionMatrix(); this.fin.asp.value = w / h; this.fin.apx.value.set(2 / W, 2 / H); return true;
	}
	pass(q, to, clear = true) { this.fq.children.length = 0; this.fq.add(q); this.r.setRenderTarget(to); if (clear) this.r.clear(); this.r.render(this.fq, this.flat); }
	reflect() { // what the wet road shows: the street once more, upside down, small and without the details
		const c = this.cam, m = this.mirror; m.fov = c.fov; m.aspect = c.aspect; m.near = .1; m.far = 200; m.updateProjectionMatrix(); m.position.set(c.position.x, 2 * this.road - c.position.y, c.position.z); const f = this.f ||= new V3(), up = this.up ||= new V3(); c.getWorldDirection(f); f.y *= -1; up.set(0, 1, 0).applyQuaternion(c.quaternion); up.y *= -1; up.negate(); m.up.copy(up); m.lookAt(f.add(m.position)); m.updateMatrixWorld(); m.matrixWorldInverse.copy(m.matrixWorld).invert();
		U.uMirrorM.value.set(.5, 0, 0, .5, 0, .5, 0, .5, 0, 0, .5, .5, 0, 0, 0, 1).multiply(m.projectionMatrix).multiply(m.matrixWorldInverse); m.layers.set(1); const r = this.r; r.setRenderTarget(this.mt); r.setClearColor(0x06080d, 1); r.clear(); r.render(this.scene, m);
	}
	draw(dt, withHands = true, wet = true) { if (this.blind) { U.uTime.value += dt; lights.end(dt, this.cam.position); return; }
		const r = this.r, gl = r.getContext(), c = this.cam; r.info.reset(); U.uTime.value += dt; lights.end(dt, c.position); lamps.update(c.position, c.getWorldDirection(this.tmp ||= new V3())); c.updateMatrixWorld();
		gl.depthRange(0, 1); if (wet && this.qual > 0) this.reflect(); else if (this.qual === 0) { r.setRenderTarget(this.mt); r.setClearColor(0x05070b, 1); r.clear(); }
		r.setRenderTarget(this.rt); r.setClearColor(0x04060a, 1); r.clear(); gl.depthRange(D0, 1); r.render(this.scene, c);
		if (withHands && this.handsOn) { const h = this.hands; h.position.copy(c.position); h.quaternion.copy(c.quaternion); this.handCam.position.copy(c.position); this.handCam.quaternion.copy(c.quaternion); gl.depthRange(0, D0 * .98); r.render(h, this.handCam); }
		gl.depthRange(0, 1); this.post(c);
	}
	post(c = this.cam) {
		const A = this.air, F = this.fin, on = this.qual > 0; if (on) { A.z.value = this.rt.depthTexture; A.inv.value.multiplyMatrices(c.matrixWorld, c.projectionMatrixInverse); A.eye.value.copy(c.position); A.nf.value.set(c.near, c.far); A.asp.value.set(c.aspect, 1); this.pass(this.qAir, this.at); } F.airOn.value = on ? 1 : 0;
		let src = this.rt; const D = this.qDown.material.uniforms, P = this.qUp.material.uniforms; this.bl.forEach((b, i) => { D.t.value = src.texture; D.px.value.set(.5 / b.width, .5 / b.height); D.first.value = i ? 0 : 1; this.pass(this.qDown, b); src = b; });
		for (let i = this.bl.length - 1; i > 0; i--) { P.t.value = this.bl[i].texture; P.px.value.set(1 / this.bl[i].width, 1 / this.bl[i].height); this.pass(this.qUp, this.bl[i - 1], false); }
		F.t.value = this.rt.texture; F.b.value = this.bl[0].texture; F.a.value = this.at.texture; for (const k of ['noir', 'hurt', 'fade', 'focus', 'exp', 'mask', 'bars', 'rush']) F[k].value = this[k]; this.pass(this.qFin, null); this.calls = this.r.info.render.calls; this.tris = this.r.info.render.triangles;
	}
	photo(o, w = 320, h = 200, turn = .75, lift = .5, dist = 1.75, light = 1) { // a studio picture of a thing, for boards and cards
		const sc = new THREE.Scene(), c = new THREE.PerspectiveCamera(26, w / h, .01, 60), rt = new THREE.WebGLRenderTarget(w, h, { samples: 4 }), px = new Uint8Array(w * h * 4), b = new THREE.Box3().setFromObject(o), m = b.getCenter(new V3()), s = b.getSize(new V3()).length(); sc.add(o);
		c.position.copy(m).add(new V3(turn, lift, 1).normalize().multiplyScalar(s * dist)); c.lookAt(m); const keep = [...U.uPow.value, ...U.uTown.value], L = U.uL.value, C = U.uLc.value, D = U.uLd.value, lc = U.uLampC.value.map(v => v.w); U.uLampC.value.forEach(v => { v.w = 0; }); U.uPow.value.set(0, 0, 1);
		[[1, 1.4, 1, 1, .8, .55], [-1.4, .3, .4, .35, .5, .8], [.2, .4, -1.2, .7, .5, .3]].forEach((q, i) => { L[i].set(m.x + q[0] * s * 1.6, m.y + q[1] * s * 1.6, m.z + q[2] * s * 1.6, 99); D[i].w = -1; const k = (s * s * 3.4 + .35) * 2.1 * light; C[i].set(q[3] * k, q[4] * k, q[5] * k, -1); }); for (let i = 3; i < LIVE; i++) L[i].w = 0;
		const fog = U.uFog.value; U.uFog.value = 0; this.r.setRenderTarget(rt); this.r.setClearColor(0, 0); this.r.clear(); this.r.render(sc, c); this.r.readRenderTargetPixels(rt, 0, 0, w, h, px); for (const l of L) l.w = 0; U.uPow.value.fromArray(keep); U.uTown.value.fromArray(keep, 3); U.uFog.value = fog; U.uLampC.value.forEach((v, i) => { v.w = lc[i]; }); rt.dispose(); sc.remove(o); return paint(px, w, h, 1);
	}
	snap(w = 480, h = 300) { // the picture on screen right now, smaller
		const c = document.createElement('canvas'); c.width = w; c.height = h; const s = this.r.domElement, k = Math.max(w / s.width, h / s.height); c.getContext('2d').drawImage(s, (w - s.width * k) / 2, (h - s.height * k) / 2, s.width * k, s.height * k); return c.toDataURL('image/jpeg', .82);
	}
}
function paint(px, w, h, gain) { const v = document.createElement('canvas'); v.width = w; v.height = h; const x = v.getContext('2d'), I = x.createImageData(w, h); for (let y = 0; y < h; y++) for (let i = 0; i < w; i++) { const a = (y * w + i) * 4, d = ((h - 1 - y) * w + i) * 4; for (let k = 0; k < 3; k++) I.data[d + k] = 255 * Math.pow(Math.min(1, px[a + k] * gain / 255), .4545); I.data[d + 3] = px[a + 3]; } x.putImageData(I, 0, 0); return v.toDataURL(); }
