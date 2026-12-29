// Step 1 of 2: lets Web/src/audio.js make every sound, every note of the band and the echo of the hall, and writes them as plain 32-bit numbers into a folder for pack.py.
//   NODE_PATH=$(npm root -g) node AudioSource/unreal/render.js <folder>
// Needs Node and Playwright with Chromium, nothing from the net. The browser code is not changed: two sounds it asks for but does not have (knock, neon) are made here with its own tools.
const fs = require('fs'), path = require('path'), { open } = require('../../Tests/audio/lib.js'), out = process.argv[2];
if (!out) throw new Error('say where to put the files'); fs.mkdirSync(out, { recursive: true });
(async () => {
	const b = await open(), page = b.p, t0 = Date.now();
	const about = await page.evaluate(async () => {
		const { lab } = await import('/Web/src/audio.js'), { S, I } = lab; window.lab = lab;
		S.knock = { takes: 2, sec: .75, level: .75, r: 5, p: 5, j: .02, w: .35, o: 3, sr: 44100, b: 'fx', how: t => t.knock(.002, 190, 1, .09).nz(.002, .03, .3, 'lp', 1400, 400).knock(.24, 205, .9, .09).nz(.24, .03, .3, 'lp', 1400, 400) }; // knuckles on the back door, twice
		S.neon = { takes: 1, sec: 1.5, level: .4, r: 6, p: 5, j: 0, w: .2, o: 2, sr: 44100, b: 'fx', how: t => { for (const [at, len, g] of [[.02, .05, .7], [.16, .04, .5], [.27, .09, .8], [.46, 1, .6]]) t.clk(at, 2700, .35, .02).nz(at, .03, .3 * g, 'bp', 5200).tn(at, len, .5 * g, 120, 120, .1, 1, .004).tn(at, len, .25 * g, 240, 240, .1, 1, .004); } }; // a tube that needs four tries
		const send = f => { const u = new Uint8Array(f.buffer, f.byteOffset, f.byteLength); let s = ''; for (let i = 0; i < u.length; i += 32768) s += String.fromCharCode.apply(null, u.subarray(i, i + 32768)); return btoa(s); };
		window.fxOf = (n, k) => { const a = lab.take(n, k); return Array.from({ length: a.numberOfChannels }, (_, c) => send(a.getChannelData(c))); }; window.noteOf = (n, k) => send(lab.sample(n, k).getChannelData(0));
		window.hallOf = () => { const c = new OfflineAudioContext(2, 128, 44100), a = lab.room(c, 'hall'), n = c.createConvolver(); n.buffer = a; let p = 0; for (let k = 0; k < 2; k++) for (const v of a.getChannelData(k)) p += v * v; const g = .00125 / Math.max(.000125, Math.sqrt(p / (2 * a.length))); return [0, 1].map(k => send(a.getChannelData(k).map(v => v * g))); }; // the loudness a ConvolverNode gives its echo by itself
		window.voiceOf = async (l, sr) => {
			const raw = await (await fetch(`/Web/data/voice/${l.id}.mp3`)).arrayBuffer(), a = await new OfflineAudioContext(1, 128, sr).decodeAudioData(raw), at = l.at || 0, sec = Math.min(a.duration - at, l.len + .12); const c = new OfflineAudioContext(1, Math.ceil(sec * sr), sr), s = c.createBufferSource(); s.buffer = a; let to = s;
			if (l.who === 'sergeant' && l.id.startsWith('sergeant')) { const f = (type, freq, q, gain) => { const x = c.createBiquadFilter(); x.type = type; x.frequency.value = freq; if (q) x.Q.value = q; if (gain) x.gain.value = gain; to.connect(x); to = x; }, g = v => { const x = c.createGain(); x.gain.value = v; to.connect(x); to = x; }; g(10 ** ((l.db || 0) / 20) * .9 * 1.4); f('highpass', 480, 1); f('peaking', 1650, 1.3, 9); const w = c.createWaveShaper(); w.curve = Float32Array.from({ length: 1025 }, (_, i) => Math.tanh((i - 512) / 512 * 4)); to.connect(w); to = w; f('lowpass', 3300); g(.5); } // the bullhorn of the browser, its loudness in it
			to.connect(c.destination); s.start(0, at, sec); return send((await c.startRendering()).getChannelData(0));
		};
		return { G: lab.GUNS.map(g => [g.level, g.tail, g.rate, g.reach]), S: Object.entries(S).filter(([n]) => n !== 'shot' && n !== 'siren').map(([name, s]) => ({ name, takes: s.takes, sec: s.sec, level: s.level, reach: s.r, prio: s.p, jitter: s.j, room: s.w, overlap: s.o, rate: s.sr, bus: s.b, loop: !!s.loop, stereo: !!s.st })), I: Object.entries(I).map(([name, i]) => ({ name, lo: i.lo || 0, hi: i.hi || 0, gap: i.gap || 0, takes: i.takes || 0, notes: i.takes || Math.floor((i.hi - i.lo) / i.gap) + 1, sec: i.sec, rate: i.sr, level: i.level, pan: i.pan, room: i.room, rel: i.rel, lag: i.lag, loose: i.loose })) };
	});
	const put = (f, s) => fs.writeFileSync(path.join(out, f), Buffer.concat([].concat(s).map(x => Buffer.from(x, 'base64'))));
	for (const s of about.S) for (let k = 0; k < s.takes; k++) put(`fx_${s.name}_${k}.f32`, await page.evaluate(([n, i]) => window.fxOf(n, i), [s.name, k]));
	console.log('sounds', about.S.reduce((a, s) => a + s.takes, 0), (Date.now() - t0) / 1000 + ' s');
	for (const i of about.I) for (let k = 0; k < i.notes; k++) put(`note_${i.name}_${k}.f32`, await page.evaluate(([n, j]) => window.noteOf(n, j), [i.name, k]));
	put('hall.f32', await page.evaluate(() => window.hallOf()));
	const lines = JSON.parse(fs.readFileSync(path.join(__dirname, '../../Web/data/voice/lines.json'))); for (const l of lines) if (l.rec) put(`voice_${l.id}.f32`, await page.evaluate(([x, sr]) => window.voiceOf(x, sr), [l, 32000]));
	fs.writeFileSync(path.join(out, 'about.json'), JSON.stringify({ ...about, lines, voiceRate: 32000 })); console.log('all', (Date.now() - t0) / 1000 + ' s'); await b.close();
})().catch(e => { console.error(e); process.exit(1); });
