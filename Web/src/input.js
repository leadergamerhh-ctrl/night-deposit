// Keyboard, mouse, controller and touch become the same list of actions. Held, pressed and released are read once per frame.
// A press shorter than one frame still counts. Whatever is held when the window, the mouse lock or the controller goes away is let go.
import { ACTIONS, opt, keysOf, padOf, dev, touch, familyOf, clamp, lerp, ease, smooth, wrap, el, $, Q } from './core.js';
const names = Object.keys(ACTIONS), down = new Map(), tapped = new Set(), stale = new Set(), now = {}, was = {}, raw = {}, edge = {}, gone = {}, HOLD = Q.has('hold'), T0 = () => performance.now();
for (const n of names) now[n] = was[n] = raw[n] = edge[n] = gone[n] = false;
const latch = { crouch: false, sprint: false, aim: false }, STICKY = [['crouch', 'holdCrouch', 'padHoldCrouch'], ['sprint', 'holdSprint', 'padHoldSprint'], ['aim', 'holdAim', 'padHoldAim']];
export const io = { ax: 0, ay: 0, lx: 0, ly: 0, rx: 0, ry: 0, gas: 0, brake: 0, steer: 0, trig: [0, 0], wheel: 0, turned: 0, usedMouse: false, locked: false, drag: HOLD, lostAt: -1e9, latch, set: 'foot', where: null, playing: () => false, onKey2: null, onBlur: null, onAny: null, onPad: null, grab: null, ate: false, pad: null };
export const is = n => now[n], hit = n => edge[n], rel = n => gone[n];
const view = $('#view'), M = { x: 0, y: 0, sum: 0, at: 0, act: 0 }, P = { i: -1, b: [], old: [], a: [0, 0, 0, 0], stale: [], L: [0, 0], R: [0, 0], rest: [0, 0, 0, 0], act: -1e9, push: 0 };
const T = { walk: null, look: null, x: 0, y: 0, mx: 0, my: 0, run: false, on: new Map(), tap: new Set() };
export function use(kind) { if (dev.kind === kind) return; dev.kind = kind; dev.stamp++; P.rest = [...P.a]; for (const k of ['key', 'pad', 'touch']) document.body.classList.toggle('dev-' + k, k === kind); }
document.body.classList.add('dev-' + dev.kind);
// ---- keyboard ----
const PRINT = /^(Key|Semicolon|Quote|Comma|Period|Slash|Backslash|Bracket|Backquote|Minus|Equal|IntlBackslash)/, learn = (c, k) => { if (PRINT.test(c) && /^[!-~\u00c0-\u00ff]$/.test(k) && dev.layout[c] !== k.toUpperCase()) { dev.layout[c] = k.toUpperCase(); dev.stamp++; } };
navigator.keyboard?.getLayoutMap?.().then(m => { for (const [c, k] of m) learn(c, k); }).catch(() => {});
const MOVE = ['fwd', 'back', 'left', 'right', 'gas', 'brake', 'steerL', 'steerR'], moves = c => MOVE.some(n => keysOf(n).includes(c));
const press_ = c => { down.set(c, T0()); tapped.add(c); stale.delete(c); M.act = T0(); };
addEventListener('keydown', e => {
	const c = e.code; if (!c || e.isComposing) return; if (io.grab) { e.preventDefault(); e.stopImmediatePropagation(); if (!e.repeat) io.grab('key', c); return; }
	const play = io.playing(); if (!play && e.target.matches?.('input') && !/^(Escape|Tab|Enter|Arrow(Up|Down))$/.test(c)) return; if (play && !/^(F5|F11|F12|Meta|OS)/.test(c) && !e.metaKey) e.preventDefault();
	if (!e.shiftKey && !e.ctrlKey && !e.altKey && e.key) learn(c, e.key); if (e.repeat) { if (play && !down.has(c) && !stale.has(c) && moves(c)) down.set(c, T0()); if (!play) io.onKey2?.(e); return; } // a repeat proves the key is still held after a loss of focus
	use('key'); io.onAny?.(); if (c === 'AltRight') down.delete('ControlLeft'); press_(c); io.onKey2?.(e);
}, true);
addEventListener('keyup', e => { down.delete(e.code); stale.delete(e.code); if (/^(Meta|OS)/.test(e.code)) for (const c of [...down.keys()]) if (!c.startsWith('Mouse')) down.delete(c); }, true);
addEventListener('beforeunload', e => { if (io.playing() && (down.has('ControlLeft') || down.has('ControlRight'))) e.preventDefault(); }); // crouching with Ctrl and walking with W would close the page
// ---- leaving and coming back ----
const drop = () => { down.clear(); tapped.clear(); stale.clear(); T.walk = T.look = null; T.x = T.y = T.mx = T.my = 0; T.run = false; T.on.clear(); T.tap.clear(); M.x = M.y = 0; P.stale = P.b.slice(); latch.sprint = latch.aim = false; for (const b of document.querySelectorAll('#touch .on')) b.classList.remove('on'); };
addEventListener('blur', () => { drop(); io.onBlur?.(); }); document.addEventListener('visibilitychange', () => { if (document.hidden) { drop(); io.onBlur?.(); } });
export const calm = () => { for (const c of down.keys()) if (!moves(c)) stale.add(c); tapped.clear(); T.tap.clear(); P.stale = P.b.slice(); M.x = M.y = T.mx = T.my = 0; latch.crouch = latch.sprint = latch.aim = false; for (const n of names) now[n] = was[n] = raw[n] = edge[n] = gone[n] = false; };
// ---- mouse ----
let lockAt = -1e9, own = false, touchAt = -1e9, refused = 0, asked = false; const mine = t => t === view || t === window || t === document || !t.closest?.('#screen,#touch'), ghost = e => e.sourceCapabilities?.firesTouchEvents || T0() - touchAt < 900; // the mouse a touch screen pretends to have
const ask = r => { let p; try { p = view.requestPointerLock(r ? { unadjustedMovement: true } : undefined); } catch { return failed(); } p?.catch?.(e => r && e.name === 'NotSupportedError' ? ask(false) : failed()); }, failed = () => { if (asked) { asked = false; refused++; } io.drag = true; };
export const lock = click => { if (HOLD || dev.kind !== 'key' || !view.requestPointerLock || document.pointerLockElement === view) return; lockAt = T0(); asked = click === true; const at = lockAt; ask(opt.rawMouse); setTimeout(() => { if (lockAt === at && !io.locked) failed(); }, 1000); }, unlock = () => { own ||= !!document.pointerLockElement; document.exitPointerLock?.(); };
document.addEventListener('pointerlockerror', () => failed()); document.addEventListener('pointerlockchange', () => { const l = document.pointerLockElement === view, lost = io.locked && !l; io.locked = l; M.x = M.y = 0; if (l) { own = asked = false; io.drag = false; refused = 0; if (!io.playing()) unlock(); /* granted late, when a menu is already open */ } const me = own; if (!l) own = false; if (lost) { io.lostAt = T0(); if (!me) { drop(); io.onBlur?.(true); } } });
addEventListener('mousedown', e => {
	if (io.grab) { e.preventDefault(); e.stopImmediatePropagation(); if (!e.button) io.quiet = T0(); io.grab('key', 'Mouse' + e.button); return; } if (ghost(e) || !mine(e.target)) return;
	use('key'); io.onAny?.(); if (e.button) e.preventDefault(); if (io.playing() && !io.locked && !HOLD) { if (refused < 4 && T0() - lockAt > 1300) lock(true); if (!io.drag) return; } press_('Mouse' + e.button);
}, true);
addEventListener('click', e => { if (T0() - (io.quiet ?? -1e9) < 600) { io.quiet = -1e9; e.preventDefault(); e.stopImmediatePropagation(); } }, true); // the click that was just given to an action
addEventListener('mouseup', e => { if (e.button > 2) e.preventDefault(); down.delete('Mouse' + e.button); stale.delete('Mouse' + e.button); }, true); addEventListener('contextmenu', e => e.preventDefault());
addEventListener('mousemove', e => {
	if (ghost(e)) return; const t = T0(), dx = clamp(e.movementX || 0, -400, 400), dy = clamp(e.movementY || 0, -400, 400); if (dev.kind !== 'key') { M.sum = t - M.at > 250 ? 0 : M.sum; M.at = t; M.sum += Math.abs(dx) + Math.abs(dy); if (M.sum < 14 || t - P.act < 350) return; use('key'); } // a bumped desk is not a change of hands
	M.act = t; if (io.playing() && (io.locked || io.drag)) { M.x += dx; M.y += dy; }
});
let roll = 0, rollAt = 0; addEventListener('wheel', e => { const c = e.deltaY > 0 ? 'WheelDown' : 'WheelUp'; if (io.grab) { io.grab('key', c); return; } if (!io.playing()) return; const t = T0(); if (t - rollAt > 200) roll = 0; rollAt = t; roll += e.deltaY * [1, 33, 400][e.deltaMode]; if (Math.abs(roll) < 40) return; roll = 0; use('key'); M.act = t; io.wheel += Math.sign(e.deltaY); tapped.add(c); tapped.add('Wheel'); }, { passive: true });
// ---- touch: the left half walks from wherever the thumb lands, the rest of the glass looks, and buttons can be dragged to aim ----
const BTN = { fire: ['Fire', 26, 104, 86], aim: ['Aim', 122, 150, 62], use: ['Use', 122, 74, 66], crouch: ['Crouch', 40, 28, 62], reload: ['Reload', 32, 202, 56], swap: ['Gun', 104, 224, 54], melee: ['Hit', 196, 32, 54], bag: ['Throw', 198, 100, 58], kit: ['Kit', 198, 100, 54], gadget: ['Gadget', 196, 168, 54], order: ['Order', 270, 44, 54], shout: ['Shout', 338, 44, 54], mask: ['Mask', 26, 104, 86], map: ['Map', 74, -14, 48], pause: ['Pause', 14, -14, 48], gas: ['Gas', 26, 60, 92], brake: ['Brake', 134, 34, 74], jump: ['Slide', 134, 122, 60], look: ['Back', 222, 34, 52], horn: ['Horn', 222, 100, 52], leave: ['Get out', 222, 166, 56], view: ['View', 60, 176, 52] };
export function touchShow(list) { if (dev.kind !== 'touch') return; for (const n of ['aim', 'crouch']) if (T['lit' + n] !== latch[n]) { T['lit' + n] = latch[n]; document.querySelector(`#touch [data-t=${n}]`)?.classList.toggle('lit', latch[n]); } if (T.shown === list) return; T.shown = list; const L = list.split(' '); for (const b of document.querySelectorAll('#touch [data-t]')) b.hidden = !L.includes(b.dataset.t); }
{
	const box = $('#touch'), s = box?.querySelector('#stick'), R = 52; if (box) for (const [a, [t, x, y, d]] of Object.entries(BTN)) { const b = el('button', '', t); b.dataset.t = a; b.hidden = true; b.style.cssText = `right:calc(${x}px + env(safe-area-inset-right));${y < 0 ? 'top' : 'bottom'}:calc(${Math.abs(y)}px + env(safe-area-inset-${y < 0 ? 'top' : 'bottom'}));width:${d}px;height:${d}px`; box.append(b); }
	const home = () => { if (s) { s.style.transform = ''; s.firstElementChild.style.transform = ''; s.classList.remove('on'); } }, start = e => {
		if (e.pointerType !== 'touch') return; touchAt = T0(); use('touch'); io.onAny?.(); if (!io.playing()) return; const a = e.target.dataset?.t, look = { id: e.pointerId, x: e.clientX, y: e.clientY }; if (a) { T.on.set(e.pointerId, a); T.tap.add(a); e.target.classList.add('on'); T.look = look; e.preventDefault(); return; } if (!mine(e.target) && e.target.id !== 'stick' && e.target.parentElement?.id !== 'stick') return;
		if (e.clientX < innerWidth * .42 && !T.walk) { const b = s?.getBoundingClientRect(); T.walk = { id: e.pointerId, x: e.clientX, y: e.clientY }; if (b) { s.style.transform = `translate(${e.clientX - b.left - b.width / 2}px,${e.clientY - b.top - b.height / 2}px)`; s.classList.add('on'); } } else T.look = look;
	}, move = e => {
		if (T.look?.id === e.pointerId) { T.mx += e.clientX - T.look.x; T.my += e.clientY - T.look.y; T.look.x = e.clientX; T.look.y = e.clientY; }
		if (T.walk?.id === e.pointerId) { let x = (e.clientX - T.walk.x) / R, y = (e.clientY - T.walk.y) / R; const l = Math.hypot(x, y); T.run = l > 1.35 && y < -.5; if (l > 1) { x /= l; y /= l; } const k = l < .12 ? 0 : 1; T.x = x * k; T.y = -y * k; s.firstElementChild.style.transform = `translate(${x * 40}px,${y * 40}px)`; }
	}, end = e => { if (T.look?.id === e.pointerId) T.look = null; if (T.walk?.id === e.pointerId) { T.walk = null; T.x = T.y = 0; T.run = false; home(); } if (e.pointerType === 'touch') touchAt = T0(); if (T.on.has(e.pointerId)) { box.querySelector(`[data-t=${T.on.get(e.pointerId)}]`)?.classList.remove('on'); T.on.delete(e.pointerId); } };
	addEventListener('pointerdown', start, true); addEventListener('pointermove', move); addEventListener('pointerup', end); addEventListener('pointercancel', end); addEventListener('blur', home);
}
// ---- controller ----
const zone = (x, y, dead, curve) => { const l = Math.hypot(x, y); if (l <= dead) return [0, 0]; const k = clamp((l - dead) / (.96 - dead), 0, 1) ** curve / l; return [x * k, y * k]; };
addEventListener('gamepadconnected', e => io.onPad?.(true, e.gamepad.id));
function padRead() {
	const all = [...(navigator.getGamepads?.() || [])], alive = g => g && g.connected !== false; for (const g of all) if (alive(g) && g.index !== P.i && (P.i < 0 || !alive(all[P.i]) || g.buttons.some(b => b.pressed) || Math.hypot(g.axes[0] || 0, g.axes[1] || 0) > .6)) { if (P.i < 0 || !alive(all[P.i]) || T0() - P.act > 500) { P.i = g.index; P.stale = []; P.b = []; break; } }
	const g = all[P.i], ok = alive(g); P.old = P.b; if (!ok) { if (P.i >= 0) { P.i = -1; P.b = []; P.a = [0, 0, 0, 0]; P.stale = []; latch.sprint = latch.aim = false; io.pad = null; if (dev.pad) { use(touch ? 'touch' : 'key'); io.onPad?.(false); if (io.playing()) io.onBlur?.('pad'); } } P.L = P.R = [0, 0]; return; }
	io.pad = g; const f = familyOf(g.id || ''); if (f !== dev.family) { dev.family = f; dev.stamp++; } P.b = g.buttons.map((b, i) => b.value > (P.old[i] ? .25 : .35) || b.pressed && !(b.value > 0 && b.value < .2)); P.a = [0, 1, 2, 3].map(i => g.axes[i] || 0); for (const i in P.stale) if (!P.b[i]) P.stale[i] = false;
	const t = T0(), fresh = P.b.findIndex((b, i) => b && !P.old[i]), far = Math.max(Math.hypot(P.a[0], P.a[1]), Math.hypot(P.a[2], P.a[3])), moved = Math.max(...P.a.map((v, i) => Math.abs(v - P.rest[i]))), quiet = t - M.act > 350 && !down.size;
	if (fresh >= 0) { P.act = t; use('pad'); io.onAny?.(); if (io.grab) { io.ate = true; io.grab('pad', fresh); } } else if (P.b.some(Boolean) || far > .3 && dev.pad) P.act = t; else if (!dev.pad && far > .45 && moved > .25 && quiet) { P.act = t; use('pad'); } // a stick that hangs to one side never takes over by itself
	const A = opt.swapSticks ? [2, 3, 0, 1] : [0, 1, 2, 3]; P.L = zone(P.a[A[0]], P.a[A[1]], opt.deadL, 1.15); P.R = zone(P.a[A[2]], P.a[A[3]], opt.deadR, opt.padCurve);
}
// ---- once per frame ----
const held = c => c ? tapped.has(c) || down.has(c) && !stale.has(c) : false, keyed = n => { const k = keysOf(n); return held(k[0]) || held(k[1]) || n === 'pause' && held('Escape'); }, since = n => Math.max(...keysOf(n).map(c => held(c) ? down.get(c) || 1 : 0)), padded = n => { const b = padOf(n); return !!P.b[b] && !P.stale[b]; }, src = {}, mem = { crouch: 9, idle: 0, still: 9 };
const axis = (a, b) => { const p = since(a), q = since(b); return p > q ? 1 : q > p ? -1 : 0; }; // both at once: the later key wins
export function poll(dt) { // when the controls change, what was held before is let go and what is pressed in this very frame counts
	io.ate = false; padRead(); const set = io.where?.() || 'foot'; if (set !== io.set) { io.set = set; for (const c of down.keys()) if (!moves(c) && !tapped.has(c)) stale.add(c); P.stale = P.b.map((b, i) => b && !!P.old[i]); latch.sprint = latch.aim = latch.crouch = false; } const car = set === 'car', touched = n => T.tap.has(n) || [...T.on.values()].includes(n);
	for (const n of names) {
		was[n] = raw[n]; const s = src[n] ||= [false, false, false, false], o = s.slice(), on = ACTIONS[n][4] === 'all' || ACTIONS[n][4] === set; s[0] = on && keyed(n); s[1] = on && padded(n); s[2] = on && touched(n); s[3] = down.has('test:' + n); raw[n] = s[0] || s[1] || s[2] || s[3]; edge[n] = raw[n] && !was[n] || on && keysOf(n).some(c => c && tapped.has(c)); gone[n] = was[n] && !raw[n]; now[n] = raw[n]; s.rise = s.map((v, i) => v && !o[i]);
	}
	let x = car ? 0 : axis('right', 'left') + P.L[0] + T.x, y = car ? 0 : axis('fwd', 'back') - P.L[1] + T.y; const l = Math.hypot(x, y); if (l > 1) { x /= l; y /= l; } io.ax = x; io.ay = y; mem.crouch += dt; if (edge.crouch) mem.crouch = 0; mem.still = y > .3 ? 0 : mem.still + dt;
	if (car) { io.gas = Math.max(raw.gas && (src.gas[0] || src.gas[2] || src.gas[3]) ? 1 : 0, src.gas[1] ? io.pad.buttons[padOf('gas')].value || 1 : 0); io.brake = Math.max(src.brake[0] || src.brake[2] || src.brake[3] ? 1 : 0, src.brake[1] ? io.pad.buttons[padOf('brake')].value || 1 : 0); io.steer = clamp(axis('steerR', 'steerL') + P.L[0] * Math.abs(P.L[0]) ** .35 + T.x + (now.steerR && src.steerR[3] ? 1 : 0) - (now.steerL && src.steerL[3] ? 1 : 0), -1, 1); io.ax = io.steer; io.ay = io.gas - io.brake; } else io.gas = io.brake = io.steer = 0; io.trig[0] = io.brake; io.trig[1] = io.gas;
	for (const [n, hk, hp] of STICKY) { const s = src[n], hold = [opt[hk], opt[hp], false, true], r = s.rise; if (r.some((v, i) => v && hold[i])) latch[n] = false; if (r.some((v, i) => v && !hold[i]) || edge[n] && s[0] && !hold[0] && !r[0]) { latch[n] = !latch[n]; if (n === 'sprint') mem.still = 0; } now[n] = latch[n] || s.slice(0, 4).some((v, i) => v && hold[i]) || n === 'sprint' && T.run && !car; }
	if (latch.sprint && (mem.still > .35 || edge.fire || now.aim && edge.aim || (latch.crouch || mem.slid) && mem.crouch > .2 && mem.crouch < .7)) { latch.sprint = false; now.sprint = src.sprint[0] && opt.holdSprint; } if (now.sprint && edge.sprint && latch.aim) latch.aim = now.aim = false;
	const slides = io.slide?.() > 0; if (slides && latch.crouch) mem.slid = true; if (mem.slid) { if (slides) latch.crouch = now.crouch = !(now.sprint && y > .3 && !now.aim); else mem.slid = false; } // a slide knows its own end: whoever still runs then stands up in that very step, at any frame rate
	if (latch.crouch && now.sprint && y > .3 && !now.aim && mem.crouch > .7) latch.crouch = now.crouch = false; // running stands you up; the crouch of a slide stays until then
	const ms = .0021 * (opt.touchSens * 2.3), mk = .0021 * opt.sens; V.mx = -(M.x * mk + T.mx * ms); V.my = -(M.y * mk * (opt.invert ? -1 : 1) + T.my * ms); V.rx = P.R[0]; V.ry = P.R[1]; io.rx = V.rx; io.ry = V.ry; const q = opt.padInvert ? -1 : 1; io.lx = V.mx - V.rx * dt * 3.4 * opt.padSens; io.ly = V.my - V.ry * dt * 2.3 * opt.padSens * q; io.usedMouse = M.x || M.y || T.mx || T.my ? true : false; M.x = M.y = T.mx = T.my = 0; io.turned = io.wheel; io.wheel = 0; tapped.clear(); T.tap.clear();
}
// ---- how far to turn this frame, in radians ----
const V = { mx: 0, my: 0, rx: 0, ry: 0, aim: 0, turn: 0, id: null, a: 0, p: 0 }, out = [0, 0], EMPTY = [];
// aiming; fov: the camera's now, so a scope turns as fast on the screen as the bare eye; x, y, h, yaw, pitch: where you stand and look; foes: [{ x, y, id, h }]; sees(foe).
export function look(dt, { aiming = false, fov = opt.fov, x = 0, y = 0, h = 1.62, yaw = 0, pitch = 0, foes = null, sees = null } = {}) {
	V.aim = lerp(V.aim, aiming ? 1 : 0, ease(18, dt)); const zoom = Math.min(1, Math.tan(fov * Math.PI / 360) / Math.tan(opt.fov * Math.PI / 360)), m = zoom * lerp(1, opt.aimSens, V.aim), full = Math.hypot(V.rx, V.ry) > .95 && !aiming; V.turn = clamp(V.turn + (full ? dt / .4 : -dt / .12), 0, 1); // a stick held to the edge turns faster after a moment
	const s = dt * zoom * lerp(opt.padSens, opt.padAimSens, V.aim); let sx = -V.rx * s * 3.4 * (1 + .5 * smooth(V.turn)), sy = -V.ry * s * 2.3 * (opt.padInvert ? -1 : 1);
	if (dev.pad && opt.aimHelp > 0 && foes) [sx, sy] = help(sx, sy, dt, { aiming, x, y, h, yaw, pitch, foes, sees, zoom }); else V.id = null; out[0] = V.mx * m + sx; out[1] = V.my * m + sy; return out;
}
// Controller only. Near somebody in plain sight the stick grows heavier and follows a part of his movement; it never turns the view while both sticks rest.
function help(sx, sy, dt, o) {
	let b = null, bm = 1, ba = 0, bp = 0; for (const q of o.foes || EMPTY) { const dx = q.x - o.x, dy = q.y - o.y, D = Math.hypot(dx, dy); if (D > 40 || D < .6) continue; const a = wrap(Math.atan2(-dx, dy) - o.yaw), p = Math.atan2((q.h ?? 1.25) - o.h, D) - o.pitch, w = Math.max(.035, .05 * (.4 + .6 * o.zoom) + .42 / D), n = Math.hypot(a, p * .8) / w; if (n < bm && (!o.sees || o.sees(q))) { b = q; bm = n; ba = a; bp = p; } }
	if (!b) { V.id = null; return [sx, sy]; } const k = clamp(opt.aimHelp, 0, 1.5), near = smooth((1 - bm) * 1.6), A = ba + o.yaw, B = bp + o.pitch, push = Math.hypot(V.rx, V.ry), away = push > .3 && sx * ba + sy * bp < 0 ? .35 : 1, on = push > .02 || Math.hypot(io.ax, io.ay) > .3 ? k * near * away : 0; sx *= 1 - .48 * k * near * away; sy *= 1 - .48 * k * near * away;
	if (V.id === b.id && on) { const c = 1.2 * dt; sx += clamp(wrap(A - V.a), -c, c) * Math.min(.7, .45 * on); sy += clamp(B - V.p, -c, c) * Math.min(.7, .3 * on); } V.id = b.id; V.a = A; V.p = B; const r = Math.min(.5, dt * on * (o.aiming ? 2.4 : 1.1)); return [sx + clamp(ba, -.08, .08) * r, sy + clamp(bp, -.08, .08) * r * .7];
}
export const P_ = () => ({ b: P.b, a: P.a, old: P.old, L: P.L, R: P.R });
let thumpAt = 0; export function thump(strong, weak, ms) { if (!opt.vibrate || !dev.pad || T0() < thumpAt && strong + weak < io.last) return; io.last = strong + weak; thumpAt = T0() + ms; try { io.pad?.vibrationActuator?.playEffect?.('dual-rumble', { duration: ms, strongMagnitude: clamp(strong, 0, 1), weakMagnitude: clamp(weak, 0, 1) })?.catch?.(() => {}); } catch { /* no motor */ } }
export const press = (n, on = true) => { if (on) down.set('test:' + n, T0()); else down.delete('test:' + n); }; // for tests
