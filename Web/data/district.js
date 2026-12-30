// The open district on screen: every model is one instanced draw call, one shader paints everything, light comes from a baked volume.
// const d = await District.load(U, 'data/', say); scene.add(d.group); each frame: d.update(camera, clock, dt)
import * as THREE from 'three';
const { sin, cos, min, max, floor, hypot, PI } = Math, F = 8; // numbers per instance: x y z turn | stretch along, stretch across, seed, state
const GLSL_COMMON = /* glsl */`
precision highp float; precision highp int; precision highp sampler3D; precision highp sampler2DArray;
uniform float uTime, uClock; uniform vec3 uTown;
float h21(vec2 p) { p = fract(p * vec2(123.34, 456.21)); p += dot(p, p + 45.32); return fract(p.x * p.y); }
float n21(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3. - 2. * f); return mix(mix(h21(i), h21(i + vec2(1, 0)), f.x), mix(h21(i + vec2(0, 1)), h21(i + vec2(1, 1)), f.x), f.y); }
`;
const VERT = GLSL_COMMON + /* glsl */`
in vec2 ma; in vec4 nw; in vec2 st; in vec4 ia, ib; uniform highp sampler2D uPal; uniform float uSize;
out vec3 vP, vN, vO; out vec2 vU; out float vA; flat out vec4 vC; flat out vec4 vD; flat out float vS;
void main() {
	vec3 p = position * uSize; vO = p; p.xy *= ib.xy; float c = cos(ia.w), s = sin(ia.w); vec3 n = nw.xyz / vec3(ib.xy, 1.);
	vec3 w = vec3(p.x * c - p.y * s + ia.x, p.z + ia.z, -(p.x * s + p.y * c + ia.y)); vP = w; vN = vec3(n.x * c - n.y * s, n.z, -(n.x * s + n.y * c)); vU = st * .001; vA = ma.y / 255.; vS = ib.z;
	int m = int(ma.x + .5); vC = texelFetch(uPal, ivec2(m, 0), 0); vD = texelFetch(uPal, ivec2(m, 1), 0); // colour, roughness | metal, glow, group, layer
	float g = mod(vD.z, 100.), on = 1.; // what shines, and when
	if (g > .5 && g < 1.5) { float r = h21(vec2(nw.w * 1.37 + 3.1, ib.z * 91.7)), z = step(4.6, position.z * uSize); on = mix(1., step(.46, r) * (.55 + 1.1 * fract(r * 17.)), z); vC.rgb = mix(vC.rgb, vC.rgb * mix(vec3(1., .82, .62), vec3(.92, 1.05, 1.35), fract(r * 41.)), z); if (on < .01) { vC = vec4(.012, .015, .02, .08); vD.x = .2; } }
	else if (g < 2.5) { on = uTown.y * (ib.z > .87 ? 1. - .85 * step(.72, h21(vec2(floor(uTime * 13.), ib.z))) * step(.5, sin(uTime * .7 + ib.z * 40.)) : 1.); }
	else if (g < 3.5) on = uTown.x;
	else if (g < 7.5) { // signals: the same clock as the rules
		float j = mod(ib.w, 4.), turned = step(3.5, ib.w); bool ns = (g < 5.5) != (turned > .5); float T = mod(uClock + j * 5. + (ns ? 14. : 0.), 28.); bool green = g > 6.5 || (g > 4.5 && g < 5.5); on = green ? step(T, 12.5) : step(10.5, T); vC.rgb = green ? mix(vec3(.01, .05, .03), vec3(.05, 1., .36), on) : mix(vec3(.09, .006, .005), vec3(1., .022, .015), on); on *= green ? 2.2 : 3.6; vD.y = 1.;
	} else if (g < 8.5) { on = step(.5, ib.w); if (on < .5) vC.rgb *= vec3(.10); }
	else if (g < 9.5) on = ib.w > 1.5 ? pow(max(sin(uTime * 9.), 0.), 6.) * 3. : .0;
	else if (g < 10.5) { float r = fract(ib.z * 7.31); vC.rgb = m == int(uTime * 0.) - 1 ? vC.rgb : r < .5 ? vC.rgb : r < .7 ? vC.rgb + vec3(.0, .012, .010) : r < .85 ? vC.rgb + vec3(.004, .006, .022) : vC.rgb + vec3(.030, .028, .024); }
	vD.y *= on; gl_Position = projectionMatrix * viewMatrix * vec4(w, 1.);
}`;
const FRAG = GLSL_COMMON + /* glsl */`
in vec3 vP, vN, vO; in vec2 vU; in float vA; flat in vec4 vC; flat in vec4 vD; flat in float vS; out vec4 outC;
uniform vec3 uFogC; uniform float uFog, uRain, uWet; uniform vec4 uDoor; uniform vec4 uL[8], uLd[8], uLc[8], uLamp[10], uLampC[10]; uniform sampler2D uMirror; uniform mat4 uMirrorM; uniform sampler2DArray uTc, uTb; uniform sampler3D uV, uVd; uniform vec4 uGrid, uGrid2; uniform float uLayer[12];
const vec3 SODIUM = vec3(1., .50, .19), WARM = vec3(1., .60, .28), RED = vec3(1., .035, .045), TEAL = vec3(.03, .75, .80), NIGHT = vec3(.40, .56, 1.);
vec3 cell(vec3 p) { return vec3((p.x - uGrid.x) / uGrid.z + .5, (-p.z - uGrid.y) / uGrid.z + .5, uGrid.w * log2(1. + max(p.y, 0.) * .5) + .5) / uGrid2.xyz; }
vec4 vol(vec3 p) { vec4 e = texture(uV, cell(p)); return e * e * 1.2; }
vec3 tone(vec4 e) { return (SODIUM * e.r * uTown.x + (RED * e.g + TEAL * e.b) * uTown.y * 1.5 + WARM * e.a) * 8.0; }
vec3 bump(vec3 n, vec2 uv, vec3 m) { vec3 a = dFdx(vP), b = dFdy(vP); vec2 c = dFdx(uv), d = dFdy(uv); vec3 p = cross(b, n), q = cross(n, a); vec3 T = p * c.x + q * d.x, B = p * c.y + q * d.y; float k = inversesqrt(max(max(dot(T, T), dot(B, B)), 1e-12)); return normalize(mat3(T * k, B * k, n) * m); }
float p5(float x) { x = clamp(1. - x, 0., 1.); float y = x * x; return y * y * x; }
float ggx(float nh, float a) { float a2 = a * a, d = nh * nh * (a2 - 1.) + 1.; return a2 / (3.1416 * d * d + 1e-5); }
vec2 rings(vec2 p) { vec2 g = vec2(0.); for (int k = 0; k < 2; k++) { vec2 q = p * (2.6 + float(k) * 1.9) + float(k) * 17.3, i = floor(q); float a = h21(i + float(k) * 3.7), T = uTime * (.9 + a * .5) + a * 9., e = floor(T), l = fract(T); vec2 d = q - i - .3 - .4 * vec2(h21(i + e), h21(i - e * 1.3)); float r = length(d), x = r - l * .55; g += d / (r + 1e-3) * sin(x * 42.) * exp(-x * x * 170.) * (1. - l) * step(.35, h21(i + e * 1.7)); } return g; }
void main() {
	vec3 D = cameraPosition - vP; float eye = length(D); vec3 V = D / eye, G = dot(vN, vN) > 1e-4 ? normalize(vN) : normalize(cross(dFdx(vP), dFdy(vP)) + vec3(0., 1e-6, 0.)); if (!gl_FrontFacing) G = -G; vec3 N = G, col = vC.rgb; float r = vC.w, metal = vD.x, ground = step(99.5, vD.z), pud = 0., open = 1.; int L = int(vD.w + .5);
	if (vD.w > -.5) {
		vec3 t = vec3(vU, float(L)), c = texture(uTc, t).rgb; col *= c * c * (c * .3 + .7); // about the 2.2 curve
		if (L == 0) { float k = fract(vS * 5.7); col *= k < .3 ? vec3(1.) : k < .55 ? vec3(.80, .86, .95) : k < .8 ? vec3(1.18, 1.0, .86) : vec3(.72, .66, .66); }
		#ifndef CHEAP
		vec3 b = texture(uTb, t).rgb; r = clamp(r * b.b, .1, 1.); N = bump(G, vU, vec3(b.rg * 2. - 1., 1.) * vec3(1.25, 1.25, 1.));
		#endif
	}
	#ifndef CHEAP
	col *= .86 + .28 * n21(vP.xz * .7 + vP.y * .9); // grime
	if (ground > .5) {
		pud = smoothstep(.49, .66, n21(vP.xz * .31 + 3.) * .62 + n21(vP.xz * 1.13) * .26 + .10 * n21(vP.xz * 4.7)) * smoothstep(.93, .985, G.y) * uWet; vec2 g = eye < 26. ? rings(vP.xz) * uRain * pud * (1. - eye / 26.) : vec2(0.);
		N = normalize(mix(N, normalize(vec3(g.x * .5, 1., g.y * .5)), pud * .94)); col *= mix(1., .40, max(pud, uWet * .58)); r = mix(r * mix(1., .60, uWet), .05, pud);
	} else if (G.y < .8) { float w = uWet * smoothstep(.35, .7, n21(vec2(vP.x + vP.z, vP.y * .13) * 2.3)); col *= 1. - .22 * w; r *= 1. - .30 * w; } // streaks of rain
	#endif
	r = max(r, .06); float a = max(r * r, .010), nv = clamp(dot(N, V), .04, 1.); vec3 F0 = mix(vec3(.04), col, metal), dif = col * (1. - metal * .85);
	vec3 P = vP + G * .55; vec4 e = vol(P), q = texture(uVd, cell(P)); vec3 d = q.xyz * 2. - 1.; d = vec3(d.x, d.z, -d.y); float dl = min(length(d), 1.); vec3 lit = tone(e);
	float ao = .5 * mix(1., vA, .85), f = .30 * (1.05 - dl) + .10 + dl * 1.25 * max(dot(N, d / max(dl, .001)), 0.); vec3 light = lit * f * ao + NIGHT * (q.w * (.016 + .014 * G.y) + .0035) * uTown.z * ao + vec3(.004, .005, .008) * ao;
	vec3 spec = vec3(0.); float fre = p5(nv);
	#ifndef CHEAP
	float bright = clamp(e.r * 26., 0., 1.);
	for (int i = 0; i < 10; i++) { float R = uLampC[i].w; if (R <= 0.) continue; vec3 l = uLamp[i].xyz - vP; float k = dot(l, l); if (k > R * R * 2.2) continue; l *= inversesqrt(k); vec3 h = normalize(l + V); float nl = max(dot(N, l), 0.) * smoothstep(-.05, .1, dot(G, l)); spec += (F0 + (1. - F0) * p5(dot(h, V))) * min(ggx(max(dot(N, h), 0.), a), 60.) * nl * bright * (uLamp[i].w > .5 ? .3 * uDoor.w : 1.) * uLampC[i].rgb * .55 / (k + .6); }
	for (int i = 0; i < 8; i++) { if (uL[i].w <= 0.) continue; vec3 l = uL[i].xyz - vP; float k = dot(l, l), n = sqrt(k); if (n > uL[i].w) continue; l /= n; vec3 h = normalize(l + V); float cone = uLd[i].w < -.5 ? 1. : smoothstep(uLd[i].w, mix(uLd[i].w, 1., .45), dot(-l, uLd[i].xyz)), g = 1. - n / uL[i].w, w = cone * g * g * (uLc[i].w > .5 ? .35 * uDoor.x : 1.) / (k + .35), nl = max(dot(N, l), 0.); light += uLc[i].rgb * w * nl; spec += (F0 + (1. - F0) * p5(dot(h, V))) * min(ggx(max(dot(N, h), 0.), a), 60.) * nl * w * uLc[i].rgb * .3; }
	vec3 R = reflect(-V, N), far = tone(vol(vP + G * .5 + R * 3.)) + tone(vol(vP + G * .5 + R * 9.)) * .8; // the lit street, seen in paint, chrome and glass
	float az = atan(R.z, R.x) * 5., band = smoothstep(-.10, .03, R.y) * smoothstep(.62, .16, R.y); vec3 echo = far * (.10 + 1.5 * band * (.35 + 1.3 * smoothstep(.45, .8, n21(vec2(az, R.y * 9.) + vP.xz * .05)))) + NIGHT * .035 * smoothstep(0., .6, R.y) * q.w * uTown.z; spec += (F0 + (1. - F0) * fre * (1. - r)) * mix(echo * (1. - .85 * ground * uWet), light, r) * mix(1.5, .3, r) * ao; spec = min(spec, vec3(1.4));
	#else
	spec = F0 * light * .6;
	#endif
	vec3 c = dif * light + spec + vC.rgb * vD.y;
	#ifndef CHEAP
	if (ground > .5 && uWet > .01) {
		vec4 m = uMirrorM * vec4(vP, 1.); vec2 s = m.xy / m.w; float z = clamp(eye / 26., .12, 1.); vec2 off = N.xz * mix(.10, .035, pud) * mix(1.4, .6, z); float smear = mix(.090, .012, pud) * mix(1., .55, z); vec3 g = vec3(0.); float j = (fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(.06711056, .00583715)))) - .5) * .9;
		float w = 0.; for (int i = 0; i < 9; i++) { float o = float(i) - 4. + j, q = exp(-o * o * .11); g += min(texture(uMirror, s + off + vec2(j * .002, o * smear * .55)).rgb, vec3(5.)) * q; w += q; } g /= w; float k = mix(.05, .95, pow(1. - clamp(dot(G, V), 0., .999), 2.6)) * mix(.62, 1., pud) * smoothstep(.9, .97, G.y) * uWet; c = c * (1. - k * .7) + g * k;
	}
	#endif
	float k = exp(-uFog * eye); vec3 mist = uFogC * (.8 + .5 * exp(-max(vP.y, 0.) * .06)) + (tone(vol(cameraPosition - V * min(eye * .35, 9.))) + tone(vol(cameraPosition - V * min(eye * .75, 34.)))) * .0055; outC = vec4(mix(mist, c, k), 1.);
}`;
// Soft dark patches that hold cars and street furniture to the ground.
const SHADE_V = GLSL_COMMON + /* glsl */`in vec4 ia, ib; out vec2 vU; out vec2 vH; void main() { vH = ib.xy; vU = position.xy * (ib.xy + .55); float c = cos(ia.w), s = sin(ia.w); vec2 p = vU + ib.zw; gl_Position = projectionMatrix * viewMatrix * vec4(p.x * c - p.y * s + ia.x, ia.z + .022, -(p.x * s + p.y * c + ia.y), 1.); }`;
const SHADE_F = `precision highp float; in vec2 vU, vH; out vec4 outC; void main() { vec2 q = abs(vU) - vH + .30; float d = length(max(q, 0.)) + min(max(q.x, q.y), 0.); outC = vec4(0., 0., 0., max(.80 * smoothstep(.62, -.20, d), .93 * smoothstep(.16, -.06, d))); }`;
const STEAM_V = GLSL_COMMON + /* glsl */`in vec4 ia; out vec2 vU; out float vL; out vec3 vP; void main() { float l = fract(uTime * .16 + ia.w), n = ia.w * 37.; vU = position.xy; vL = l; vec3 p = vec3(ia.x, ia.z + .1 + l * 3.4, -ia.y) + vec3(sin(n + l * 3.) * .25 + l * l * 1.1, 0., cos(n) * .25 * l); vec3 r = normalize(cross(vec3(0., 1., 0.), cameraPosition - p)); float z = .32 + l * 1.25, t = n + l * 1.2; vec2 q = mat2(cos(t), sin(t), -sin(t), cos(t)) * position.xy; vP = p; gl_Position = projectionMatrix * viewMatrix * vec4(p + (r * q.x + vec3(0., 1., 0.) * q.y) * z, 1.); }`;
const STEAM_F = GLSL_COMMON + /* glsl */`in vec2 vU; in float vL; in vec3 vP; out vec4 outC; uniform sampler3D uV; uniform vec4 uGrid, uGrid2; void main() { float d = length(vU), k = smoothstep(1., .1, d) * (.45 + .75 * n21(vU * 2.2 + vL * 3. + vP.x)) * smoothstep(0., .12, vL) * smoothstep(1., .35, vL); vec4 e = texture(uV, vec3((vP.x - uGrid.x) / uGrid.z + .5, (-vP.z - uGrid.y) / uGrid.z + .5, uGrid.w * log2(1. + vP.y * .5) + .5) / uGrid2.xyz); e *= e; vec3 c = vec3(1., .5, .19) * e.r * uTown.x + (vec3(1., .04, .05) * e.g + vec3(.03, .75, .8) * e.b) * uTown.y + vec3(1., .6, .28) * e.a + vec3(.004, .005, .008); outC = vec4(c * 1.5, 1.) * k * .30; outC.a = k * .10; }`;

