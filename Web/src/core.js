// Small helpers, options, and the list of things a player can do.
export const $ = s => document.querySelector(s), Q = new URLSearchParams(location.search);
export const clamp = (v, a, b) => Math.min(b, Math.max(a, v)), lerp = (a, b, k) => a + (b - a) * k, ease = (r, dt) => 1 - Math.exp(-r * dt), smooth = k => { k = clamp(k, 0, 1); return k * k * (3 - 2 * k); };
export const rand = (a = 1, b) => b === undefined ? Math.random() * a : a + Math.random() * (b - a), pick = a => a[Math.floor(Math.random() * a.length)], wrap = a => Math.atan2(Math.sin(a), Math.cos(a));
export const el = (t, c, h) => { const e = document.createElement(t); if (c) e.className = c; if (h !== undefined) e.innerHTML = h; return e; };
export const money = n => '$' + Math.round(n).toLocaleString('en-US'), clock = s => Math.floor(s / 60) + ':' + String(Math.floor(s % 60)).padStart(2, '0');
export const touch = matchMedia('(pointer:coarse)').matches && !Q.has('mouse');
// A spring that settles without bouncing for ever; used by the camera, the gun and the interface.
export class Spring { constructor(k = 180, d = 18) { this.k = k; this.d = d; this.x = 0; this.v = 0; } hit(v) { this.v += v; } step(dt, to = 0) { for (let n = Math.ceil(dt / .012), h = dt / n; n-- > 0;) { this.v += ((to - this.x) * this.k - this.v * this.d) * h; this.x += this.v * h; } return this.x; } }

const PREF = 'nickelrain.options.2', SAVE = 'nickelrain.save.2';
export const store = { get(k) { try { return JSON.parse(localStorage.getItem(k)); } catch { return null; } }, set(k, v) { try { localStorage.setItem(k, JSON.stringify(v)); return true; } catch { return false; } } };
export const DEFAULTS = { master: .8, music: .6, fx: .9, voice: 1, ambience: .8, mute: false, sens: 1, aimSens: .7, invert: false, fov: 78, text: 1, subs: true, shake: 1, flash: true, motion: false, bob: true, noir: false, gfx: touch ? 0 : 1, limit: 0, level: 0, aimHelp: 1, holdAim: true, holdCrouch: false, holdSprint: true, vibrate: true, advice: true, marks: true, contrast: false, gun1: 1, kit: 0, bag: [1, 4], keys: {}, pads: {} };
export const opt = Object.assign(structuredClone(DEFAULTS), store.get(PREF));
export const keepOptions = () => store.set(PREF, opt);

// The save keeps the last good copy beside the new one, and says when it had to use it.
export const FRESH = { v: 2, cash: 0, jobs: 0, guns: [0, 1], tricks: [], finds: [], best: 0, core: '' };
export let save = { ...FRESH }, saveNote = '';
const sum = s => { let h = 7; for (let i = 0; i < s.length; i++) h = (h * 31 + s.charCodeAt(i)) | 0; return h; };
export function writeSave(core) { save.core = core ?? save.core; const old = store.get(SAVE), body = JSON.stringify(save); if (old && sum(old.body) === old.sum) store.set(SAVE + '.backup', old); return store.set(SAVE, { v: 2, body, sum: sum(body) }); }
export function readSave() {
	saveNote = ''; for (const k of [SAVE, SAVE + '.backup']) { const s = store.get(k); if (!s) continue; try { if (typeof s.body === 'string' && sum(s.body) === s.sum) { const b = JSON.parse(s.body); if (b.v === 2) { save = { ...FRESH, ...b }; if (k !== SAVE) saveNote = 'The last save was damaged, so the one before it was opened.'; return true; } } } catch { /* try the backup */ } saveNote = 'The save was damaged and could not be opened.'; }
	save = structuredClone(FRESH); return false;
}
export const wipeSave = () => { save = { ...structuredClone(FRESH), best: save.best }; };

// name: [label, key, second key, controller button]. Controller: 0 A, 1 B, 2 X, 3 Y, 4 LB, 5 RB, 6 LT, 7 RT, 8 View, 9 Menu, 10 LS, 11 RS, 12-15 pad up, down, left, right.
export const ACTIONS = {
	fwd: ['Forward', 'KeyW', 'ArrowUp'], back: ['Back', 'KeyS', 'ArrowDown'], left: ['Left', 'KeyA', 'ArrowLeft'], right: ['Right', 'KeyD', 'ArrowRight'],
	fire: ['Fire', 'Mouse0', '', 7], aim: ['Aim', 'Mouse2', '', 6], use: ['Use, hold to work', 'KeyE', '', 0], reload: ['Reload', 'KeyR', '', 2], swap: ['Change gun', 'KeyQ', 'Wheel', 3],
	sprint: ['Run', 'ShiftLeft', '', 10], crouch: ['Crouch', 'KeyC', 'ControlLeft', 1], melee: ['Hit', 'KeyF', '', 11], mask: ['Mask, hold', 'KeyG', '', 12],
	order: ['Order, hold for more', 'KeyZ', 'Mouse1', 4], shout: ['Shout', 'KeyV', '', 15], bag: ['Throw bag', 'KeyT', '', 5], kit: ['Set down kit', 'KeyX', '', 13], gadget: ['Gadget', 'KeyH', '', 14],
	jump: ['Handbrake', 'Space', '', 5], look: ['Look behind (car)', 'KeyB', '', 11], map: ['Map and orders', 'Tab', '', 8], pause: ['Pause', 'Escape', 'KeyP', 9]
};
export const keyOf = a => opt.keys[a] || ACTIONS[a][1], padOf = a => opt.pads[a] ?? ACTIONS[a][3];
const PADNAME = ['A', 'B', 'X', 'Y', 'LB', 'RB', 'LT', 'RT', 'View', 'Menu', 'LS', 'RS', 'Up', 'Down', 'Left', 'Right'];
export const keyName = c => ({ Mouse0: 'Left click', Mouse1: 'Wheel click', Mouse2: 'Right click', ShiftLeft: 'Shift', ShiftRight: 'Right Shift', ControlLeft: 'Ctrl', AltLeft: 'Alt', Escape: 'Esc', ArrowUp: 'Up', ArrowDown: 'Down', ArrowLeft: 'Left', ArrowRight: 'Right' })[c] || c.replace(/^Key|^Digit/, '');
export const padName = b => PADNAME[b] ?? '';
export const dev = { pad: false }; // what the player touched last
export const label = a => dev.pad ? padName(padOf(a)) : touch ? ACTIONS[a][0].split(',')[0] : keyName(keyOf(a));
