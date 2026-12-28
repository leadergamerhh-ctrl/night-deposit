// Words: the case board, the guards, the newspaper and the things you can find.
export const GADGETS = [
	{ n: 'Tripwire', m: 'SM_Gadget_Tripwire', t: 'Trips whoever walks through. Set it after gas or smoke and it pulls the pin.', k: 'set' },
	{ n: 'Noisemaker', m: 'SM_Gadget_NoiseMaker', t: 'Throw it. The guard goes to look.', k: 'throw' },
	{ n: 'Smoke', m: 'SM_Gadget_Smoke', t: 'Throw it. Nobody sees through for ten seconds.', k: 'throw' },
	{ n: 'Decoy', m: 'SM_Gadget_Decoy', t: 'A wind-up lure. Holds a guard longer than noise.', k: 'throw' },
	{ n: 'Magnet', m: 'SM_Gadget_Magnet', t: 'Keep it on you: the safe forgives a wider miss.', k: 'keep' },
	{ n: 'Fuse jumper', m: 'SM_Gadget_FuseJumper', t: 'Set it at the fuse box. Lights out six seconds later.', k: 'fuse' },
	{ n: 'Sleeping gas', m: 'SM_Gadget_SleepGas', t: 'Puts a room to sleep. Stay out of it yourself.', k: 'throw' },
	{ n: 'Spring trap', m: 'SM_Gadget_SpringTrap', t: 'Set it in a doorway. Takes one guard down.', k: 'set' }];
const line = d => `<g fill="none" stroke="#c9b488" stroke-width="2">${d}</g>`;
export const WAYS = [
	{ n: 'Back door', t: 'Alley side. Next to the fuse box and the phone line.', bad: 'The watchman checks it.', s: line('<path d="M0 74 160 74M52 74V16h40v58M58 22h28v18H58zM65 22v18M72 22v18M79 22v18"/><circle cx="85" cy="50" r="2"/><path d="M112 74V46h22v28M112 52h22"/>') },
	{ n: 'Skylight', t: 'Quick, and right over the counters.', bad: 'You land in the light.', s: line('<path d="M0 74h160M24 74V46l46-26 46 26v28M54 40l16-9 24 13-16 9zM66 34l23 12M20 20l-6 12M34 10l-6 12M130 14l-6 12M146 26l-6 12"/>') },
	{ n: 'Basement grate', t: 'Up from the storm drain, beside the front window.', bad: 'The whole shop to cross.', s: line('<path d="M0 30h160M46 30v-6h68v6M56 24v6M66 24v6M76 24v6M86 24v6M96 24v6M106 24v6M52 30v44M108 30v44M60 40h12M60 50h12M60 60h12M0 74c20-6 30 6 52 0s30 4 56 0 30 5 52 0"/>') }];
export const COUNTERS = ['He sits up by the back door now. The lock takes far longer.', 'The skylight is bolted. It will take far longer.', 'The grate is welded. It will take far longer.', 'The windows are barred.', 'His men look down for wires and traps.', 'His men no longer walk towards odd noises.', 'His men carry gas masks.', 'There are spare fuses by the box. Darkness will be short.', 'Two men walk the shop now, not one.', 'Your face is on a poster behind the counter.', 'His men are armed.'];
export const FACTS = ['how you got in: the back door', 'how you got in: the skylight', 'how you got in: the grate', 'a window', 'the tripwire', 'the noisemaker', 'the smoke', 'the decoy', 'the magnet', 'the fuse trick', 'the gas', 'the spring trap', 'your face', 'gunfire'];
export const FINDS = [
	{ id: 'gram', x: .75, y: 4.35, r: .85, n: 'Play the gramophone', once: 'Loud enough to bring somebody running. Useful.', loud: 9 },
	{ id: 'radio', x: 3.4, y: 1.2, r: .8, n: 'Tune the radio', loud: 5 },
	{ id: 'letter', x: -1.35, y: 8.35, r: .8, n: 'Read the letter', text: ['On Moreau\'s desk, unsigned:', '“You will keep the ledger page in the safe with the rest. If Calloway comes back to Port Sorrow, you never saw it. Twelve years was the price we agreed. Meridian does not pay twice.”'] },
	{ id: 'clock', x: -1.75, y: 10.45, r: .75, n: 'Look at the clock', text: ['Stopped at seventeen minutes past two.', 'The papers said the Meridian job was at a quarter past two, and that you were seen there. You were here that night, pawning a watch. This clock could have proved it. Someone made sure nobody asked.'] },
	{ id: 'watch', x: -.85, y: 5.0, r: .8, n: 'Take ticket 4471', text: ['Ticket 4471. “Gentleman\'s pocket watch, engraved. W. CALLOWAY. Unredeemed.”', 'Your father\'s watch. He kept it all this time. You put it in your pocket. It still runs.'] },
	{ id: 'photo', x: 3.45, y: 3.3, r: .75, n: 'Open the steamer trunk', text: ['Dresses, a child\'s shoe, and a photograph from 1935: a line of men outside Meridian Bank. Moreau is third from the left. Next to him, with a hand on his shoulder, is the man who arrested you.'] }];
