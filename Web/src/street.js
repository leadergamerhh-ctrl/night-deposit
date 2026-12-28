// The district from outside: buildings, sky, rain, trains, and everything that shines in the wet.
import { THREE, U, at, lamps, meshes, sized, surface, surfaces, get } from './gfx.js';
import { lerp, ease, rand } from './core.js';
const RAIN = [0, 2600, 5200, 8000];
export class Street {
	constructor(view) { this.v = view; this.bolt = 0; this.boltAt = 14; this.fl = 1; this.rain = 1; this.items = {}; this.lampOn = 1; this.neonOn = 1; }
	async load(say) {
		const js = u => fetch(u).then(r => r.ok ? r.json() : null).catch(() => null), meta = this.meta = await js('data/district.json'); if (!meta) return false; if (meta.v >= 2) { const M = await import('../data/district.js').catch(() => null); if (M) { const d = this.d = await M.District.load(U, 'data/', say); return this.take(d); } return this.load0(say, js); }
		const files = meta.files || ['district.bin'], got = files.map(() => 0), bins = await Promise.all(files.map((f, i) => get('data/' + f, n => { got[i] = n; say(got.reduce((a, b) => a + b, 0)); })));
		this.build(meta, bins); return true;
	}
	async load0(say, js) { const meta = this.meta = await js('data/district0.json'); if (!meta) { this.sky(); this.drops(); return false; } this.build(meta, [await get('data/district0.bin', say)]); return true; }
	take(d) { const ride = d.ride.bind(d); d.ride = c => ride(this.rideAt == null ? c : this.rideAt + 22 + 74 * (this.rides || 0)); // the train the rules hear is the train you see
		 this.root = d.group; this.v.scene.add(d.group); for (const l of d.lamps || []) { const p = l.at || l.p, c = l.c, red = l.neon ?? c[1] < c[0] * .12; lamps.add(p[0], p[1], p[2], c.map(v => v * (l.k ?? .30)), l.reach || l.r || 15, 0, red ? () => this.neonOn * this.fl : () => this.lampOn); } this.sky(); this.drops(); this.dry = d.dry || []; return true; }
	build(meta, bins) {
		const root = this.root = new THREE.Group(), chunks = meta.chunks || [{ groups: meta.groups, file: 0, at: [0, 0, 0] }];
		for (const c of chunks) { const o = sized(meshes(meta, bins[c.file || 0], c.groups, { baked: true, street: true, cull: true }), meta); if (c.at) o.position.copy(at(c.at[0], c.at[1], c.at[2] || 0)); o.traverse(m => { if (m.isMesh && !m.material.defines.WET) m.layers.enable(1); }); root.add(o); }
		this.v.scene.add(root); for (const l of meta.lamps || []) { const red = l.c[1] < l.c[0] * .12; lamps.add(l.at[0], l.at[1], l.at[2], l.c.map(v => v * (l.k ?? .30)), l.reach || 15, 0, red ? () => this.neonOn * this.fl : () => this.lampOn); }
		this.sky(); this.drops(); this.dry = meta.dry || [];
	}
	solid(rays) { if (this.root && !this.d) rays.add(this.root, 1.6); }
	sky() { // low clouds lit by the city, and roofs with a few late windows along the horizon
		const m = this.skyM = new THREE.ShaderMaterial({ side: THREE.BackSide, depthWrite: false, uniforms: { uTime: U.uTime, bolt: { value: 0 }, dir: { value: .6 } }, vertexShader: 'varying vec3 d; void main(){d=position;gl_Position=projectionMatrix*viewMatrix*vec4(cameraPosition+position*180.,1.);}',
			fragmentShader: `varying vec3 d; uniform float uTime,bolt,dir; float h(vec2 p){p=fract(p*vec2(123.34,456.21));p+=dot(p,p+45.32);return fract(p.x*p.y);} float n(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(h(i),h(i+vec2(1,0)),f.x),mix(h(i+vec2(0,1)),h(i+vec2(1,1)),f.x),f.y);}
			void main(){vec3 v=normalize(d);float y=max(v.y,0.);vec2 q=v.xz/(y+.22);float c=n(q*1.6+uTime*.012)*.55+n(q*3.7-uTime*.017)*.3+n(q*8.+uTime*.02)*.15;vec3 k=mix(vec3(.020,.016,.017),vec3(.0045,.0065,.012),smoothstep(.0,.55,y));k*=.55+c*1.1;k+=vec3(.018,.0095,.005)*exp(-y*7.)*(.6+c);
			k+=vec3(.55,.68,1.)*bolt*(pow(c,2.)*1.5+.15)*(.35+.65*exp(-pow(length(v.xz-vec2(cos(dir),sin(dir))),2.)));
			float a=atan(v.z,v.x)*13.,i=floor(a),f=fract(a);float H=.05+.085*h(vec2(i,3.))+.05*step(.8,h(vec2(i,8.)))*step(.3,f)*step(f,.6);if(v.y<H){k=vec3(.0042,.0048,.0075)*(1.+bolt*3.);vec2 w=vec2(f*5.,v.y*62.);vec2 g=fract(w);if(h(floor(w)+i*7.)>.86&&g.x>.25&&g.x<.7&&g.y>.3&&g.y<.75)k+=vec3(.30,.16,.06)*(.4+h(floor(w)));k+=vec3(.010,.008,.009)*exp(-v.y*30.);}
			gl_FragColor=vec4(k,1.);}` }), o = new THREE.Mesh(new THREE.SphereGeometry(1, 40, 20), m); o.frustumCulled = false; o.renderOrder = -10; o.layers.enable(1); this.v.scene.add(o);
	}
	drops() { // rain is drawn around the eye and lit by the same lamps and flashes as everything else
		const n = RAIN[3], g = this.rg = new THREE.InstancedBufferGeometry(), s = new Float32Array(n * 4); for (let i = 0; i < s.length; i++) s[i] = Math.random(); g.setAttribute('position', new THREE.BufferAttribute(new Float32Array([-1, 0, 0, 1, 0, 0, 1, 1, 0, -1, 1, 0]), 3)); g.setIndex([0, 1, 2, 0, 2, 3]); g.setAttribute('s', new THREE.InstancedBufferAttribute(s, 4)); g.instanceCount = RAIN[2];
		const LIT = `uniform vec4 uLamp[10],uLampC[10],uL[8],uLc[8],uLd[8]; vec3 lit(vec3 p){vec3 a=vec3(.010,.013,.020)+uBolt*vec3(.35,.42,.6);for(int i=0;i<10;i++){vec3 d=uLamp[i].xyz-p;float q=dot(d,d),R=uLampC[i].w;if(R>0.&&uLamp[i].w<.5)a+=uLampC[i].rgb*max(1.-q/(R*R*1.4),0.)/(q+1.4);}for(int i=0;i<8;i++){vec3 d=uL[i].xyz-p;float q=dot(d,d);if(uL[i].w<=0.)continue;float c=uLd[i].w<-.5?1.:smoothstep(uLd[i].w,1.,dot(-normalize(d),uLd[i].xyz));a+=uLc[i].rgb*c*max(1.-sqrt(q)/uL[i].w,0.)/(q+.5);}return a;}`;
		const u = { ...U, uBolt: { value: 0 }, uWind: { value: new THREE.Vector2(.9, .3) }, uDry: { value: Array.from({ length: 6 }, () => new THREE.Vector4(1e6, 1e6, 0, 0)) }, uK: { value: 1 }, uMove: { value: new THREE.Vector3() } };
		const m = this.rm = new THREE.ShaderMaterial({ transparent: true, depthWrite: false, side: THREE.DoubleSide, blending: THREE.AdditiveBlending, uniforms: u, vertexShader: `attribute vec4 s; uniform float uTime,uBolt,uK; uniform vec2 uWind; uniform vec3 uMove; uniform vec4 uDry[6]; varying vec3 c; varying float e; ${LIT}
			bool dry(vec3 p){if(p.x>-4.6&&p.x<4.6&&-p.z>-.4&&-p.z<11.6)return true;for(int i=0;i<6;i++)if(p.x>uDry[i].x&&p.x<uDry[i].z&&-p.z>uDry[i].y&&-p.z<uDry[i].w)return true;return false;}
			void main(){float B=s.w<.55?9.:22.,v=9.+s.w*3.;vec3 o=vec3(s.x,s.y,s.z)*vec3(B,12.,B);o.y-=uTime*v;o.xz+=uWind*uTime*vec2(1.);vec3 q=cameraPosition-vec3(B,5.,B)*.5;vec3 p=mod(o-q,vec3(B,12.,B))+q;vec3 dir=normalize(vec3(uWind.x,-v,uWind.y)-uMove*.6);float L=.16+.20*s.w+length(uMove)*.012;p-=dir*L*position.y;
			vec3 w=normalize(cross(dir,cameraPosition-p));float D=length(cameraPosition-p);p+=w*position.x*(.0011+.00055*D);if(p.y<.02||dry(p)||s.x*s.z*1.7>1.7*uK)p.y=-99.;c=lit(p)*(D<1.?.25:1.);e=position.y;gl_Position=projectionMatrix*viewMatrix*vec4(p,1.);}`, fragmentShader: 'varying vec3 c; varying float e; void main(){gl_FragColor=vec4(c*(e*(1.-e)*4.)*.30,1.);}' });
		const o = this.ro = new THREE.Mesh(g, m); o.frustumCulled = false; o.renderOrder = 12; this.v.scene.add(o);
		const k = 520, h = this.sg = new THREE.InstancedBufferGeometry(), t = new Float32Array(k * 4); for (let i = 0; i < t.length; i++) t[i] = Math.random(); h.setAttribute('position', new THREE.BufferAttribute(new Float32Array([-1, 0, 0, 1, 0, 0, 1, 1, 0, -1, 1, 0]), 3)); h.setIndex([0, 1, 2, 0, 2, 3]); h.setAttribute('s', new THREE.InstancedBufferAttribute(t, 4)); h.instanceCount = k;
		const sm = new THREE.ShaderMaterial({ transparent: true, depthWrite: false, blending: THREE.AdditiveBlending, uniforms: u, vertexShader: `attribute vec4 s; uniform float uTime,uBolt,uK; uniform vec4 uDry[6]; varying vec3 c; varying vec3 e; ${LIT} float h(vec2 p){return fract(sin(dot(p,vec2(41.3,289.1)))*43758.5);}
			bool dry(vec3 p){if(p.x>-4.6&&p.x<4.6&&-p.z>-.4&&-p.z<11.6)return true;for(int i=0;i<6;i++)if(p.x>uDry[i].x&&p.x<uDry[i].z&&-p.z>uDry[i].y&&-p.z<uDry[i].w)return true;return false;}
			void main(){float T=uTime*(2.6+s.w)+s.z*9.,l=fract(T),n=floor(T);vec2 r=vec2(h(s.xy+n),h(s.yz-n));vec3 o=vec3(r.x,0.,r.y)*20.;vec3 q=cameraPosition-10.;vec3 p=mod(o-q,vec3(20.))+q;p.y=-p.z>-4.2||-p.z<-16.?.17:.06;if(dry(p)||s.y>uK)p.y=-99.;float z=.05+.05*s.w;vec3 R=normalize(cross(vec3(0,1,0),cameraPosition-p));p+=R*position.x*z*(.4+l)+vec3(0,1,0)*position.y*z*1.3*sin(l*3.14);c=lit(p)*(1.-l);e=vec3(position.xy,l);gl_Position=projectionMatrix*viewMatrix*vec4(p,1.);}`, fragmentShader: 'varying vec3 c,e; void main(){float r=length(vec2(e.x,e.y*.9));float a=smoothstep(.35,.0,abs(r-.62))*.8;gl_FragColor=vec4(c*a*.30,1.);}' });
		const p = this.so = new THREE.Mesh(h, sm); p.frustumCulled = false; p.renderOrder = 11; this.v.scene.add(p);
	}
	train() { this.rideAt = 9; this.rides = 1 - (this.rides || 0); }
	strike(k = 1) { this.bolt = .55 * k; if (this.skyM) this.skyM.uniforms.dir.value = rand(6.28); }
	update(dt, o) { // o: rain 0..1, power of street lamps, flashes allowed, speed vector
		const T = U.uTown.value, u = this.rm?.uniforms; this.rain = lerp(this.rain, o.rain, ease(.7, dt)); U.uRain.value = this.rain; U.uWet.value = .55 + .45 * this.rain; this.bolt = Math.max(0, this.bolt - dt); const b = o.flash ? this.bolt * (Math.sin(this.bolt * 60) > -.2 ? 1.6 : .2) : 0;
		if ((this.boltAt -= dt) <= 0) { this.boltAt = 16 + Math.random() * 30; if (this.rain > .5) { this.strike(); o.thunder?.(); } } const t = U.uTime.value; this.fl = o.flash ? 1 - .10 * (Math.sin(t * 47) > .93) - .5 * (Math.sin(t * .83) + Math.sin(t * 2.17) > 1.72 && Math.sin(t * 61) > 0) : 1;
		this.lampOn = lerp(this.lampOn, o.lamps ?? 1, ease(9, dt)); this.neonOn = lerp(this.neonOn, o.neon ?? 1, ease(12, dt)); T.set(this.lampOn, this.neonOn * this.fl, 1 + b * 7); if (this.skyM) this.skyM.uniforms.bolt.value = b; this.flashNow = b; if (this.d) { if (this.rideAt != null) this.rideAt += dt; this.d.update(this.v.cam, o.clock ?? t, dt); }
		for (const m of surfaces()) if (m.uniforms.uGlow.value > 0) m.uniforms.uGlowOn.value = !m.defines.STREET ? Math.max(U.uPow.value.x, 0) : /Neon|Tube|Red/.test(m.name) ? this.neonOn * this.fl : this.lampOn;
		if (u) { u.uBolt.value = b; u.uK.value = this.rain; this.rg.instanceCount = RAIN[Math.min(3, (o.quality ?? 1) + 1)]; this.ro.visible = this.so.visible = this.rain > .02; if (o.speed) u.uMove.value.copy(o.speed); else if (u) u.uMove.value.set(0, 0, 0); this.dry.slice(0, 6).forEach((d, i) => u.uDry.value[i].set(...d)); }
	}
}
