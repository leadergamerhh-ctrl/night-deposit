// The opening: a nickel falls through the rain into a puddle, and the sign wakes up in its ripples. The same shot is the living title screen.
import { THREE, U, surface, at } from './gfx.js';
import { clamp, lerp, smooth, opt } from './core.js';
export const LAND = 3.3;
export class Title {
	constructor(world) {
		this.w = world; this.t = 0; const c = document.createElement('canvas'); c.width = 2048; c.height = 512; const x = c.getContext('2d'); x.fillStyle = '#000'; x.fillRect(0, 0, 2048, 512); x.textAlign = 'center'; x.textBaseline = 'middle'; x.font = '236px Limelight, "Broadway", serif'; const line = (s, w, b) => { x.lineWidth = w; x.shadowBlur = b; x.shadowColor = x.strokeStyle = s; x.strokeText('NICKEL RAIN', 1024, 262); };
		x.globalCompositeOperation = 'lighter'; line('#003000', 26, 90); line('#004800', 14, 44); line('#006000', 8, 18); x.shadowBlur = 0; x.lineWidth = 7; x.strokeStyle = '#ff0000'; x.strokeText('NICKEL RAIN', 1024, 262); x.lineWidth = 2; x.strokeStyle = '#0000ff'; x.strokeText('NICKEL RAIN', 1024, 262);
		const full = x.measureText('NICKEL RAIN').width, left = 1024 - full / 2, px = t => (left + x.measureText(t).width) / 2048; const cut = new THREE.Vector3((px('NIC') + px('NIC')) / 2, px('NICK'), (px('NICKEL') + px('NICKEL ')) / 2);
		const sign = new THREE.CanvasTexture(c); sign.anisotropy = 8;
		this.u = { uTime: U.uTime, s: { value: sign }, on: { value: 0 }, hit: { value: -1 }, asp: { value: 1 }, calm: { value: 0 }, zoom: { value: 1 }, cut: { value: cut } };
		this.quad = new THREE.Mesh(new THREE.PlaneGeometry(2, 2), new THREE.ShaderMaterial({ depthTest: false, depthWrite: false, uniforms: this.u, vertexShader: 'varying vec2 uv0; void main(){uv0=uv;gl_Position=vec4(position.xy,0.,1.);}', fragmentShader: `
varying vec2 uv0; uniform sampler2D s; uniform float uTime,on,hit,asp,calm,zoom; uniform vec3 cut; const float HZ=.40;
float h(vec2 p){return fract(sin(dot(p,vec2(41.3,289.1)))*43758.5);} float n(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(h(i),h(i+vec2(1,0)),f.x),mix(h(i+vec2(0,1)),h(i+vec2(1,1)),f.x),f.y);}
vec3 wall(vec2 p){ // bricks, a downpipe, two dim windows, and the sign
	vec2 b=vec2(p.x*7.5,p.y*17.);b.x+=.5*mod(floor(b.y),2.);vec2 f=fract(b),i=floor(b);float br=smoothstep(.0,.07,f.x)*smoothstep(1.,.93,f.x)*smoothstep(.0,.14,f.y)*smoothstep(1.,.86,f.y);float t=.5+.5*h(i);vec3 c=vec3(.013,.0125,.016)*t*(.35+.65*br);
	float g=0.,k=0.,w=0.;float z=max(1.12/asp,.66)*1.0;vec2 q=vec2((p.x)/(asp*.86)*max(1.,1.)+.5,(p.y-.70)/(asp*.86*.25)+.5);if(asp<1.){q=vec2(p.x/(asp*.96)+.5,(p.y-.72)/(asp*.96*.25)+.5);}
	vec4 m=q.x>0.&&q.x<1.&&q.y>0.&&q.y<1.?texture2D(s,q):vec4(0.);float K=smoothstep(cut.x-.006,cut.x+.006,q.x)*smoothstep(cut.y+.006,cut.y-.006,q.x),W=smoothstep(cut.z-.012,cut.z+.012,q.x);float bad=(1.-calm)*step(.72,sin(uTime*.9)+.35*sin(uTime*2.3))*step(.45,h(vec2(floor(uTime*13.),3.)));
	float fl=on*(1.-K*bad*.93);if(on<1.)fl*=mix(step(.42,h(vec2(floor(uTime*21.),1.))),step(.55,on)*step(.42,h(vec2(floor(uTime*24.),7.))),W);
	vec3 red=vec3(1.,.045,.05);c+=red*(m.g*1.15+m.r*2.4)*fl+vec3(1.,.55,.45)*m.b*2.2*fl+vec3(.016,.017,.022)*m.r*(1.-fl*.9);float d=length(vec2(q.x-.5,(q.y-.5)*.34));c+=red*on*.16*exp(-d*d*9.)*(.45+.55*br)*t;
	c+=vec3(1.,.6,.28)*.05*exp(-pow(length((p-vec2(-asp*.44,.98))*vec2(1.,.8))*2.4,2.))*(.5+.5*br);return c;}
float drops(vec2 p,out vec2 g){g=vec2(0.);float s=0.;for(int k=0;k<3;k++){vec2 q=p*(3.2+float(k)*1.7)+float(k)*17.;vec2 i=floor(q);for(int y=-1;y<2;y++)for(int x=-1;x<2;x++){vec2 o=i+vec2(x,y);float a=h(o+float(k)*3.),T=uTime*.62+a*9.;float e=floor(T),l=fract(T);vec2 c=o+.2+.6*vec2(h(o+e),h(o-e*1.3));vec2 d=q-c;float r=length(d),w=sin((r-l*1.5)*26.)*exp(-pow((r-l*1.5)*6.,2.))*(1.-l);g+=normalize(d+1e-4)*w;s+=w;}}return s;}
void main(){vec2 u=(uv0-vec2(.5,.40))*zoom+vec2(.5,.40);vec2 p=vec2((u.x-.5)*asp,u.y);vec3 c;
	if(u.y>HZ)c=wall(p);
	else{float z=.16/(HZ-u.y+.045);vec2 g,w=vec2(p.x*z*1.5,z*2.);float r=drops(w,g);float T=uTime-hit;if(hit>0.&&T<7.){vec2 d=(w-vec2(0.,.16/(.40-.205+.045)*2.))*vec2(1.,1.);float R=length(d);for(int k=0;k<3;k++){float t2=T-float(k)*.16;if(t2>0.){float e=(R-t2*.95);float a=sin(e*22.)*exp(-e*e*16.)*exp(-t2*.75)*2.6;g+=normalize(d+1e-4)*a;}}}
		vec2 q=vec2(p.x+g.x*.020/z+ (n(w*9.)-.5)*.006, HZ+(HZ-u.y)*1.42+g.y*.030/z);float shore=smoothstep(.36,.6,n(w*vec2(.55,.8)+4.)+.36*smoothstep(1.4,.2,abs(p.x))),fr=.30+.70*pow(1.-clamp((HZ-u.y)*2.2,0.,1.),2.);vec3 a=wall(q)*fr*1.05+vec3(.004,.006,.011);
		float rough=n(w*24.)*.5+n(w*60.)*.5;vec3 st=vec3(.012,.012,.014)*(.4+rough)+vec3(1.,.05,.05)*on*.035*exp(-pow(p.x/(asp*.5),2.))*rough*(1.-(HZ-u.y)*1.5);c=mix(st,a,.18+.82*shore);c+=vec3(.35,.42,.55)*max(r,0.)*.05;}
	c+=vec3(.45,.55,.75)*.004*smoothstep(.12,0.,abs(u.y-HZ));
	for(int k=0;k<3;k++){float K=float(k),sc=90.+K*70.;vec2 r=vec2(u.x*sc*asp*.6+u.y*3.,0.);float i=floor(r.x),a=h(vec2(i,K));float y=fract(u.y*(1.1-K*.2)+uTime*(1.9+a*.8+K*.3)+a*13.);float l=smoothstep(.10,.0,y)*step(.70,a)*smoothstep(.5,.2,abs(fract(r.x)-.5));c+=mix(vec3(.30,.38,.52),vec3(.9,.15,.16),on*.35)*l*(.05-K*.011);}
	gl_FragColor=vec4(c,1.);}` })); this.quad.frustumCulled = false; this.bg = new THREE.Scene(); this.bg.add(this.quad);
		this.sc = new THREE.Scene(); this.cam = new THREE.PerspectiveCamera(34, 1, .05, 20); this.cam.position.set(0, 0, 3); this.coin = world.items.SM_Coin(); this.coin.traverse(o => { if (o.material) { o.material = o.material.clone(); o.material.uniforms = { ...U, ...Object.fromEntries(Object.entries(o.material.uniforms).filter(([k]) => !(k in U))) }; o.material.uniforms.uShine = { value: 3 }; o.material.uniforms.uRough = { value: .16 }; o.material.uniforms.uColor = { value: new THREE.Vector3(.62, .63, .66) }; } }); const box = new THREE.Box3().setFromObject(this.coin), s = box.getSize(new THREE.Vector3()), m = Math.max(s.x, s.y, s.z); this.coin.scale.multiplyScalar(.42 / m); this.holder = new THREE.Group(); this.holder.add(this.coin); this.sc.add(this.holder);
		this.drops = []; const g = new THREE.SphereGeometry(.0062, 8, 6), mt = surface('Splash', { c: [.5, .55, .65], r: .1, m: .4, g: .10, a: 1 }); for (let i = 0; i < 60; i++) { const d = new THREE.Mesh(g, mt); d.visible = false; this.sc.add(d); this.drops.push({ d, v: new THREE.Vector3() }); }
	}
	start(skip) { this.t = skip ? LAND + 3 : 0; this.done = false; this.u.hit.value = skip ? -1 : -1; this.u.on.value = skip ? 1 : 0; this.landed = skip; this.lit = skip; }
	draw(dt, asp, snd, calm) {
		const w = this.w, t = this.t += dt, u = this.u; u.asp.value = asp; u.calm.value = calm ? 1 : 0; this.cam.aspect = asp; this.cam.updateProjectionMatrix();
		const zm = Math.min(1, t / (LAND + 2.2)); u.zoom.value = calm ? 1 : .80 + .20 * (zm * zm * (3 - 2 * zm)); const y0 = 1.5, y1 = -.54, k = Math.min(1, Math.max(0, (t - .5) / (LAND - .5))), fall = k < .12 ? k * 1.1 : .132 + (k - .12) * .986, slow = Math.pow(fall, 1.35); this.holder.visible = t < LAND; this.holder.position.set(Math.sin(k * 3) * .06, y0 + (y1 - y0) * slow, .55 - k * .55); this.holder.rotation.set(t * 5.3, t * 1.7, t * .8);
		if (!this.landed && t >= LAND) { this.landed = true; u.hit.value = U.uTime.value; snd?.fx('plink'); snd?.fx('coin1'); for (const d of this.drops) { const a = Math.random() * 6.28, r = .15 + Math.random() * .55; d.d.visible = true; d.d.position.set(0, y1, 0); d.v.set(Math.cos(a) * r, 1.1 + Math.random() ** 2 * 2.6, Math.sin(a) * r * .6); d.d.scale.setScalar(.4 + Math.random()); } }
		for (const d of this.drops) if (d.d.visible) { d.v.y -= 6.5 * dt; d.d.position.addScaledVector(d.v, dt); d.d.scale.y = d.d.scale.x * (1 + Math.abs(d.v.y) * 1.1); if (d.d.position.y < y1 - .1) d.d.visible = false; }
		if (t > LAND + .55 && u.on.value < 1) { u.on.value = Math.min(1, u.on.value + dt * .95); if (!this.lit) { this.lit = true; snd?.fx('neon'); snd?.fx('thunder'); } }
		const L = U.uL.value, D = U.uLd.value, C = U.uLc.value, on = u.on.value; const keep = U.uPow.value.clone(); U.uPow.value.set(0, 0, 1); L[0].set(1.6, 1.4, 2.4, 9); D[0].set(0, 0, 0, -1); C[0].set(17, 15, 13, 0); L[1].set(-2, .4, 1, 9); D[1].set(0, 0, 0, -1); C[1].set(3 + on * 6, .5, .7, 0); L[2].set(0, -1.4, 1.2, 5); D[2].set(0, 0, 0, -1); C[2].set(1.6, 2.6, 4.6, 0); L[3].w = 0;
		U.uTime.value += dt; const r = w.r; r.setRenderTarget(w.rt); r.setClearColor(0, 1); r.clear(); this.quad.material.depthTest = false; r.getContext().depthRange(0, 1); r.render(this.bg, w.flat); r.clearDepth(); r.render(this.sc, this.cam); U.uPow.value.copy(keep); L[0].w = L[1].w = L[2].w = 0; const e = w.exp; w.exp = 1.75 + on * .35; w.fin.airOn.value = 0; const q = w.qual; w.qual = 0; w.post(this.cam); w.qual = q; w.exp = e;
	}
}

