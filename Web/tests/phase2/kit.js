// What every phase 2 test shares: the game in a headless browser, and hands that press real keys, move the real mouse and hold a make-believe controller.
//   EXTRA=folder   a second Web/ whose files win: EXTRA/build/job.js (or EXTRA/job.js), EXTRA/src/camera.js and so on
//   SHOTS=folder   where pictures go
// Under ?hold the game stands still between steps, so every test gives the same result on a fast and on a slow machine.
const http = require('http'), fs = require('fs'), path = require('path'), os = require('os'), { chromium } = require('playwright');
const ROOT = path.join(__dirname, '../..'), EXTRA = process.env.EXTRA, SHOTS = process.env.SHOTS || path.join(os.tmpdir(), 'nickelrain-phase2'); fs.mkdirSync(SHOTS, { recursive: true });
const CSP = "default-src 'none'; script-src 'self' 'unsafe-inline' 'wasm-unsafe-eval'; style-src 'self' 'unsafe-inline'; font-src 'self' data:; img-src 'self' data: blob:; connect-src 'self'; media-src 'self' data: blob:; worker-src 'self' blob:; base-uri 'none'";
const MIME = { '.html': 'text/html', '.js': 'text/javascript', '.css': 'text/css', '.json': 'application/json', '.jpg': 'image/jpeg', '.png': 'image/png', '.mp3': 'audio/mpeg' };
const file = f => [EXTRA && path.join(EXTRA, f), EXTRA && f === '/build/job.js' && path.join(EXTRA, 'job.js')].find(p => p && fs.existsSync(p)) || path.join(ROOT, f);

