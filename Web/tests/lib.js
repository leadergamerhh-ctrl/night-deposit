// Opens the game in a headless browser under the same restrictions as the hosted page.
// Needs Node, Playwright with Chromium, and three@0.160.0 (run.sh finds or fetches it; THREE_DIR points at it).
const http = require('http'), fs = require('fs'), path = require('path'), { chromium } = require('playwright');
const ROOT = path.join(__dirname, '..'), THREE = process.env.THREE_DIR;
const CSP = "default-src 'none'; script-src 'self' 'unsafe-inline' 'wasm-unsafe-eval' https://cdn.jsdelivr.net; style-src 'self' 'unsafe-inline' https://fonts.googleapis.com; font-src https://fonts.gstatic.com data:; img-src 'self' data: blob:; media-src 'self' data: blob:; connect-src 'self'; worker-src 'self' blob:";
const MIME = { '.html': 'text/html', '.js': 'text/javascript', '.css': 'text/css', '.json': 'application/json', '.jpg': 'image/jpeg', '.mp3': 'audio/mpeg', '.glb': 'model/gltf-binary', '.bin': 'application/octet-stream' };
exports.shots = process.env.SHOTS || path.join(require('os').tmpdir(), 'nickelrain-shots'); fs.mkdirSync(exports.shots, { recursive: true });
exports.open = async (query = '?auto', w = 480, h = 270, context = {}, ready = 'title') => {
	const srv = http.createServer((q, s) => { const p = path.join(ROOT, decodeURIComponent(q.url.split('?')[0]).replace(/\/$/, '/index.html')); fs.readFile(p, (e, b) => { if (e) { s.writeHead(404); return s.end(); } s.writeHead(200, { 'content-type': MIME[path.extname(p)] || 'text/plain', 'content-security-policy': CSP }); s.end(b); }); });
	await new Promise(r => srv.listen(0, r)); const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist', '--autoplay-policy=no-user-gesture-required'] });
	const c = await b.newContext({ viewport: { width: w, height: h }, ...context }), p = await c.newPage(), log = []; p.on('console', m => { if (['error', 'warning'].includes(m.type()) && !/ReadPixels|fonts\.g/.test(m.text())) log.push(m.type() + ': ' + m.text().slice(0, 400)); }); p.on('pageerror', e => log.push('PAGEERROR ' + (e.stack || e).slice(0, 500))); p.on('response', r => { if (r.status() >= 400) log.push('HTTP ' + r.status() + ' ' + r.url()); });
	await p.route('https://cdn.jsdelivr.net/npm/three@0.160.0/**', r => r.fulfill({ body: fs.readFileSync(THREE + new URL(r.request().url()).pathname.replace('/npm/three@0.160.0', '')), contentType: 'text/javascript', headers: { 'access-control-allow-origin': '*' } })); await p.route('https://fonts.g*/**', r => r.abort());
	const url = `http://localhost:${srv.address().port}/`; await p.goto(url + query); await p.waitForFunction(m => window.nr && (nr.stats.errors.length || (m ? nr.mode === m : 1)), ready, { timeout: 90000 }); await p.addScriptTag({ url: url + 'tests/player.js' });
	return { p, log: () => log.filter(l => !/ERR_FAILED/.test(l)), close: async () => { await b.close(); srv.close(); } };
};
let bad = 0; exports.ok = (name, good, note = '') => { if (!good) { bad++; process.exitCode = 1; } console.log((good ? 'pass  ' : 'FAIL  ') + name + (note !== '' ? '  ' + note : '')); };
