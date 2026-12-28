// Opens the game in a headless browser under the same restrictions as the hosted page: strict content policy, no network.
// Needs Node and Playwright with Chromium. EXTRA is an optional folder that answers for files Web/ does not have yet.
const http = require('http'), fs = require('fs'), path = require('path'), { chromium } = require('playwright');
const ROOT = path.join(__dirname, '..'), EXTRA = process.env.EXTRA;
const CSP = "default-src 'none'; script-src 'self' 'unsafe-inline' 'wasm-unsafe-eval'; style-src 'self' 'unsafe-inline'; font-src 'self' data:; img-src 'self' data: blob:; connect-src 'self'; media-src 'self' data: blob:; worker-src 'self' blob:; base-uri 'none'";
const MIME = { '.html': 'text/html', '.js': 'text/javascript', '.css': 'text/css', '.json': 'application/json', '.jpg': 'image/jpeg', '.png': 'image/png', '.mp3': 'audio/mpeg', '.glb': 'model/gltf-binary', '.bin': 'application/octet-stream', '.wasm': 'application/wasm' };
exports.shots = process.env.SHOTS || path.join(require('os').tmpdir(), 'nickelrain-shots'); fs.mkdirSync(exports.shots, { recursive: true });
exports.open = async (query = '', w = 480, h = 270, { ready = 'window.nr && nr.mode !== "load"', wait = 120000, context = {} } = {}) => {
	const srv = http.createServer((q, s) => { const f = decodeURIComponent(q.url.split('?')[0]).replace(/\/$/, '/index.html'), p = path.join(ROOT, f), send = b => { s.writeHead(200, { 'content-type': MIME[path.extname(p)] || 'text/plain', 'content-security-policy': CSP }); s.end(q.method === 'HEAD' ? '' : b); }; fs.readFile(p, (e, b) => { if (!e) return send(b); if (EXTRA) return fs.readFile(path.join(EXTRA, path.basename(f)), (e2, b2) => { if (e2) { s.writeHead(404); s.end(); } else send(b2); }); s.writeHead(404); s.end(); }); });
	await new Promise(r => srv.listen(0, r)); const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist', '--autoplay-policy=no-user-gesture-required', '--mute-audio'] });
	const c = await b.newContext({ viewport: { width: w, height: h }, ...context }), p = await c.newPage(), log = []; p.setDefaultTimeout(wait);
	p.on('console', m => { if (['error', 'warning'].includes(m.type()) && !/ReadPixels|GPU stall|favicon/.test(m.text())) log.push(m.type() + ': ' + m.text().slice(0, 900)); }); p.on('pageerror', e => log.push('page: ' + String(e.stack).slice(0, 700))); p.on('response', r => { if (r.status() >= 400 && r.request().method() !== 'HEAD' && !/favicon/.test(r.url())) log.push('HTTP ' + r.status() + ' ' + r.url()); });
	await p.route(u => u.hostname !== 'localhost' && !/^(data|blob):/.test(u.href), r => { log.push('outside call: ' + r.request().url()); r.abort(); });
	await p.goto(`http://localhost:${srv.address().port}/${query}`); exports.until = async (q, js, ms = wait) => { const t = Date.now(); while (Date.now() - t < ms) { if (await q.evaluate(js).catch(() => false)) return true; await new Promise(r => setTimeout(r, 60)); } return false; };
	if (!await exports.until(p, `!!((window.nr && nr.stats && nr.stats.errors.length) || (${ready}))`)) log.push('never ready');
	const errs = await p.evaluate(() => window.nr?.stats?.errors || ['nothing loaded']); if (errs.length) log.push(...errs.map(e => 'game: ' + e));
	return { p, log, close: async () => { await b.close(); srv.close(); } };
};
let bad = 0; exports.ok = (name, good, note = '') => { if (!good) { bad++; process.exitCode = 1; } console.log((good ? 'pass  ' : 'FAIL  ') + name + (note !== '' ? '  ' + note : '')); }; exports.bad = () => bad;