const get = async (url, say) => { const r = await fetch(url); if (!r.ok) throw new Error(url + ' ' + r.status); const rd = r.body.getReader(), parts = []; let n = 0; for (;;) { const { done, value } = await rd.read(); if (done) break; parts.push(value); say(value.length); n += value.length; } const all = new Uint8Array(n); n = 0; for (const p of parts) { all.set(p, n); n += p.length; } return all; };
export const unzip = b => new Response(new Blob([b]).stream().pipeThrough(new DecompressionStream('gzip'))).arrayBuffer();
async function pixels(url, size, say) { const b = new Blob([await get(url, say)], { type: 'image/jpeg' }), i = await createImageBitmap(b, { resizeWidth: size, resizeHeight: size, resizeQuality: 'high' }), c = document.createElement('canvas'); c.width = c.height = size; const x = c.getContext('2d', { willReadFrequently: true }); x.drawImage(i, 0, 0, size, size); i.close(); return x.getImageData(0, 0, size, size).data; }

export class District {
	// say(bytes so far, bytes in all). opt.size: edge of the wall and road pictures, 512 for weak machines.
	static async load(U, base = 'data/', say = () => {}, opt = {}) { const d = new District(); let got = 0; const J = d.meta = await fetch(base + 'district.json').then(r => { if (!r.ok) throw new Error('district.json ' + r.status); return r.json(); }), all = J.size['district_shapes.bin'] + J.size['district_light.bin'] + 2.4e6, tick = n => { got += n; say(min(got, all), all); }; const [s, l, t] = await Promise.all([get(base + 'district_shapes.bin', tick).then(unzip), get(base + 'district_light.bin', tick).then(unzip), d.pictures(base, opt.size || 1024, tick)]); d.build(U, s, l, t); return d; }
	async pictures(base, size, tick) {
		const n = this.meta.layers.length, C = new Uint8Array(size * size * 4 * n), B = new Uint8Array(size * size * 4 * n), A = size * size * 4;
		for (let i = 0; i < n; i++) { const k = this.meta.layers[i]; if (i > 3) { const [c, b] = await Promise.all([pixels(`${base}district_${k}_C.jpg`, size, tick), pixels(`${base}district_${k}_B.jpg`, size, tick)]); C.set(c, A * i); B.set(b, A * i); } else { const [c, b, r] = await Promise.all(['C', 'N', 'R'].map(q => pixels(`${base}T_${k}_${q}.jpg`, size, tick))); C.set(c, A * i); for (let q = 0; q < A; q += 4) b[q + 2] = r[q]; B.set(b, A * i); } }
		return [C, B].map(q => { const t = new THREE.DataArrayTexture(q, size, size, n); t.format = THREE.RGBAFormat; t.type = THREE.UnsignedByteType; t.wrapS = t.wrapT = THREE.RepeatWrapping; t.minFilter = THREE.LinearMipmapLinearFilter; t.magFilter = THREE.LinearFilter; t.generateMipmaps = true; t.anisotropy = size > 600 ? 8 : 4; t.flipY = false; t.needsUpdate = true; return t; });
	}
	build(U, shapes, light, [tc, tb]) {
		const J = this.meta, g = J.grid, N = g.w * g.d * g.h * 4, vol = o => { const t = new THREE.Data3DTexture(new Uint8Array(light, o, N), g.w, g.d, g.h); t.format = THREE.RGBAFormat; t.type = THREE.UnsignedByteType; t.minFilter = t.magFilter = THREE.LinearFilter; t.unpackAlignment = 1; t.needsUpdate = true; return t; };
		const pal = new Float32Array(256 * 2 * 4); J.pal.forEach((p, i) => { pal.set([p[0], p[1], p[2], p[3]], i * 4); pal.set([p[4], p[5], p[7], p[6]], (256 + i) * 4); }); const pt = new THREE.DataTexture(pal, 256, 2, THREE.RGBAFormat, THREE.FloatType); pt.needsUpdate = true;
		this.V = new Uint8Array(light, 0, N); this.Vd = new Uint8Array(light, N, N); this.seen = new Uint8Array(light, N * 2); this.row = (J.inst.length + 7) >> 3;
		const own = { uClock: { value: 0 }, uPal: { value: pt }, uTc: { value: tc }, uTb: { value: tb }, uV: { value: vol(0) }, uVd: { value: vol(N) }, uGrid: { value: new THREE.Vector4(g.x, g.y, g.step, g.k) }, uGrid2: { value: new THREE.Vector4(g.w, g.d, g.h, 0) } }; this.own = own;
		const mat = cheap => size => { const m = new THREE.ShaderMaterial({ glslVersion: THREE.GLSL3, vertexShader: VERT, fragmentShader: FRAG, defines: cheap ? { CHEAP: 1 } : {}, uniforms: { ...U, ...own, uSize: { value: size } }, side: THREE.DoubleSide }); return m; }, full = mat(false), poor = mat(true);
		this.group = new THREE.Group(); this.group.name = 'district'; this.group.matrixAutoUpdate = false; this.names = Object.keys(J.models); this.list = this.names.map(n => J.models[n]);
		this.sets = this.list.map((m, i) => { const size = m.s, M = [full(size), poor(size)], lods = [], seenL = new Map(); m.l.forEach((l, k) => { const key = l[0]; if (seenL.has(key)) { lods.push(lods[seenL.get(key)]); return; } seenL.set(key, k); const [vo, nv, io, ni] = l, at = J.verts * 16; const i16 = new THREE.InterleavedBuffer(new Int16Array(shapes, vo * 16, nv * 8), 8), u8 = new THREE.InterleavedBuffer(new Uint8Array(shapes, vo * 16, nv * 16), 16), i8 = new THREE.InterleavedBuffer(new Int8Array(shapes, vo * 16, nv * 16), 16);
			const ix = new THREE.BufferAttribute(new Uint16Array(shapes, at + io * 2, ni), 1), share = [new THREE.InterleavedBufferAttribute(i16, 3, 0, true), new THREE.InterleavedBufferAttribute(u8, 2, 6, false), new THREE.InterleavedBufferAttribute(i8, 4, 8, false), new THREE.InterleavedBufferAttribute(i16, 2, 6, false)]; lods.push({ share, ix, pass: [null, null] }); }); return { m, M, lods, name: this.names[i] }; });
		// things: the plan's own, then the movable ones
		this.n = J.inst.length; const cap = this.cap = this.n + 96; this.D = new Float32Array(cap * F); this.kind = new Uint16Array(cap); this.on = new Uint8Array(cap); this.C = new Float32Array(cap * 4); this.lodNow = new Uint8Array(cap).fill(9); J.inst.forEach((q, i) => { this.kind[i] = q[0]; this.on[i] = 1; this.D.set([q[1], q[2], q[3], q[4] * PI / 180, q[5], q[6], q[7], q[8]], i * F); this.centre(i); }); this.used = this.n; this.free = [];
		this.lamps = J.glow.filter(q => q[3] < 2).map(([at, c, p, k]) => ({ at, c, k: k ? .10 * p : .30 * p, reach: k ? 11 : 15, neon: !!k })); this.dry = J.dry; this.road = -.10; this.far = 210; this.sharp = 1; this.ring = [];
		const self = this; this.cars = { add: (model = 'SM_Sedan', o = {}) => { const i = self.free.pop() ?? (self.used < cap ? self.used++ : -1); if (i < 0) return null; self.kind[i] = max(0, self.names.indexOf(model)); self.on[i] = 1; self.lodNow[i] = 9; self.D.set([0, 0, -.13, 0, 1, 1, o.seed ?? Math.random(), 1], i * F); return { i, set(x, y, yaw, h = -.13) { const D = self.D, k = i * F; D[k] = x; D[k + 1] = y; D[k + 2] = h; D[k + 3] = yaw; self.centre(i); }, lights(v) { self.D[i * F + 7] = v; }, show(v) { self.on[i] = v ? 1 : 0; }, remove() { self.on[i] = 0; self.free.push(i); } }; } }; // lights: 0 off, 1 on, 2 with beacon
		this.train = { x: 0, y: 0, near: 0, on: false, cars: Array.from({ length: 4 }, () => this.cars.add('SM_TrainCar', { seed: .3 })) }; this.steam(U); this.shade();
	}
	centre(i) { const D = this.D, k = i * F, m = this.list[this.kind[i]], c = cos(D[k + 3]), s = sin(D[k + 3]), x = m.c[0] * D[k + 4], y = m.c[1] * D[k + 5]; this.C[i * 4] = D[k] + x * c - y * s; this.C[i * 4 + 1] = D[k + 1] + x * s + y * c; this.C[i * 4 + 2] = D[k + 2] + m.c[2]; this.C[i * 4 + 3] = m.r * max(D[k + 4], 1); }
	steam(U) { const V = this.meta.inst.filter(q => this.names[q[0]] === 'SM_SteamVent'), P = 9, a = new Float32Array(V.length * P * 4); V.forEach((q, i) => { for (let k = 0; k < P; k++) a.set([q[1], q[2], q[3], (k + i * .37) / P], (i * P + k) * 4); }); if (!V.length) return; const g = new THREE.InstancedBufferGeometry(); g.setAttribute('position', new THREE.BufferAttribute(new Float32Array([-1, -1, 0, 1, -1, 0, 1, 1, 0, -1, 1, 0]), 3)); g.setIndex([0, 1, 2, 0, 2, 3]); g.setAttribute('ia', new THREE.InstancedBufferAttribute(a, 4)); g.instanceCount = V.length * P; const m = new THREE.Mesh(g, new THREE.ShaderMaterial({ glslVersion: THREE.GLSL3, vertexShader: STEAM_V, fragmentShader: STEAM_F, uniforms: { ...U, ...this.own }, transparent: true, depthWrite: false, side: THREE.DoubleSide, blending: THREE.CustomBlending, blendSrc: THREE.OneFactor, blendDst: THREE.OneMinusSrcAlphaFactor })); m.frustumCulled = false; m.renderOrder = 8; this.group.add(m); }
	shade() { const J = this.meta, n = this.cap, g = new THREE.InstancedBufferGeometry(), A = this.sa = new THREE.InstancedInterleavedBuffer(new Float32Array(n * 8), 8); A.setUsage(THREE.DynamicDrawUsage); g.setAttribute('position', new THREE.BufferAttribute(new Float32Array([-1, -1, 0, 1, -1, 0, 1, 1, 0, -1, 1, 0]), 3)); g.setIndex([0, 1, 2, 0, 2, 3]); g.setAttribute('ia', new THREE.InterleavedBufferAttribute(A, 4, 0)); g.setAttribute('ib', new THREE.InterleavedBufferAttribute(A, 4, 4)); this.sm = new THREE.Mesh(g, new THREE.ShaderMaterial({ glslVersion: THREE.GLSL3, vertexShader: SHADE_V, fragmentShader: SHADE_F, uniforms: this.own, transparent: true, depthWrite: false, polygonOffset: true, polygonOffsetFactor: -2, polygonOffsetUnits: -8, side: THREE.DoubleSide })); this.sm.frustumCulled = false; this.sm.renderOrder = 1; this.group.add(this.sm);
		const no = /Bld|Hideout|Name|Street_|Junction|Inter|Alley_|Yards|Train|Neon|Sign|Poster|Pipes|Cables|Laundry|WaterTower|Vent|Pigeon|Cat|Elevated/; this.foot = this.list.map((m, i) => no.test(this.names[i]) ? null : /Lamp|Signal|Clock|Alarm/.test(this.names[i]) ? [.16, .16, 0, 0] : [(m.box[3] - m.box[0]) / 2 * .93, (m.box[4] - m.box[1]) / 2 * .9, (m.box[3] + m.box[0]) / 2, (m.box[4] + m.box[1]) / 2]); }
	mesh(k, l, pass) { const S = this.sets[k], L = S.lods[l]; if (L.pass[pass]) return L.pass[pass]; const g = new THREE.InstancedBufferGeometry(), room = 8, o = { ids: [], key: '', near: 0 }; g.setAttribute('position', L.share[0]); g.setAttribute('ma', L.share[1]); g.setAttribute('nw', L.share[2]); g.setAttribute('st', L.share[3]); g.setIndex(L.ix); o.mesh = new THREE.Mesh(g, S.M[pass]); o.mesh.frustumCulled = false; o.mesh.matrixAutoUpdate = false; o.mesh.name = S.name + '.' + l; o.mesh.layers.set(pass); this.grow(o, room); this.group.add(o.mesh); this.ring.push(o); return L.pass[pass] = o; }
	grow(o, n) { const g = o.mesh.geometry; o.room = n; o.buf = new THREE.InstancedInterleavedBuffer(new Float32Array(n * F), F); o.buf.setUsage(THREE.DynamicDrawUsage); if (g.attributes.ia) { const s = {}; for (const k of ['position', 'ma', 'nw', 'st']) s[k] = g.attributes[k]; const h = new THREE.InstancedBufferGeometry(); for (const k in s) h.setAttribute(k, s[k]); h.setIndex(g.index); g.dispose(); o.mesh.geometry = h; } const q = o.mesh.geometry; q.setAttribute('ia', new THREE.InterleavedBufferAttribute(o.buf, 4, 0)); q.setAttribute('ib', new THREE.InterleavedBufferAttribute(o.buf, 4, 4)); }
	// Hides or shows a car of the plan; id as in World::Cars().
	park(id, on) { const [a, n] = this.meta.cars; if (id >= 0 && id < n) this.on[a + id] = on ? 1 : 0; }
	// Light of the street at a point, for people, cars and smoke: colour, and where most of it comes from (screen space).
	lightAt(x, y, h = 1, out = {}) { const g = this.meta.grid, X = min(g.w - 1, max(0, Math.round((x - g.x) / g.step))), Y = min(g.d - 1, max(0, Math.round((y - g.y) / g.step))), Z = min(g.h - 1, max(0, Math.round(g.k * Math.log2(1 + max(h, 0) / 2)))), o = ((Z * g.d + Y) * g.w + X) * 4, q = i => (this.V[o + i] / 255) ** 2 * 1.2 * 8, T = this.town || [1, 1, 1], a = q(0) * T[0], r = q(1) * T[1] * 1.5, t = q(2) * T[1] * 1.5, w = q(3), D = i => this.Vd[o + i] / 127.5 - 1; out.c = [a + r + .03 * t + w, a * .5 + r * .035 + t * .75 + w * .6, a * .19 + r * .045 + t * .8 + w * .28]; out.d = [D(0), D(2), -D(1)]; out.sky = this.Vd[o + 3] / 255; return out; }
	ride(clock) { const T = this.train, R = this.meta.rail, every = 74, t = (clock + 52) % every, up = floor((clock + 52) / every) % 2, v = 13.5, len = R.y1 - R.y0, p = t * v - 30; T.on = p < len + 60; const dir = up ? 1 : -1, x = R.x + dir * R.gap; T.cars.forEach((c, i) => { const y = up ? R.y0 + p - i * 12.1 : R.y1 - p + i * 12.1, in_ = y > R.y0 - 6 && y < R.y1 + 6; c.show(in_); if (in_) c.set(x, y, dir * PI / 2, R.z - .17); if (i === 1) { T.x = x; T.y = y; } }); }
	update(cam, clock = 0, dt = 0) {
		const P = cam.position, ex = P.x, ey = -P.z, eh = P.y, J = this.meta, S = J.seen, C = this.C, D = this.D; this.own.uClock.value = clock; this.ride(clock); const U = this.sets[0].M[0].uniforms.uTown?.value; if (U) this.town = [U.x, U.y, U.z];
		cam.updateMatrixWorld(); const pm = (this.pm ||= new THREE.Matrix4()).multiplyMatrices(cam.projectionMatrix, cam.matrixWorldInverse), fr = (this.fr ||= new THREE.Frustum()).setFromProjectionMatrix(pm), pl = fr.planes, lens = this.sharp * cam.projectionMatrix.elements[5] / 1.33;
		const cx = floor((ex - S.x) / S.cell), cy = floor((ey - S.y) / S.cell), cull = eh < 5.5 && cx >= 0 && cy >= 0 && cx < S.w && cy < S.d && this.cull !== false, row = (cy * S.w + cx) * this.row; for (const o of this.ring) { o.ids.length = 0; o.near = 1e9; } let sn = 0; const SA = this.sa.array;
		for (let i = 0; i < this.used; i++) {
			if (!this.on[i] || (cull && i < this.n && !(this.seen[row + (i >> 3)] >> (i & 7) & 1))) continue; const k = i * 4, x = C[k], y = C[k + 1], h = C[k + 2], r = C[k + 3], d = hypot(x - ex, y - ey, h - eh), n = d - r; if (n > this.far) continue; const q = max(n, .1) / (r * lens); if (q > 190) continue;
			let a = 1, b = 1; for (let p = 0; p < 6 && (a || b); p++) { const v = pl[p], m = v.normal.x * x - v.normal.z * y + v.constant; if (m + v.normal.y * h < -r) a = 0; if (m + v.normal.y * (2 * this.road - h) < -r) b = 0; }
			const was = this.lodNow[i], e = was === 9 ? 1 : 1.08; let l = q < (r > 8 ? .9 : r > 2 ? 3.2 : 9) * (was === 0 ? e : 1) ? 0 : q < (r > 8 ? 3.4 : r > 2 ? 11 : 32) * (was <= 1 ? e : 1) ? 1 : 2; this.lodNow[i] = l;
			if (a) { const o = this.mesh(this.kind[i], l, 0); o.ids.push(i); if (n < o.near) o.near = n; const f = this.foot[this.kind[i]]; if (f && n < 70) { SA.set([D[i * F], D[i * F + 1], D[i * F + 2], D[i * F + 3], f[0], f[1], f[2], f[3]], sn++ * 8); } } if (b && r > .9 && h > .25 && n < 150) { const o = this.mesh(this.kind[i], l ? 2 : 1, 1); o.ids.push(i); if (n < o.near) o.near = n; }
		}
		this.sa.needsUpdate = true; this.sm.geometry.instanceCount = sn;
		for (const o of this.ring) { const m = o.mesh, n = o.ids.length; m.visible = n > 0; if (!n) continue; if (n > o.room) this.grow(o, n * 2); const A = o.buf.array; let w = 0, diff = m.geometry.instanceCount !== n; for (let j = 0; j < n; j++) for (let s = o.ids[j] * F, t = s + F; s < t; s++, w++) if (A[w] !== D[s]) { A[w] = D[s]; diff = true; } if (diff) o.buf.needsUpdate = true; m.geometry.instanceCount = n; m.renderOrder = -1 + min(.99, max(0, o.near) / 220); }
	}
	stats() { let c = 0, t = 0, mc = 0, mt = 0; for (const o of this.ring) if (o.mesh.visible) { const n = o.mesh.geometry.index.count / 3 * o.ids.length; if (o.mesh.layers.mask & 1) { c++; t += n; } else { mc++; mt += n; } } return { calls: c + mc, tris: t + mt, mirror: [mc, mt] }; }
}
