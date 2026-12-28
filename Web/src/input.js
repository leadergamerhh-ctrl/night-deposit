// Keyboard, mouse, controller and touch become the same list of actions. Held, pressed and released are read once per frame.
import { ACTIONS, opt, keyOf, padOf, dev, touch, clamp, $ } from './core.js';
const down = new Set(), names = Object.keys(ACTIONS), now = {}, was = {}; for (const n of names) now[n] = was[n] = false;
export const io = { mx: 0, my: 0, ax: 0, ay: 0, lx: 0, ly: 0, wheel: 0, locked: false, drag: false, latch: { crouch: false, sprint: false, aim: false }, playing: () => false, onKey: null, onBlur: null, onAny: null, grab: null, stickMenu: [0, 0], tilt: 0 };
export const is = n => now[n], hit = n => now[n] && !was[n], rel = n => !now[n] && was[n];
const view = $('#view'), set = (c, on) => { if (on) down.add(c); else down.delete(c); };
export const lock = () => { if (touch || !view.requestPointerLock) return; try { view.requestPointerLock()?.catch?.(() => { io.drag = true; }); } catch { io.drag = true; } };
export const unlock = () => document.exitPointerLock?.();
addEventListener('keydown', e => {
	if (io.grab) { e.preventDefault(); io.grab('key', e.code); return; } if (e.target.matches?.('input') && !/^(Escape|Tab)$/.test(e.code)) { if (!/Arrow(Up|Down)/.test(e.code)) return; } if (io.playing() && /^(Tab|Space|Arrow|Alt|F1|Quote|Slash)/.test(e.code)) e.preventDefault(); if (e.repeat && io.playing()) return; dev.pad = false; io.onAny?.(); if (!e.repeat) set(e.code, true); io.onKey2?.(e); io.onKey?.(e);
});
addEventListener('keyup', e => set(e.code, false)); addEventListener('blur', () => { down.clear(); io.onBlur?.(); }); document.addEventListener('visibilitychange', () => { if (document.hidden) { down.clear(); io.onBlur?.(); } });
document.addEventListener('pointerlockchange', () => { const l = document.pointerLockElement === view; if (!l && io.locked) io.onBlur?.(true); io.locked = l; }); document.addEventListener('pointerlockerror', () => { io.drag = true; });
view.addEventListener('mousedown', e => { dev.pad = false; io.onAny?.(); if (io.grab) return io.grab('key', 'Mouse' + e.button); if (io.playing() && !io.locked && !io.drag && !touch) { lock(); return; } set('Mouse' + e.button, true); if (e.button === 1) e.preventDefault(); });
addEventListener('mouseup', e => set('Mouse' + e.button, false)); addEventListener('contextmenu', e => e.preventDefault());
addEventListener('mousemove', e => { if (io.locked || io.drag && io.playing()) { const c = 260; io.mx += clamp(e.movementX, -c, c); io.my += clamp(e.movementY, -c, c); } });
addEventListener('wheel', e => { if (io.playing()) io.wheel += Math.sign(e.deltaY); }, { passive: true });

