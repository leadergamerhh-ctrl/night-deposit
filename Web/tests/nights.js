// Balance: plays many nights with three kinds of people. node nights.js [nights per cell] [level 0-2] [clumsy|decent|expert]
const { open } = require('./lib'), N = +(process.argv[2] || 24), only = process.argv[3], who = process.argv[4];
(async () => {
	const { p, log, close } = await open('?auto'); console.log('| Level | Player | Got out with the money | Caught | Seen | Median night | Most often spotted while | Stuck |\n|---|---|---|---|---|---|---|---|');
	for (const level of [0, 1, 2]) for (const kind of ['clumsy', 'decent', 'expert']) if ((!only || +only === level) && (!who || who === kind)) {
		const r = []; for (let i = 0; i < N; i++) r.push(await p.evaluate(([k, l, i]) => { freshStory(l); return playNight(k, i % 3, true, 100 + i * 17); }, [kind, level, i]));
		const pc = f => Math.round(100 * r.filter(f).length / N) + '%', t = r.map(x => x.time).sort((a, b) => a - b), c = {}; for (const x of r) if (x.seen) c[x.seen] = (c[x.seen] || 0) + 1; const top = Object.entries(c).sort((a, b) => b[1] - a[1])[0];
		console.log(`| ${['Easy', 'Normal', 'Hard'][level]} | ${kind} | ${pc(x => x.ok)} | ${pc(x => x.caught)} | ${pc(x => x.seen)} | ${Math.floor(t[N >> 1] / 60)}:${String(Math.round(t[N >> 1] % 60)).padStart(2, '0')} | ${top ? `${top[0]} (${top[1]})` : ''} | ${r.filter(x => x.stuck).map(x => x.stuck).join('; ') || 0} |`); if (process.env.WAYS) console.log([0, 1, 2].map(w => r.filter((x, i) => i % 3 === w && x.ok).length + '/' + r.filter((x, i) => i % 3 === w).length).join(' '), JSON.stringify(c));
	}
	if (log().length) console.log(log().slice(0, 5).join('\n')); await close();
})();