// ---- runs inside the page ----
function hands() {
	const app = window.nr, view = document.querySelector('#view'), wrap = a => Math.atan2(Math.sin(a), Math.cos(a)), M = app.R.m, F = 1 / 60, T = window.T = { rows: [], keep: false, t: 0, n: 0, on: new Set(), watch: null, F };
	const E = (k, c) => dispatchEvent(new KeyboardEvent(k, { code: c, key: /^Key/.test(c) ? c[3].toLowerCase() : c, bubbles: true, cancelable: true })), B = (k, b) => view.dispatchEvent(new MouseEvent(k, { button: b, bubbles: true, cancelable: true }));
	T.down = (...L) => { for (const c of L) if (!T.on.has(c)) { T.on.add(c); if (/^Mouse/.test(c)) B('mousedown', +c[5]); else E('keydown', c); } }; T.up = (...L) => { for (const c of L.length ? L : [...T.on]) if (T.on.delete(c)) { if (/^Mouse/.test(c)) B('mouseup', +c[5]); else E('keyup', c); } };
	T.move = (dx, dy) => view.dispatchEvent(new MouseEvent('mousemove', { movementX: dx, movementY: dy, bubbles: true }));
	T.row = () => { const s = app.R.s, d = app.R.d, c = app.view.cam, e = c.rotation; return { t: T.t, x: d.in ? d.x : s.x, y: d.in ? d.y : s.y, z: s.floor, eye: s.eyeH, v: d.in ? d.speed : s.speed, yaw: app.job.yaw, pitch: app.job.pitch, cx: c.position.x, cy: -c.position.z, cz: c.position.y, fov: c.fov, slide: s.slide, climb: s.climb, lean: s.lean, air: s.air }; };
	T.step = (n = 1, each) => { for (let i = 0; i < n; i++) { if (each && each(i) === false) return i; app.view.blind = !T.see; try { app.frame(T.F); if (app.view.blind) { app.lights.end(T.F, app.view.cam.position); app.U.uTime.value += T.F; } } finally { app.view.blind = false; } T.t += T.F; T.n++; if (T.watch) T.watch(); if (T.keep) T.rows.push(T.row()); } return n; };
	T.draw = () => { app.view.blind = false; app.frame(1e-4); };
	// turns like a hand on a mouse: no more than so many dots in one frame. The first moves find out how far one dot turns.
	T.turn = (yaw, pitch = app.job.pitch, most = 90) => { const j = app.job, ey = wrap(yaw - j.yaw), ep = pitch - j.pitch, k = T.dot || .0021, c = v => Math.max(-most, Math.min(most, Math.round(v))); const mx = c(-ey / k), my = c(-ep / k); if (mx || my) T.move(mx, my); return Math.hypot(ey, ep); };
	T.face = (yaw, pitch = 0, n = 90) => { for (let i = 0; i < n; i++) if (T.turn(yaw, pitch) < .004) break; else T.step(); }; T.to = (x, y) => Math.atan2(-(x - app.R.s.x), y - app.R.s.y);
	T.look = (x, y, h, n = 90) => { for (let i = 0; i < n; i++) { const s = app.R.s, c = app.view.cam.position, D = Math.hypot(x - c.x, y + c.z); if (T.turn(Math.atan2(-(x - c.x), y + c.z), Math.atan2(h - c.y, D)) < .003) break; T.step(); } };
	T.walk = (x, y, { near = .25, keys = ['KeyW'], n = 900, turn = 90 } = {}) => { let i = 0; T.down(...keys); for (; i < n; i++) { const s = app.R.s; if (Math.hypot(x - s.x, y - s.y) < near) break; T.turn(T.to(x, y), 0, turn); T.step(); } T.up(...keys); return Math.hypot(x - app.R.s.x, y - app.R.s.y) < near + .3; };
	T.route = (x, y, o = {}) => { T.buf ??= M._malloc(1600); const n = M._nj_path(app.R.s.x, app.R.s.y, x, y, T.buf, 200), L = [], p = T.buf >> 2, H = M.HEAPF32; for (let i = 0; i < n; i++) L.push([H[p + i * 2], H[p + 1 + i * 2]]); for (let i = 0; i < L.length; i++) T.walk(...L[i], { ...o, near: i < L.length - 1 ? .3 : o.near ?? .3 }); return Math.hypot(x - app.R.s.x, y - app.R.s.y); };
	T.tap = (c, n = 2) => { T.down(c); T.step(n); T.up(c); }; T.rest = (n = 60) => { T.up(); T.step(n); };
	T.at = (id, n = 20) => { T.up(); app.room.station(id); T.rest(n); return T.row(); };
	T.gap = () => { const c = app.view.cam.position; return M._nj_gap(c.x, -c.z, c.y); }; T.s = app.R.s; if (!('car_' in T.s)) Object.defineProperty(T.s, 'car_', { get() { return this.carState ?? this.car; } }); // the getaway car: 1 coming, 2 here
	 T.d = app.R.d; T.cues = []; const read = app.R.cues; app.R.cues = function (fn) { return read.call(this, (H, p) => { T.cues.push({ t: T.t, k: app.R.cue[H[p]], who: H[p + 1], x: H[p + 2], y: H[p + 3], v: H[p + 8] }); if (T.cues.length > 4000) T.cues.splice(0, 2000); fn(H, p); }); };
	T.heard = (k, since = 0) => T.cues.filter(c => c.k === k && c.t >= since - 1e-6);
	{ const a = app.job.yaw; T.move(20, 0); T.step(); const d = Math.abs(wrap(app.job.yaw - a)) / 20; T.dot = d > 1e-6 ? d : .0021; } T.step(10); T.noise = 0;
	// a controller that is not there
	T.pad = { id: 'Xbox test controller', index: 0, connected: false, mapping: 'standard', timestamp: 0, axes: [0, 0, 0, 0], buttons: Array.from({ length: 17 }, () => ({ pressed: false, touched: false, value: 0 })) }; navigator.getGamepads = () => T.pad.connected ? [T.pad, null, null, null] : [null, null, null, null];
	T.plug = on => { T.pad.connected = on; if (on) dispatchEvent(Object.assign(new Event('gamepadconnected'), { gamepad: T.pad })); }; T.button = (i, on) => Object.assign(T.pad.buttons[i], { pressed: on, touched: on, value: on ? 1 : 0 }); T.stick = (lx, ly, rx = 0, ry = 0) => { T.pad.axes = [lx, ly, rx, ry]; };
}

