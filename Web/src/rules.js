// The compiled rules, read into plain objects. The lists below name the numbers in the order Web/bridge_job.cpp writes them.
export const STATE = 'stage clock x y yaw health armour down masked gun mag reserve spread kickP kickY busyKind busy offer offerWith bagKind wave phase phaseLeft police hostages ropes drill drillState power loaded needed left cash clockDue heat carState carX carY carYaw rain train goal goalX goalY speed crouched aiming hidden suspicion noise offerTime offerX offerY dial dialAt dialDone safeOpen whisper door0 door1 door2 back shutter powerBack mag2 reserve2 slot kits deploy reloadLeft switch stamina tear hurtAgo stun mask downLeft reviveFor sprinting taken inCar key carIn punches loudFor page crewIn ourClock tools tool0 tool1 tool2 tool3 took0 took1 took2 took3 shelf0 shelf1 shelf2 shelf3 shelf4 bell called reloadTime meleeIn gun2 downs shopOpen lineCut watchman light roam foot entering armoured skylight grate loud'.split(' ');
export const MORE = 'eyeH floor velX velY slide climb climbH lean air rise wet gray corner aimIn stride landing breath lookUp leaf0 leaf1 leaf2 leaf3 leaf4 leaf5 leaf6 leaf7 wait'.split(' '); // behind the 18 crew numbers
export const DRIVE = 'in speed rpm gear shift slip health heat known seen unseen getaway homeX homeY boxed entering leaving eyeX eyeY eyeZ lookX lookY lookZ fov roll shake near bags surface impact atHome pursuers block blockX blockY loseAfter lost canLeave throttle id x y chaseFor lastX lastY forceOut steer booth indoors'.split(' ');
export const DO = 'None MaskOn MaskOff PryBack Skylight Grate SmashFront CrankShutter OpenDoor Lever CutLine PunchClock Takedown KnockOver PlaceDrill FixDrill Dial TakeSafe Smash BagGoods PickBag LoadBag Tie Trade Revive EnterCar UseDoctor UseCrate CutBattery ReturnGadget'.split(' ');
export const GOAL = 'None Look GetIn Safe Drill FixDrill Power Loot Bags Hold Car Revive Drive Clock'.split(' ');
export const STAGE = 'look quiet loud getaway paid lost'.split(' '), PHASE = 'none first warning assault pause'.split(' ');
export const BTN = { fire: 1, aim: 2, sprint: 4, crouch: 8, use: 16, reload: 32, shout: 64, bag: 128, mask: 256, melee: 512, kit: 1024, gadget: 2048 };
export const CAR = 'id model x y yaw speed'.split(' ');
export class Rules {
	static async load() {
		if (!window.NickelJob) await new Promise((y, n) => { const s = document.createElement('script'); s.src = 'build/job.js'; s.onload = y; s.onerror = () => n(new Error('build/job.js is missing')); document.head.append(s); });
		const real = window.fetch, raw = u => { const b = atob(u.slice(u.indexOf(',') + 1)), a = new Uint8Array(b.length); for (let i = 0; i < b.length; i++) a[i] = b.charCodeAt(i); return a; };
		window.fetch = (u, o) => String(u).startsWith('data:') ? Promise.resolve(new Response(raw(String(u)), { headers: { 'content-type': 'application/wasm' } })) : real(u, o); let m; try { m = await window.NickelJob(); } finally { window.fetch = real; }
		return new Rules(m);
	}
	constructor(m) {
		this.m = m; this.s = Object.fromEntries([...STATE, ...MORE].map(k => [k, 0])); this.d = Object.fromEntries(DRIVE.map(k => [k, 0])); this.crew = [0, 1, 2].map(() => ({ health: 1, armour: 1, task: 0, downLeft: 0, bag: 0, order: 0 })); this.scores = [0, 1, 2, 3].map(() => ({ state: 0, t: 0, got: 0, need: 6, eyes: 1, x: 0, y: 0, paid: 0 }));
		this.names = JSON.parse(m.UTF8ToString(m._nj_names())); const j = this.names.job; this.cue = j.cues || j.cue || []; this.line = j.lines || j.line || []; this.guns = this.names.guns; this.route = []; this.live = false;
	}
	begin(o) { this.m._nj_begin(o.seed, o.level, o.gun, o.deploy, o.gray ? -9 : o.bag || 0, o.tricks || 0, o.openFor ?? -1); this.live = true; this.read(); }
	arr(f) { return [this.m.HEAPF32, this.m[f]() >> 2]; }
	tick(dt) { this.m._nj_tick(dt); }
	read() {
		let [H, p] = this.arr('_nj_state'); const s = this.s; for (let i = 0; i < STATE.length; i++) s[STATE[i]] = H[p + i]; for (let i = 0; i < 3; i++) { const c = this.crew[i], q = p + STATE.length + i * 6; c.health = H[q]; c.armour = H[q + 1]; c.task = H[q + 2]; c.downLeft = H[q + 3]; c.bag = H[q + 4]; c.order = H[q + 5]; } for (let i = 0; i < MORE.length; i++) s[MORE[i]] = H[p + STATE.length + 18 + i];
		[H, p] = this.arr('_nj_drive'); const d = this.d; for (let i = 0; i < DRIVE.length; i++) d[DRIVE[i]] = H[p + i]; for (let i = 0; i < 4; i++) { const c = this.scores[i], q = p + DRIVE.length + i * 8; c.state = H[q]; c.t = H[q + 1]; c.got = H[q + 2]; c.need = H[q + 3]; c.eyes = H[q + 4]; c.x = H[q + 5]; c.y = H[q + 6]; c.paid = H[q + 7]; } return s;
	}
	each(f, n, fn) { const [H, p] = this.arr(f), c = H[p]; for (let i = 0; i < c; i++) fn(H, p + 1 + i * n, i); return c; } // fn(numbers, start): no objects are made
	people(fn) { return this.each('_nj_people', 12, fn); } things(fn) { return this.each('_nj_things', 7, fn); } cues(fn) { return this.each('_nj_cues', 9, fn); }
	cars(fn) { return this.each('_nj_cars', this.names.carFields, fn); } walkers(fn) { return this.each('_nj_walkers', 12, fn); } driveCues(fn) { return this.each('_nj_drive_cues', 5, fn); }
	way() { const [H, p] = this.arr('_nj_route'), n = H[p]; this.route.length = 0; for (let i = 0; i < n; i++) this.route.push([H[p + 1 + i * 2], H[p + 2 + i * 2]]); return this.route; }
	input(x, y, yaw, pitch, b) { this.m._nj_input(x, y, yaw, pitch, b); } wheel(t, s, h, o) { this.m._nj_wheel(t, s, h ? 1 : 0, o ? 1 : 0); }
	result() { const r = JSON.parse(this.m.UTF8ToString(this.m._nj_result())); return { ...r, stage: r.won ? 'paid' : 'lost', copsDown: r.police, civHurt: r.civilians }; }
	save(cash) { return this.m.UTF8ToString(this.m._nj_save(cash)); }
	load(text) { return this.m.ccall('nj_load', 'number', ['string'], [text]); } // the cash, or -1 when the text is damaged
}
for (const [js, c] of Object.entries({ roam: 'nj_roam', place: 'nj_place', gun: 'nj_gun', order: 'nj_order', pick: 'nj_pick', dial: 'nj_dial', handle: 'nj_handle', leaveDial: 'nj_leave_dial', leaveCar: 'nj_leave_car', horn: 'nj_horn', combo: 'nj_combo', walls: 'nj_walls', ground: 'nj_kind', counters: 'nj_counters', belief: 'nj_belief', night: 'nj_night', rest: 'nj_rest', forget: 'nj_forget', finish: 'nj_finish' })) Rules.prototype[js] = function (...a) { return this.m['_' + c](...a.map(Number)); };
Rules.prototype.map = function () { const [H, p] = this.arr('_nj_map'), R = H[p], B = H[p + 1], roads = [], boxes = []; let q = p + 2; for (let i = 0; i < R; i++, q += 4) roads.push([...H.slice(q, q + 4)]); for (let i = 0; i < B; i++, q += 5) boxes.push([...H.slice(q, q + 5)]); return { roads, boxes, x0: Math.min(...roads.map(r => r[0])) - 4, y0: Math.min(...roads.map(r => r[1])) - 4, x1: Math.max(...roads.map(r => r[2])) + 4, y1: Math.max(...roads.map(r => r[3])) + 4 }; };
Rules.prototype.boxes = function () { const [H, p] = this.arr('_nj_boxes'), L = []; for (let i = 0, q = p + 1; i < H[p]; i++, q += 8) L.push(H.slice(q, q + 8)); return L; };
Rules.prototype.stand = function (f) { const [H, p] = this.arr('_nj_stand'), n = H[p + 1]; for (let i = 0; i < n; i++) f(i, H[p + 2 + i]); return H[p]; };
