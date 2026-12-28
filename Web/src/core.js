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
export const DEFAULTS = { master: .8, music: .6, fx: .9, voice: 1, ambience: .8, mute: false, fov: 78, text: 1, subs: true, shake: 1, flash: true, motion: false, bob: true, noir: false, gfx: touch ? 0 : 1, limit: 0, level: 0, advice: true, marks: true, contrast: false, hints: 2, gun1: 1, kit: 0, bag: [1, 4],
	sens: 1, aimSens: .9, invert: false, rawMouse: true, holdAim: true, holdCrouch: false, holdSprint: true, touchSens: 1,
	padSens: 1, padAimSens: .8, padInvert: false, padCurve: 1.8, deadL: .12, deadR: .1, swapSticks: false, padHoldAim: true, padHoldCrouch: false, padHoldSprint: false, aimHelp: 1, vibrate: true, keys: {}, pads: {} };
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

// name: [label, key, second key, controller button, where it counts]. Controller: 0 A, 1 B, 2 X, 3 Y, 4 LB, 5 RB, 6 LT, 7 RT, 8 View, 9 Menu, 10 LS, 11 RS, 12-15 pad up, down, left, right.
// Walking and steering on a controller are the left stick. Esc always pauses, whatever is chosen here.
export const ACTIONS = {
	fwd: ['Forward', 'KeyW', 'ArrowUp', , 'foot'], back: ['Back', 'KeyS', 'ArrowDown', , 'foot'], left: ['Left', 'KeyA', 'ArrowLeft', , 'foot'], right: ['Right', 'KeyD', 'ArrowRight', , 'foot'], sprint: ['Run', 'ShiftLeft', '', 10, 'foot'], crouch: ['Crouch, slide while running', 'KeyC', '', 1, 'foot'],
	fire: ['Fire', 'Mouse0', '', 7, 'foot'], aim: ['Aim, lean at a corner', 'Mouse2', '', 6, 'foot'], reload: ['Reload', 'KeyR', '', 2, 'foot'], swap: ['Change gun', 'KeyQ', 'Wheel', 3, 'foot'], melee: ['Hit', 'KeyF', '', 11, 'foot'],
	use: ['Use, hold to work', 'KeyE', '', 0, 'foot'], mask: ['Mask, hold', 'KeyG', '', 12, 'foot'], bag: ['Throw the bag', 'KeyT', '', 5, 'foot'], kit: ['Set down your kit', 'KeyX', '', 13, 'foot'], gadget: ['Use a gadget', 'KeyH', '', 14, 'foot'], order: ['Order, hold for more', 'KeyZ', 'Mouse1', 4, 'foot'], shout: ['Shout', 'KeyV', '', 15, 'foot'],
	gas: ['Gas', 'KeyW', 'ArrowUp', 7, 'car'], brake: ['Brake, then reverse', 'KeyS', 'ArrowDown', 6, 'car'], steerL: ['Steer left', 'KeyA', 'ArrowLeft', , 'car'], steerR: ['Steer right', 'KeyD', 'ArrowRight', , 'car'], jump: ['Handbrake', 'Space', '', 5, 'car'], look: ['Look behind', 'KeyC', 'KeyB', 11, 'car'], view: ['Driver seat or behind', 'KeyQ', '', 3, 'car'], horn: ['Horn', 'KeyH', 'KeyV', 10, 'car'], leave: ['Get out', 'KeyE', '', 0, 'car'],
	map: ['Map, hold', 'Tab', '', 8, 'all'], pause: ['Pause', 'KeyP', '', 9, 'all']
};
export const GROUPS = { foot: [['Moving', 'fwd back left right sprint crouch'], ['Guns and fists', 'fire aim reload swap melee'], ['Work', 'use mask bag kit gadget'], ['Partners and people', 'order shout'], ['Always', 'map pause']], car: [['Driving', 'gas brake steerL steerR jump'], ['In the car', 'look view horn leave'], ['Always', 'map pause']] };
for (const k of Object.keys(opt.keys)) { const v = opt.keys[k]; if (!ACTIONS[k]) delete opt.keys[k]; else opt.keys[k] = Array.isArray(v) ? [v[0] || '', v[1] || ''] : [String(v), ACTIONS[k][2]]; } for (const k of Object.keys(opt.pads)) if (!ACTIONS[k] || !Number.isInteger(opt.pads[k])) delete opt.pads[k];
export const keysOf = a => opt.keys[a] || [ACTIONS[a][1], ACTIONS[a][2]], keyOf = a => keysOf(a)[0] || keysOf(a)[1], padOf = a => opt.pads[a] ?? ACTIONS[a][3] ?? -1;
export const bound = (a, kind, slot) => kind === 'pad' ? padOf(a) : keysOf(a)[slot], none = c => c === '' || c === -1;
export function bind(a, kind, slot, code) { if (kind === 'pad') opt.pads[a] = code; else { const k = [...keysOf(a)]; if (code && k[1 - slot] === code) k[1 - slot] = ''; k[slot] = code; opt.keys[a] = k; } dev.stamp++; }
const same = (a, b) => a === b || typeof a === 'string' && typeof b === 'string' && a.startsWith('Wheel') && b.startsWith('Wheel') && (a === 'Wheel' || b === 'Wheel');
// Everything else that this key already does in the same situation: [action, slot].
export const clashes = (a, kind, code) => none(code) ? [] : Object.keys(ACTIONS).flatMap(b => b === a || ACTIONS[a][4] !== 'all' && ACTIONS[b][4] !== 'all' && ACTIONS[a][4] !== ACTIONS[b][4] ? [] : kind === 'pad' ? padOf(b) === code ? [[b, 0]] : [] : keysOf(b).flatMap((k, i) => same(k, code) ? [[b, i]] : []));

