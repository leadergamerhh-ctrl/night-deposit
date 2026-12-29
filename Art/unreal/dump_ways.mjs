// Takes the signs, landmarks and lamps that the browser builds in Web/src/ways.js out of a headless browser, so that Blender can make models of them.
// node ways_dump.mjs <tree> <folder for the result>
import http from 'http'; import fs from 'fs'; import path from 'path'; import { createRequire } from 'module';
const { chromium } = createRequire('/opt/node22/lib/node_modules/')('playwright');
const [tree, out] = process.argv.slice(2), root = path.join(tree, 'Web'), TYPES = { '.js': 'text/javascript', '.json': 'application/json', '.css': 'text/css', '.html': 'text/html' };
const PAGE = `<!doctype html><link rel=stylesheet href=/data/lib/fonts.css><script type=importmap>{"imports":{"three":"/data/lib/three.module.min.js"}}</script><script type=module>
import { Ways } from '/src/ways.js'; const J = await (await fetch('/data/district.json')).json(), names = Object.keys(J.models), any = { value: null };
await document.fonts.load("600 60px 'Barlow Condensed'"); await document.fonts.load("400 60px 'Limelight'"); await document.fonts.ready;
const w = new Ways({ scene: { add() {} } }, { meta: J, names, own: { uV: any, uVd: any, uGrid: any, uGrid2: any } }, {}); await new Promise(r => setTimeout(r, 800)); w.P.draw();
const g = w.mesh.geometry; window.got = { v: Array.from(g.attributes.position.data.array), i: Array.from(g.index.array), parts: w.parts, pivot: w.pivot, hub: w.hub, ferry: w.at.ferry, line: w.line, fonts: [...document.fonts].map(f => f.family + ' ' + f.status), picture: w.P.c.toDataURL('image/png') };
</script>`;
const server = http.createServer((q, a) => { const u = decodeURIComponent(q.url.split('?')[0]); if (u === '/') { a.writeHead(200, { 'content-type': 'text/html' }); return a.end(PAGE); } const f = path.join(root, path.normalize(u)); if (!f.startsWith(root) || !fs.existsSync(f)) { a.writeHead(404); return a.end(); } a.writeHead(200, { 'content-type': TYPES[path.extname(f)] || 'application/octet-stream' }); fs.createReadStream(f).pipe(a); }).listen(0, '127.0.0.1', async () => {
	const b = await chromium.launch(), p = await b.newPage(); p.on('pageerror', e => console.log('page', e.message)); p.on('console', m => console.log('page', m.text())); await p.goto(`http://127.0.0.1:${server.address().port}/`); await p.waitForFunction(() => window.got, null, { timeout: 40000 });
	const g = await p.evaluate(() => window.got); fs.mkdirSync(out, { recursive: true }); fs.writeFileSync(path.join(out, 'ways.png'), Buffer.from(g.picture.split(',')[1], 'base64')); delete g.picture; fs.writeFileSync(path.join(out, 'ways.json'), JSON.stringify(g)); console.log('WAYS', g.v.length / 14, 'corners', g.i.length / 3, 'triangles', Object.keys(g.parts).join(' '), g.fonts.join(', ')); await b.close(); server.close();
});