export const RADIO = ['“...rain through the weekend, folks, and a warning to shopkeepers on Canal Street: lock up tight.”', '“...police call it the work of one person. They are calling them the Nickel Ghost.”', '“...Mr. Moreau tells this station he has taken measures. He did not say what measures.”', '“...three nights running. If you are out there listening, Ghost, half this city is cheering for you.”'];
export const BARKS = { // cue: lines by speaker, [file, words]
	0: { a: [['a_idle1', 'Forty years of rain, and they pay me in nickels.'], ['a_idle2', 'They say somebody\'s been hittin\' the shops on Canal Street.'], ['a_idle3', 'Moreau changed the combination again. Won\'t even tell me.']], b: [['b_idle1', 'Boss says two of us now. After last night.']] },
	1: { a: [['a_huh1', 'Huh? Who\'s there?'], ['a_huh2', 'What in the... did you hear that?']], b: [['b_huh1', 'Hold it. What was that?']] }, 2: { a: [['a_look1', 'Better have a look.']], b: [['b_look1', 'I\'m checkin\' it out.']] },
	3: { a: [['a_clear1', 'Rats. Always the rats.'], ['a_clear2', 'Nothing. I\'m gettin\' too old for this.']], b: [['b_clear1', 'Just the pipes.']] }, 4: { a: [['a_search1', 'Come on out. I know somebody\'s in here.']], b: [['b_search1', 'You picked the wrong shop, friend.']], p: [['p_search1', 'Check every corner. Every one.']] },
	5: { a: [['a_spot1', 'Hey! You! Stay right there!'], ['a_spot2', 'Thief! Moreau, we got a thief!']], b: [['b_spot1', 'There! By the counter!']], p: [['p_spot1', 'There\'s our ghost. Drop it!']] }, 6: { a: [['a_lost1', 'Where\'d you go, you little ghost?']], b: [['b_lost1', 'He can\'t have gone far.']], p: [['p_lost1', 'Slippery. Real slippery.']] },
	7: { a: [['a_phone1', 'Operator! Get me the police!']], b: [['a_phone1', 'Operator! Get me the police!']] }, 8: { a: [['a_dead1', 'Hello? Hello! The line\'s dead!']], b: [['a_dead1', 'Hello? Hello! The line\'s dead!']] }, 12: { a: [['a_light1', 'There. Let there be light.']] },
	13: { a: [['a_open1', 'That door was shut. I shut it myself.']], b: [['b_huh1', 'Hold it. What was that?']] }, 14: { a: [['a_body1', 'Hey! Hey, wake up, pal! Who did this?']], b: [['b_body1', 'Man down! He\'s in the building!']] }, 15: { a: [['a_wake1', 'Ohh... my head...']], b: [['a_wake1', 'Ohh... my head...']] } };
export const DARK = { a: [['a_dark1', 'Aw, not the lights again.']], b: [['b_dark1', 'Somebody check that fuse box.']] };
export const POLICE = ['p_in1', 'Port Sorrow police! Nobody moves!'];
export function paper(e, night) { // the headline is chosen from what really happened
	const cash = '$' + e.cash.toLocaleString('en-US'), way = ['the alley door', 'the skylight', 'a storm drain'][e.way], P = [];
	let h, s;
	if (e.caught) { h = 'Ghost slips police wagon'; s = 'Thief beaten, stripped of the loot, and gone again before the station house.'; }
	else if (!e.cash) { h = 'Thief leaves with nothing'; s = 'Moreau\'s Loans broken into; not a dime is missing.'; }
	else if (!e.seen && !e.downed) { h = 'Nickel Ghost strikes'; s = `${cash} gone from Moreau's Loans, and nobody saw a thing.`; }
	else if (e.shots) { h = 'Gunfire on Canal Street'; s = `${cash} taken from Moreau's Loans in a hail of lead.`; }
	else if (e.police) { h = 'Police arrive too late'; s = `${cash} taken while Sergeant Malloy was still in his car.`; }
	else { h = night > 1 ? 'Pawnshop robbed again' : 'Pawnshop robbed'; s = `${cash} lifted from Moreau's Loans on Canal Street.`; }
	const long = e.time < 50 ? 'less than a minute' : e.time < 90 ? 'about a minute' : Math.round(e.time / 60) + ' minutes'; P.push(e.clean ? `Nobody can say how the intruder got in. They were inside for ${long}.` : `The intruder came in by ${way} and was inside for ${long}.`);
	if (e.downed) P.push(`${e.downed === 1 ? 'A watchman was' : e.downed + ' men were'} found on the floor with ${e.downed === 1 ? 'a sore head' : 'sore heads'} and no clear memory of how.`);
	if (e.dark) P.push('Neighbours report the shop went dark during the robbery. The power company denies all knowledge.'); if (e.line) P.push('The telephone line was found cut clean through.');
	if (e.gram) P.push('Several witnesses swear they heard dance music.'); if (e.bell) P.push('The alarm bell woke half of Canal Street. The other half says it is used to it.'); if (e.smoke) P.push('Firemen attended for smoke. There was no fire.');
	if (e.seen) P.push('“I looked right at them,” said the watchman, who gave three different descriptions.'); else if (e.cash) P.push('“I heard rain,” said the watchman. “Just rain.”');
	return { h, s, P };
}