exports.open = async (query = '?room', { w = 480, h = 270, hold = true, ready = 'window.nr && nr.mode !== "load"', wait = 90000 } = {}) => {
	const srv = http.createServer((q, s) => { const f = decodeURIComponent(q.url.split('?')[0]).replace(/\/$/, '/index.html'); fs.readFile(file(f), (e, b) => { if (e) { s.writeHead(404); return s.end(); } s.writeHead(200, { 'content-type': MIME[path.extname(f)] || 'application/octet-stream', 'content-security-policy': CSP }); s.end(q.method === 'HEAD' ? '' : b); }); }); await new Promise(r => srv.listen(0, r));
	const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist', '--autoplay-policy=no-user-gesture-required', '--mute-audio'] }), p = await (await b.newContext({ viewport: { width: w, height: h } })).newPage(), log = []; p.setDefaultTimeout(wait);
	p.on('console', m => { if (['error', 'warning'].includes(m.type()) && !/ReadPixels|GPU stall|favicon/.test(m.text())) log.push(m.type() + ': ' + m.text().slice(0, 600)); }); p.on('pageerror', e => log.push('page: ' + String(e.message + ' ' + (e.stack || '')).slice(0, 600))); await p.route(u => u.hostname !== 'localhost' && !/^(data|blob):/.test(u.href), r => { log.push('outside call: ' + r.request().url()); r.abort(); });
	await p.goto(`http://localhost:${srv.address().port}/${query}${hold ? (query ? '&' : '?') + 'hold' : ''}`); const t = Date.now(); let up = false; while (Date.now() - t < wait && !(up = await p.evaluate(`!!((window.nr && nr.stats && nr.stats.errors.length) || (${ready}))`).catch(() => false))) await new Promise(r => setTimeout(r, 60)); if (!up) log.push('never ready');
	const err = await p.evaluate(hands).then(() => '', e => e.message.split('\n')[0]); if (err || !up) { const errs = await p.evaluate(() => window.nr?.stats?.errors || []).catch(() => []); await b.close(); srv.close(); throw new Error(`the game did not start: ${err} ${[...new Set([...log, ...errs])].slice(0, 5).join(' | ')}`); } const T = { p, log, run: (f, a) => p.evaluate(f, a), pic: async name => { await p.evaluate(() => window.T.draw()); await p.screenshot({ path: path.join(SHOTS, name + '.png') }); }, close: async () => { const errs = await p.evaluate(() => nr.stats.errors.slice(0, 5)).catch(() => []); await b.close(); srv.close(); return [...new Set([...log, ...errs.map(e => 'game: ' + e)])]; } }; return T;
};
exports.SHOTS = SHOTS;
// ---- the table: what, measured, wanted, verdict ----
const rows = []; let bad = 0;
exports.row = (name, value, want, good, unit = '') => { const v = typeof value === 'number' ? +value.toFixed(3) + (unit ? ' ' + unit : '') : String(value); if (!good) { bad++; process.exitCode = 1; } rows.push([good ? 'ok' : 'NO', name, v, want]); console.log(`${good ? 'ok  ' : 'NO  '}${name.padEnd(44)}${v.padEnd(26)}${want}`); };
exports.within = (name, v, lo, hi, unit) => exports.row(name, v, `${lo} to ${hi}`, v >= lo && v <= hi, unit);
exports.done = async (g, name) => { const errs = await g.close(); exports.row('errors in the page', errs.length, '0', !errs.length); for (const e of errs.slice(0, 6)) console.log('      ' + e); console.log(`${name}: ${rows.length - bad} of ${rows.length} ok`); };
exports.main = (name, f) => f().catch(e => { console.log(`NO  ${name} broke off: ${e.message.slice(0, 700)}`); process.exit(1); });
