// The gadgets of the quiet way, in the order the rules count them.
export const GADGETS = [
	{ n: 'Tripwire', m: 'SM_Gadget_Tripwire', t: 'Trips whoever walks through. Set it after gas or smoke and it pulls the pin.', k: 'set' },
	{ n: 'Noisemaker', m: 'SM_Gadget_NoiseMaker', t: 'Throw it. The guard goes to look.', k: 'throw' },
	{ n: 'Smoke', m: 'SM_Gadget_Smoke', t: 'Throw it. Nobody sees through for ten seconds.', k: 'throw' },
	{ n: 'Decoy', m: 'SM_Gadget_Decoy', t: 'A wind-up lure. Holds a guard longer than noise.', k: 'throw' },
	{ n: 'Magnet', m: 'SM_Gadget_Magnet', t: 'Keep it on you: the safe forgives a wider miss.', k: 'keep' },
	{ n: 'Fuse jumper', m: 'SM_Gadget_FuseJumper', t: 'Set it at the fuse box. Lights out six seconds later.', k: 'fuse' },
	{ n: 'Sleeping gas', m: 'SM_Gadget_SleepGas', t: 'Puts a room to sleep. Stay out of it yourself.', k: 'throw' },
	{ n: 'Spring trap', m: 'SM_Gadget_SpringTrap', t: 'Set it in a doorway. Takes one guard down.', k: 'set' }];