// ---- what the player touched last, and how its keys are called ----
export const dev = { kind: touch ? 'touch' : 'key', family: 'xbox', stamp: 0, layout: {}, get pad() { return this.kind === 'pad'; } };
const DP = ['D-pad up', 'D-pad down', 'D-pad left', 'D-pad right'], PADS = { xbox: ['A', 'B', 'X', 'Y', 'LB', 'RB', 'LT', 'RT', 'View', 'Menu', 'LS', 'RS', ...DP, 'Guide'], ps: ['Cross', 'Circle', 'Square', 'Triangle', 'L1', 'R1', 'L2', 'R2', 'Create', 'Options', 'L3', 'R3', ...DP, 'PS', 'Pad'], nintendo: ['B', 'A', 'Y', 'X', 'L', 'R', 'ZL', 'ZR', 'Minus', 'Plus', 'LS', 'RS', ...DP, 'Home'] };
export const familyOf = id => /054c|dualsense|dualshock|playstation|^wireless controller/i.test(id) ? 'ps' : /057e|nintendo|switch|joy-con/i.test(id) ? 'nintendo' : 'xbox';
const KEYS = { Mouse0: 'Left click', Mouse1: 'Wheel click', Mouse2: 'Right click', Mouse3: 'Mouse 4', Mouse4: 'Mouse 5', Wheel: 'Wheel', WheelUp: 'Wheel up', WheelDown: 'Wheel down', ShiftLeft: 'Shift', ShiftRight: 'Right Shift', ControlLeft: 'Ctrl', ControlRight: 'Right Ctrl', AltLeft: 'Alt', AltRight: 'Right Alt', Escape: 'Esc', ArrowUp: '\u2191', ArrowDown: '\u2193', ArrowLeft: '\u2190', ArrowRight: '\u2192', CapsLock: 'Caps', Backquote: '`', Minus: '-', Equal: '=', BracketLeft: '[', BracketRight: ']', Backslash: '\\', IntlBackslash: '<', Semicolon: ';', Quote: "'", Comma: ',', Period: '.', Slash: '/', NumpadAdd: 'Num +', NumpadSubtract: 'Num -', NumpadMultiply: 'Num *', NumpadDivide: 'Num /', NumpadDecimal: 'Num .', NumpadEnter: 'Num Enter', PageUp: 'Page up', PageDown: 'Page down' };
export const keyName = c => !c ? '' : dev.layout[c] || KEYS[c] || c.replace(/^Key|^Digit/, '').replace(/^Numpad/, 'Num '), padName = b => PADS[dev.family][b] ?? (b >= 0 ? 'Button ' + (b + 1) : '');
export const esc = t => String(t).replace(/[&<>"]/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' })[c]);
const mouse = c => { const n = { Mouse0: 0, Mouse2: 1, Mouse1: 2, Wheel: 2, WheelUp: 2, WheelDown: 2 }[c], f = i => n === i ? ' class="on"' : ''; return `<svg viewBox="0 0 22 30"><path${f(0)} d="M10.2 2A8.6 8.6 0 0 0 2 10.6V13h8.2Z"/><path${f(1)} d="M11.8 2A8.6 8.6 0 0 1 20 10.6V13h-8.2Z"/><path d="M2 14.6h18V19a9 9 0 0 1-18 0Z"/><rect${f(2)} x="9" y="4.5" width="4" height="7.5" rx="2"/>${c === 'WheelUp' || c === 'Wheel' ? '<path class="on" d="M8.4 2.6 11-.6l2.6 3.2Z"/>' : ''}${c === 'WheelDown' || c === 'Wheel' ? '<path class="on" d="M8.4 14.2 11 17.4l2.6-3.2Z"/>' : ''}</svg>`; };
const SHAPE = ['<path d="M5 5 15 15M15 5 5 15"/>', '<circle cx="10" cy="10" r="6"/>', '<path d="M4.5 4.5h11v11h-11Z"/>', '<path d="M10 3.6 16.6 15H3.4Z"/>'];
// One key as a picture: typewriter keys, a mouse with the button filled in, or the button of the controller in hand.
export function cap(kind, c) {
	if (none(c)) return '<kbd class="empty">none</kbd>';
	if (kind === 'pad') { const n = padName(c); if (c < 4) return `<kbd class="pad face b${c} ${dev.family}" aria-label="${n}">${dev.family === 'ps' ? `<svg viewBox="0 0 20 20">${SHAPE[c]}</svg>` : n}</kbd>`; if (c > 11 && c < 16) return `<kbd class="pad cross" aria-label="${n}"><svg viewBox="0 0 24 24"><path d="M8.5 1.5h7v7h7v7h-7v7h-7v-7h-7v-7h7Z"/><path class="on" d="M9 2h6v6.4L12 11.4 9 8.4Z" transform="rotate(${[0, 180, 270, 90][c - 12]} 12 12)"/></svg></kbd>`; return `<kbd class="pad ${c === 10 || c === 11 ? 'stick' : 'wide'}">${n}</kbd>`; }
	const n = keyName(c); return /^(Mouse[0-2]|Wheel)/.test(c) ? `<kbd class="mouse" aria-label="${n}">${mouse(c)}</kbd>` : `<kbd${n.length > 1 ? ' class="long"' : ''}>${esc(n)}</kbd>`;
}
const SHORT = { fwd: 'Stick', back: 'Stick', left: 'Stick', right: 'Stick', swap: 'Gun', bag: 'Throw', kit: 'Kit', gadget: 'Gadget', jump: 'Slide', view: 'View', look: 'Back', brake: 'Brake' }; export const short = a => SHORT[a] || ACTIONS[a][0].split(',')[0];
const tilt = left => `<kbd class="pad tilt" aria-label="${left ? 'Left' : 'Right'} stick"><svg viewBox="0 0 30 30"><path class="on" d="M15 0l4 5h-8ZM15 30l4-5h-8ZM0 15l5-4v8ZM30 15l-5-4v8Z"/><circle cx="15" cy="15" r="9"/><text x="15" y="19.6">${left ? 'L' : 'R'}</text></svg></kbd>`;
const TWO = { walk: ['fwd', 'left', 'back', 'right'], steer: ['steerL', 'steerR'], turn: ['left', 'right'] };
export const glyph = a => a === 'eyes' ? dev.pad ? tilt(opt.swapSticks) : `<kbd class="mouse">${mouse('')}</kbd>` : TWO[a] ? dev.pad ? tilt(!opt.swapSticks) : `<kbd class="long">${esc(TWO[a].map(n => keyName(keyOf(n))).join(' '))}</kbd>` : !ACTIONS[a] ? null : dev.kind === 'touch' ? `<kbd class="long">${short(a)}</kbd>` : dev.pad ? cap('pad', padOf(a)) : cap('key', keyOf(a));
export const keyText = a => dev.pad ? padName(padOf(a)) : dev.kind === 'touch' ? short(a) : keyName(keyOf(a));
// Texts carry marks such as {use}; the screen turns them into the key of the device in use, and again when the device changes.
export const label = a => `{${a}}`, caps = t => esc(t).replace(/\{(\w+)\}/g, (m, a) => glyph(a) ?? m);
