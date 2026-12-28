#include "Heist/NRStory.h"

namespace NRStory
{

const FTool Tools[8] = {
	{TEXT("Tripwire"), TEXT("Trips whoever walks through. Set it after gas or smoke and it pulls the pin.")},
	{TEXT("Noisemaker"), TEXT("Throw it. The guard goes to look.")},
	{TEXT("Smoke"), TEXT("Throw it. Nobody sees through for ten seconds.")},
	{TEXT("Decoy"), TEXT("A wind-up lure. Holds a guard longer than noise.")},
	{TEXT("Magnet"), TEXT("Keep it on you: the safe forgives a wider miss.")},
	{TEXT("Fuse jumper"), TEXT("Set it at the fuse box. Lights out six seconds later.")},
	{TEXT("Sleeping gas"), TEXT("Puts a room to sleep. Stay out of it yourself.")},
	{TEXT("Spring trap"), TEXT("Set it in a doorway. Takes one guard down.")}};

const FWay Ways[3] = {
	{TEXT("Back door"), TEXT("Alley side. Next to the fuse box and the phone line."), TEXT("The watchman checks it.")},
	{TEXT("Skylight"), TEXT("Quick, and right over the counters."), TEXT("You land in the light.")},
	{TEXT("Basement grate"), TEXT("Up from the storm drain, beside the front window."), TEXT("The whole shop to cross.")}};

const TCHAR* const Counters[11] = {
	TEXT("He sits up by the back door now. The lock takes far longer."), TEXT("The skylight is bolted. It will take far longer."), TEXT("The grate is welded. It will take far longer."),
	TEXT("The windows are barred."), TEXT("His men look down for wires and traps."), TEXT("His men no longer walk towards odd noises."), TEXT("His men carry gas masks."),
	TEXT("There are spare fuses by the box. Darkness will be short."), TEXT("Two men walk the shop now, not one."), TEXT("Your face is on a poster behind the counter."), TEXT("His men are armed.")};

const TCHAR* const Facts[14] = {
	TEXT("the back door"), TEXT("the skylight"), TEXT("the grate"), TEXT("a window"), TEXT("the tripwire"), TEXT("the noisemaker"), TEXT("the smoke"), TEXT("the decoy"),
	TEXT("the magnet"), TEXT("the fuse trick"), TEXT("the gas"), TEXT("the spring trap"), TEXT("your face"), TEXT("gunfire")};

const FFind Finds[FindCount] = {
	{TEXT("gram"), .75f, 4.35f, .85f, TEXT("Play the gramophone"), 9.f, TEXT("Loud enough to bring somebody running. Useful."), {nullptr, nullptr}},
	{TEXT("radio"), 3.4f, 1.2f, .8f, TEXT("Tune the radio"), 5.f, nullptr, {nullptr, nullptr}},
	{TEXT("letter"), -1.35f, 8.35f, .8f, TEXT("Read the letter"), 0.f, nullptr, {TEXT("On Moreau's desk, unsigned:"),
		TEXT("\u201CYou will keep the ledger page in the safe with the rest. If Calloway comes back to Port Sorrow, you never saw it. Twelve years was the price we agreed. Meridian does not pay twice.\u201D")}},
	{TEXT("clock"), -1.75f, 10.45f, .75f, TEXT("Look at the clock"), 0.f, nullptr, {TEXT("Stopped at seventeen minutes past two."),
		TEXT("The papers said the Meridian job was at a quarter past two, and that you were seen there. You were here that night, pawning a watch. This clock could have proved it. Someone made sure nobody asked.")}},
	{TEXT("watch"), -.85f, 5.f, .8f, TEXT("Take ticket 4471"), 0.f, nullptr, {TEXT("Ticket 4471. \u201CGentleman's pocket watch, engraved. W. CALLOWAY. Unredeemed.\u201D"),
		TEXT("Your father's watch. He kept it all this time. You put it in your pocket. It still runs.")}},
	{TEXT("photo"), 3.45f, 3.3f, .75f, TEXT("Open the steamer trunk"), 0.f, nullptr, {TEXT("Dresses, a child's shoe, and a photograph from 1935: a line of men outside Meridian Bank."),
		TEXT("Moreau is third from the left. Next to him, with a hand on his shoulder, is the man who arrested you.")}}};

const TCHAR* const Ending[4] = {
	TEXT("The fence slides the page across the table without looking at it. He counts the money twice."),
	TEXT("It is all there, in Moreau's neat hand. Twelve years ago Meridian Bank robbed its own vault. It paid a pawnbroker, a policeman and a printer to put your name on it."),
	TEXT("One page of five. Four vaults to go."),
	TEXT("Next: the Velvet Hour, where the band never stops and the safe is under the stage.")};

const TCHAR* NameOf(ESpeaker Who) { return Who == ESpeaker::Police ? TEXT("Policeman") : Who == ESpeaker::Dobbs ? TEXT("Dobbs") : TEXT("Sully"); }

const TCHAR* Radio(int32 Night)
{
	static const TCHAR* const Said[] = {
		TEXT("\u201C...rain through the weekend, folks, and a warning to shopkeepers on Canal Street: lock up tight.\u201D"),
		TEXT("\u201C...police call it the work of one person. They are calling them the Nickel Ghost.\u201D"),
		TEXT("\u201C...Mr. Moreau tells this station he has taken measures. He did not say what measures.\u201D"),
		TEXT("\u201C...three nights running. If you are out there listening, Ghost, half this city is cheering for you.\u201D")};
	return Said[FMath::Clamp(Night, 0, 3)];
}

const FLine* Bark(FName Cue, ESpeaker Who)
{
	struct FBark { FName Cue; ESpeaker Who; FLine Line; };
	using enum ESpeaker;
	static const FBark All[] = {
		{"Hum", Sully, {TEXT("a_idle1"), TEXT("Forty years of rain, and they pay me in nickels.")}},
		{"Hum", Sully, {TEXT("a_idle2"), TEXT("They say somebody's been hittin' the shops on Canal Street.")}},
		{"Hum", Sully, {TEXT("a_idle3"), TEXT("Moreau changed the combination again. Won't even tell me.")}},
		{"Hum", Dobbs, {TEXT("b_idle1"), TEXT("Boss says two of us now. After last night.")}},
		{"Huh", Sully, {TEXT("a_huh1"), TEXT("Huh? Who's there?")}},
		{"Huh", Sully, {TEXT("a_huh2"), TEXT("What in the... did you hear that?")}},
		{"Huh", Dobbs, {TEXT("b_huh1"), TEXT("Hold it. What was that?")}},
		{"GoLook", Sully, {TEXT("a_look1"), TEXT("Better have a look.")}},
		{"GoLook", Dobbs, {TEXT("b_look1"), TEXT("I'm checkin' it out.")}},
		{"AllClear", Sully, {TEXT("a_clear1"), TEXT("Rats. Always the rats.")}},
		{"AllClear", Sully, {TEXT("a_clear2"), TEXT("Nothing. I'm gettin' too old for this.")}},
		{"AllClear", Dobbs, {TEXT("b_clear1"), TEXT("Just the pipes.")}},
		{"Search", Sully, {TEXT("a_search1"), TEXT("Come on out. I know somebody's in here.")}},
		{"Search", Dobbs, {TEXT("b_search1"), TEXT("You picked the wrong shop, friend.")}},
		{"Search", Police, {TEXT("p_search1"), TEXT("Check every corner. Every one.")}},
		{"Spotted", Sully, {TEXT("a_spot1"), TEXT("Hey! You! Stay right there!")}},
		{"Spotted", Sully, {TEXT("a_spot2"), TEXT("Thief! Moreau, we got a thief!")}},
		{"Spotted", Dobbs, {TEXT("b_spot1"), TEXT("There! By the counter!")}},
		{"Spotted", Police, {TEXT("p_spot1"), TEXT("There's our ghost. Drop it!")}},
		{"Lost", Sully, {TEXT("a_lost1"), TEXT("Where'd you go, you little ghost?")}},
		{"Lost", Dobbs, {TEXT("b_lost1"), TEXT("He can't have gone far.")}},
		{"Lost", Police, {TEXT("p_lost1"), TEXT("Slippery. Real slippery.")}},
		{"Phoning", Sully, {TEXT("a_phone1"), TEXT("Operator! Get me the police!")}},
		{"LineDead", Sully, {TEXT("a_dead1"), TEXT("Hello? Hello! The line's dead!")}},
		{"LightsBack", Sully, {TEXT("a_light1"), TEXT("There. Let there be light.")}},
		{"FoundOpen", Sully, {TEXT("a_open1"), TEXT("That door was shut. I shut it myself.")}},
		{"FoundOpen", Dobbs, {TEXT("b_huh1"), TEXT("Hold it. What was that?")}},
		{"FoundBody", Sully, {TEXT("a_body1"), TEXT("Hey! Hey, wake up, pal! Who did this?")}},
		{"FoundBody", Dobbs, {TEXT("b_body1"), TEXT("Man down! He's in the building!")}},
		{"Waking", Sully, {TEXT("a_wake1"), TEXT("Ohh... my head...")}},
		{"Dark", Sully, {TEXT("a_dark1"), TEXT("Aw, not the lights again.")}},
		{"Dark", Dobbs, {TEXT("b_dark1"), TEXT("Somebody check that fuse box.")}},
		{"Arrive", Police, {TEXT("p_in1"), TEXT("Port Sorrow police! Nobody moves!")}}};
	TArray<const FLine*> Fit;
	for (const FBark& B : All) if (B.Cue == Cue && B.Who == Who) Fit.Add(&B.Line);
	if (Fit.Num() == 0) return Who == Dobbs ? Bark(Cue, Sully) : nullptr; // Dobbs borrows what he has no line for
	return Fit[FMath::RandHelper(Fit.Num())];
}

FString Money(int32 Dollars)
{
	return Dollars >= 1000 ? FString::Printf(TEXT("$%d,%03d"), Dollars / 1000, Dollars % 1000) : FString::Printf(TEXT("$%d"), Dollars);
}

FPaper Newspaper(const FNight& N, int32 Night) // the headline is chosen from what really happened
{
	const FString Cash = Money(N.Cash);
	const TCHAR* const Way[] = {TEXT("the alley door"), TEXT("the skylight"), TEXT("a storm drain")};
	FPaper P;
	if (N.bCaught) { P.Headline = TEXT("Ghost slips police wagon"); P.Below = TEXT("Thief beaten, stripped of the loot, and gone again before the station house."); }
	else if (N.Cash == 0) { P.Headline = TEXT("Thief leaves with nothing"); P.Below = TEXT("Moreau's Loans broken into; not a dime is missing."); }
	else if (!N.bSeen && N.Downed == 0) { P.Headline = TEXT("Nickel Ghost strikes"); P.Below = Cash + TEXT(" gone from Moreau's Loans, and nobody saw a thing."); }
	else if (N.Shots > 0) { P.Headline = TEXT("Gunfire on Canal Street"); P.Below = Cash + TEXT(" taken from Moreau's Loans in a hail of lead."); }
	else if (N.bPolice) { P.Headline = TEXT("Police arrive too late"); P.Below = Cash + TEXT(" taken while Sergeant Malloy was still in his car."); }
	else { P.Headline = Night > 1 ? TEXT("Pawnshop robbed again") : TEXT("Pawnshop robbed"); P.Below = Cash + TEXT(" lifted from Moreau's Loans on Canal Street."); }

	const FString Long = N.Seconds < 50.f ? FString(TEXT("less than a minute")) : N.Seconds < 90.f ? FString(TEXT("about a minute")) : FString::Printf(TEXT("%d minutes"), FMath::RoundToInt(N.Seconds / 60.f));
	P.Body.Add(N.bNobodyKnowsHow ? FString::Printf(TEXT("Nobody can say how the intruder got in. They were inside for %s."), *Long)
		: FString::Printf(TEXT("The intruder came in by %s and was inside for %s."), Way[N.Way], *Long));
	if (N.Downed == 1) P.Body.Add(TEXT("A watchman was found on the floor with a sore head and no clear memory of how."));
	else if (N.Downed > 1) P.Body.Add(FString::Printf(TEXT("%d men were found on the floor with sore heads and no clear memory of how."), N.Downed));
	if (N.bDark) P.Body.Add(TEXT("Neighbours report the shop went dark during the robbery. The power company denies all knowledge."));
	if (N.bLine) P.Body.Add(TEXT("The telephone line was found cut clean through."));
	if (N.bGramophone) P.Body.Add(TEXT("Several witnesses swear they heard dance music."));
	if (N.bBell) P.Body.Add(TEXT("The alarm bell woke half of Canal Street. The other half says it is used to it."));
	if (N.bSmoke) P.Body.Add(TEXT("Firemen attended for smoke. There was no fire."));
	if (N.bSeen) P.Body.Add(TEXT("\u201CI looked right at them,\u201D said the watchman, who gave three different descriptions."));
	else if (N.Cash > 0) P.Body.Add(TEXT("\u201CI heard rain,\u201D said the watchman. \u201CJust rain.\u201D"));
	return P;
}

} // namespace NRStory