// After the coin: three looks at the same minute, then the title. A key ends it at any moment.
export class Opening {
	constructor(app) { this.a = app; this.t = 0; this.coin = null; this.ids = [100, 101, 102, 990]; }
	start(skip) { this.t = skip ? 99 : 0; this.done = !!skip; this.coin ||= new Title({ ...this.a.view, r: this.a.view.r, items: this.a.shop.items, get rt() { return this.v.rt; }, v: this.a.view, get flat() { return this.v.flat; }, get fin() { return this.v.fin; }, get exp() { return this.v.exp; }, set exp(e) { this.v.exp = e; }, get qual() { return this.v.qual; }, set qual(q) { this.v.qual = q; }, post(c) { this.v.post(c); } }); this.coin.start(false); this.said = 0; this.shot = -1; }
	walk(dt, y0, y1, k, gap = .85) { const C = this.a.parts.crowd, e = this.a.view.cam.position; this.ids.forEach((id, i) => { const x = .55 + (i - 1.5) * gap, y = lerp(y0, y1, k) + (i % 2) * .5 - (i === 1 ? .35 : 0), q = C.get(id, i === 3 ? 9 : 9 + i, i); q?.set({ id, kind: 9, x, y, z: y < -4.1 && y > -16.1 ? -.13 : 0, yaw: 0, speed: k < 1 ? 1.32 : 0, pose: k < 1 ? 1 : 0, gun: -1, flags: 1, aim: 0 }, dt, e, null); }); }
	frame(dt) { // true when it is over
		const a = this.a, v = a.view, c = v.cam, t = this.t += dt, calm = opt.motion; if (this.done) return true; const A = 6.4, B = 11.2, C = 15.6; v.handsOn = false;
		if (t < A) { v.fade = t > A - .35 ? (t - A + .35) / .35 : 0; this.coin.draw(dt, innerWidth / innerHeight, a.sound, calm); return false; }
		a.parts.crowd.begin(); const f = (x, y, h, tx, ty, th, fov) => { c.position.copy(at(x, y, h)); c.up.set(0, 1, 0); c.lookAt(at(tx, ty, th)); if (c.fov !== fov) { c.fov = fov; c.updateProjectionMatrix(); } };
		if (t < B) { const k = (t - A) / (B - A), q = smooth(k); f(lerp(-7.5, -5.0, q), lerp(-15.5, -14.8, q), lerp(.42, .62, q), lerp(2.2, 1.2, q), -3.4, lerp(1.8, 1.5, q), 48); this.walk(dt, -14.0, -6.8, k); v.fade = clamp(1 - k * 7, 0, 1); if (this.said < 1 && t > A + .4) { this.said = 1; a.hud?.say?.('', ''); a.caption('Port Sorrow, 1952'); } }
		else if (t < C) { const k = (t - B) / (C - B); f(lerp(-.9, -.45, smooth(k)), lerp(4.6, 4.1, k), 1.42, .7, -2, 1.38, 40); this.walk(dt, -6.8, -1.9, Math.min(1, k * 1.5), .74); if (this.said < 2) { this.said = 2; a.caption(''); } if (this.said < 3 && k > .52) { this.said = 3; a.street.strike(1.6); a.sound?.fx?.('thunder'); } v.fade = k > .93 ? (k - .93) / .07 : clamp(1 - k * 8, 0, 1); }
		else { a.parts.crowd.end(); a.caption(''); this.done = true; v.fade = 0; return true; } a.parts.crowd.end(); return false;
	}
	stop() { this.done = true; this.a.view.fade = 0; this.a.caption(''); this.a.parts.crowd.clear(); }
}