// Touch: left thumb walks, right thumb looks, buttons do the rest.
const T = { walk: null, look: null, x: 0, y: 0 };
if (touch) {
	document.body.classList.add('touching'); const s = $('#stick'); view.addEventListener('pointerdown', e => { io.onAny?.(); T.look = { id: e.pointerId, x: e.clientX, y: e.clientY }; }); s?.addEventListener('pointerdown', e => { T.walk = e.pointerId; e.preventDefault(); });
	addEventListener('pointermove', e => { if (T.look?.id === e.pointerId) { io.mx += (e.clientX - T.look.x) * 2.3; io.my += (e.clientY - T.look.y) * 2.3; T.look.x = e.clientX; T.look.y = e.clientY; } if (T.walk === e.pointerId) { const b = s.getBoundingClientRect(); let x = (e.clientX - b.left - b.width / 2) / 50, y = (e.clientY - b.top - b.height / 2) / 50; const l = Math.hypot(x, y); set('touch:sprint', l > 1.4); if (l > 1) { x /= l; y /= l; } T.x = x; T.y = -y; s.firstElementChild.style.transform = `translate(${x * 40}px,${y * 40}px)`; } });
	const up = e => { if (T.look?.id === e.pointerId) T.look = null; if (T.walk === e.pointerId) { T.walk = null; T.x = T.y = 0; set('touch:sprint', false); s.firstElementChild.style.transform = ''; } for (const n of names) if (e.target?.dataset?.t === n) set('touch:' + n, false); }; addEventListener('pointerup', up); addEventListener('pointercancel', up); for (const b of document.querySelectorAll('#touch [data-t]')) b.addEventListener('pointerdown', () => set('touch:' + b.dataset.t, true));
}
let P = { b: [], a: [0, 0, 0, 0] }, thumpAt = 0;
const zone = (x, y) => { const l = Math.hypot(x, y); if (l < .14) return [0, 0]; const k = Math.min(1, (l - .14) / .82) / l; return [x * k, y * k]; };
export function poll(dt) {
	for (const n of names) was[n] = now[n]; const g = [...(navigator.getGamepads?.() || [])].find(Boolean); P.old = P.b; P.b = g ? g.buttons.map(b => b.pressed || b.value > .35) : []; P.a = g ? [...g.axes] : [0, 0, 0, 0]; io.pad = g; const L = zone(P.a[0] || 0, P.a[1] || 0), R = zone(P.a[2] || 0, P.a[3] || 0); if (g && (P.b.some(Boolean) || L[0] || L[1] || R[0] || R[1])) { if (!dev.pad) { dev.pad = true; io.onAny?.(); } if (io.grab) { const i = P.b.indexOf(true); if (i >= 0) io.grab('pad', i); } }
	const k = n => down.has(keyOf(n)) || (ACTIONS[n][2] && down.has(ACTIONS[n][2])) || down.has('touch:' + n) || !!P.b[padOf(n)], latch = io.latch; for (const n of names) now[n] = k(n);
	for (const [n, holds] of [['crouch', opt.holdCrouch], ['sprint', opt.holdSprint && !dev.pad], ['aim', opt.holdAim]]) { if (holds) { latch[n] = now[n]; continue; } const raw = now[n]; if (raw && !io['raw' + n]) latch[n] = !latch[n]; io['raw' + n] = raw; now[n] = latch[n]; }
	const a = (n, m) => (down.has(keyOf(n)) || down.has(ACTIONS[n][2]) ? 1 : 0) - (down.has(keyOf(m)) || down.has(ACTIONS[m][2]) ? 1 : 0); let x = a('right', 'left') + L[0] + T.x, y = a('fwd', 'back') - L[1] + T.y; const l = Math.hypot(x, y); if (l > 1) { x /= l; y /= l; } io.ax = x; io.ay = y; io.trig = g ? [g.buttons[6]?.value || 0, g.buttons[7]?.value || 0] : [0, 0]; if (Math.abs(x) + Math.abs(y) < .3 && dev.pad && latch.sprint && !opt.holdSprint) latch.sprint = false; if (y < .2 && dev.pad) latch.sprint = false;
	const inv = opt.invert ? -1 : 1, s = .0021 * opt.sens, c = v => Math.sign(v) * Math.abs(v) ** 1.7; io.lx = -io.mx * s - c(R[0]) * dt * 3.3 * opt.sens; io.ly = (-io.my * s - c(R[1]) * dt * 2.3 * opt.sens) * inv; io.rx = R[0]; io.ry = R[1]; io.usedMouse = Math.abs(io.mx) + Math.abs(io.my) > 0; io.mx = io.my = 0; const w = io.wheel; io.wheel = 0; io.turned = w; if (w && keyOf('swap') !== 'x') now.swap = now.swap || false;
}
export const P_ = () => ({ b: P.b, a: P.a, old: P.old || [] });
export const calm = () => { down.clear(); io.latch.crouch = io.latch.sprint = io.latch.aim = false; for (const n of names) now[n] = was[n] = false; };
export function thump(strong, weak, ms) { if (!opt.vibrate || !dev.pad || performance.now() < thumpAt && strong + weak < io.last) return; io.last = strong + weak; thumpAt = performance.now() + ms; try { io.pad?.vibrationActuator?.playEffect?.('dual-rumble', { duration: ms, strongMagnitude: clamp(strong, 0, 1), weakMagnitude: clamp(weak, 0, 1) })?.catch?.(() => {}); } catch { /* no motor */ } }
export const press = (n, on = true) => set('touch:' + n, on); // for tests
