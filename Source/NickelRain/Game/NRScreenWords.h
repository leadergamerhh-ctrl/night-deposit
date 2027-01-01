// The screen, the part without Unreal in it: every word of it. A copy of Web/src/words.js, story.js and of the lists in menu.js and hud.js.
// {use} is shown as the key of that act on the device in hand, {=Escape} as that very key, *word* is strong.
#pragma once
#include "Game/NRGameFlow.h"
#include "Game/NRScreenDraw.h"

namespace nrs {

using nr::EJobCue; using nr::EDriveCue; using nrg::EOwn;

// ---- the job ----
struct GoalWords { const char* Head; const char* Say; const char* Note; };
constexpr GoalWords Goals[] = { // by nr::EGoal
	{"", "", ""}, {"Take a look", "Look the shop over, then put the mask on", ""}, {"Way in", "Get into the shop", "Back door, skylight, cellar grate or the front"}, {"The safe", "Open the safe", "Set up the drill, or work the dial by hand"},
	{"The drill", "Guard the drill", ""}, {"The drill", "Fix the drill", ""}, {"The power", "Bring the power back", "The fuse lever is in the back room"}, {"The goods", "Take the loot", ""}, {"The bags", "Carry the bags to the car", ""},
	{"Hold out", "Hold out until the car comes", ""}, {"The car", "Get in the car", ""}, {"Partner down", "Help your partner up", ""}, {"Get home", "Drive to Bell and Son", "Lose them before you turn in"}, {"The time clock", "Punch the watchman's clock", "It is in the back room. The key is his"}, {"The telephone", "Answer the telephone", ""}};
static_assert(std::size(Goals) == size_t(nr::EGoal::Count), "words for every goal");
constexpr const char* CrewNames[3] = {"Dot", "Sal", "Augie"}; constexpr const char* CrewJobs[3] = {"locks", "guns", "drill and wheel"};
constexpr const char* Tasks[] = {"waits outside", "", "holds", "gets a bag", "loads a bag", "fixes the drill", "helps up", "runs to the car", "in the car", "arrested"}; // by nr::EMate
constexpr const char* OrderNotes[] = {"With me.", "Hold that spot.", "Get those bags.", "Help me up!", "To the car!"}; // by nr::EOrder
struct Slice { const char* Short; const char* Long; }; constexpr Slice Slices[5] = {{"Follow", "Come with me"}, {"Hold", "Hold that spot"}, {"Bag", "Take the bags"}, {"Car", "Get to the car"}, {"Help", "Help me up"}}; // as nrg::WheelOrders
constexpr const char* WaveNotes[] = {"", "Shotguns come close. Keep your distance", "Gas. Do not stay in one place", "A rifle, high up. Watch for the glint", "A Bulldog. Aim for the head or the back"};
constexpr const char* LoudWhy[] = {"They saw you", "They heard the shot", "The clock gave you away", "Through the front door", "The street called it in"};
enum class ETip : uint8_t { Mask, Shoot, Order, Shout, Bag, Kit, Drive, Map, Nerve, Count };
constexpr const char* Tips[] = {"{mask} Hold to pull the mask on. The job starts there", "{aim} Aim for a steady shot", "{order} Look at something, press once: your crew understands. Hold for more orders", "{shout} Shout: people get down, and beaten officers give up", "{bag} Throw the bag, best into the car", "{kit} Set down your kit for everybody", "{jump} Handbrake: swing the tail round", "{map} Hold for the map", "Every officer who falls fills the bar. When it is full, they run"};
constexpr const char* EyesWords[4][2] = {{"The waitress turns her back", "The waitress looks up"}, {"The clerk leaves his desk", "The clerk comes back"}, {"He is busy with somebody", "He looks up again"}, {"The driver walks away", "The driver comes back"}}; // away, back
constexpr const char* TillTake[4] = {"Empty the till", "Empty the cash drawer", "Take the money box", "Take goods from the truck"}, *TillWatched[4] = {"The till. Wait until she turns her back", "The cash drawer. The clerk must leave first", "The money box. Wait until he serves somebody", ""};
constexpr const char* ScoreNames[4] = {"Caf\xC3\xA9 till", "Hotel desk", "Newsstand", "Delivery truck"};

// ---- what is said when no recorded voice brings its own words ----
inline const char* LineWords(nr::ELine L) { // by nr::ELine, "" where the browser has none
	switch (L) {
	case nr::ELine::Following: return "Right behind you."; case nr::ELine::Holding: return "I have this spot."; case nr::ELine::GotBag: return "Got the bag."; case nr::ELine::BagIn: return "One more in the trunk."; case nr::ELine::ComingForYou: return "Stay down, I am coming."; case nr::ELine::YouAreUp: return "Up. Come on, up."; case nr::ELine::NeedHelp: return "I am hit. Over here!";
	case nr::ELine::DrillJammed: return "The drill is stuck."; case nr::ELine::DrillFixed: return "It turns again."; case nr::ELine::NoPower: return "They cut the power. The lever is in the back."; case nr::ELine::HalfWay: return "Half way through the door."; case nr::ELine::AlmostThere: return "Nearly there. Hear that?"; case nr::ELine::SafeIsOpen: return "She is open. Fill the bags.";
	case nr::ELine::SeeRiot: return "Shotgun, coming close!"; case nr::ELine::SeeBulldog: return "Bulldog! Steel on his chest, aim high or behind."; case nr::ELine::SeeGasser: return "Gas man. Shoot the tank."; case nr::ELine::SeeLineman: return "That one wants our power."; case nr::ELine::SeeMarksman: return "Rifle on the roof. Watch the glint."; case nr::ELine::TheyCome: return "Here they come."; case nr::ELine::TheyRest: return "They pull back. Use it."; case nr::ELine::Gas: return "Gas! Out of it!";
	case nr::ELine::CarSoon: return "The car is on its way."; case nr::ELine::CarHere: return "Car is here. Bring the bags."; case nr::ELine::LetsGo: return "We are leaving. Now."; case nr::ELine::EnoughToGo: return "That is enough to go home on."; case nr::ELine::TheyHurtYou: return "You are bleeding. Get behind something."; case nr::ELine::Behind: return "Behind you!"; case nr::ELine::MasksOn: return "Masks on."; case nr::ELine::GoingLoud: return "So much for quiet.";
	case nr::ELine::ClockSoon: return "That clock wants punching."; case nr::ELine::NiceShot: return "Clean."; case nr::ELine::NotTheCivilians: return "Not them! They only shop here."; case nr::ELine::TakeTheHostage: return "Tie one up. It buys us time."; case nr::ELine::OneTaken: return "They have one of us."; case nr::ELine::BackAgain: return "Missed me?"; case nr::ELine::StayBack: return "Stay back!"; default: return ""; }
}
// Lines nobody has recorded: always written, two choices each. Dot, Sal, Augie speak each in their own way
struct Unspoken { nr::ELine On; const char* Words[2]; };
constexpr Unspoken NoVoice[] = {
	{nr::ELine::CallingCar, {"I am getting the car. Keep the door warm.", "Going for the car. Two minutes, no more."}}, {nr::ELine::PhoneRings, {"Telephone. Somebody wants a word.", "It rings. You or me?"}}, {nr::ELine::TheyBreak, {"Look at them run.", "They had enough. For now."}},
	{nr::ELine::LastPush, {"This is all they have. Stand your ground!", "The last push. Give them everything!"}}, {nr::ELine::PutItThere, {"I set it down here.", "Bag is here. No car yet."}}, {nr::ELine::FromFront, {"They come through the front.", "Front door. Watch it."}}, {nr::ELine::FromAlley, {"They come from the alley.", "Back door, they are at the back."}},
	{nr::ELine::VanInWay, {"Some laundry van has my spot. Push it away.", "A van in the way. It rolls, if you push."}}, {nr::ELine::GateInWay, {"They chained the gate. Get it open for me.", "Chain on the gate. I cannot get in."}}, {nr::ELine::WayIsFree, {"That is better. Coming in.", "Way is clear. Here I come."}}, {nr::ELine::TwoSides, {"Both sides at once. Split up.", "Front and back together. Pick one."}}};
inline const char* UnspokenWords(nr::ELine L, uint32_t Any) { for (const Unspoken& Q : NoVoice) if (Q.On == L) return Q.Words[Any % 2u]; return ""; }
struct Shouts { EJobCue On; const char* Who; std::vector<const char*> Words; };
inline const std::vector<Shouts>& AllShouts() { // one of the words by chance
	static const std::vector<Shouts> L{{EJobCue::CopSees, "Officer", {"There! In the shop!", "I see one of them!", "Mask by the counter!"}}, {EJobCue::CopShout, "Officer", {"Over here!", "They are inside!", "Watch the window!"}}, {EJobCue::CopGivesUp, "Officer", {"All right! All right, do not shoot!"}}, {EJobCue::CopFallsBack, "Officer", {"Pull back! Back to the cars!"}},
		{EJobCue::WaveWarning, "Bullhorn", {"You in the shop. This is your last chance.", "Come out with your hands where I can see them."}}, {EJobCue::CivScream, "Man", {"Oh Lord!", "Somebody help!"}}, {EJobCue::CivPhones, "Caller", {"Operator? Police. Hurry."}}, {EJobCue::IShout, "You", {"Down! Everybody down!", "On the floor!", "Nobody moves!"}},
		{EJobCue::Spotted, "Watchman", {"Hey! You there!"}}, {EJobCue::Huh, "Watchman", {"Huh? Who is there?"}}, {EJobCue::Search, "Watchman", {"I know somebody is in here."}}, {EJobCue::AllClear, "Watchman", {"Rats. Always the rats."}}, {EJobCue::Phoning, "Watchman", {"Operator! Get me the police!"}}};
	return L;
}

// ---- the board ----
struct Named { const char* Name; const char* Text; };
constexpr const char* RadioLines[4] = {"Rain again.", "The radio says more rain.", "Augie has the engine open. He says it is fine.", "Dot is asleep on the tyres. She hears everything."};
constexpr Named Styles[2] = {{"Go loud", "Start at the front door, mask in hand. Drill the safe and hold the shop until the car comes."}, {"Look first", "Start on the street without a mask. Find a way in and be gone before anybody knows."}};
constexpr Named Levels[3] = {{"Easy", "Fewer police, softer hits, a faster drill. 70 % of the pay."}, {"Normal", "The way it is meant to be played."}, {"Hard", "More police with better aim. Half as much pay again."}};
constexpr const char* GunTexts[4] = {"Six rounds, hits hard, always on you.", "Clears a doorway. Loads one shell at a time.", "Forty rounds and it climbs. Fire in short bursts.", "One round, one man, across the street."};
constexpr Named Kits[2] = {{"Doctor's bag", "Three patch-ups for whoever needs one."}, {"Ammunition crate", "Three refills for both guns."}};
struct Gadget { const char* Name; const char* Text; char How; }; // How: t thrown, s set, f at the fuse box, k kept. By nr::EGadget
constexpr Gadget Gadgets[8] = {{"Tripwire", "Trips whoever walks through. Set it after gas or smoke and it pulls the pin.", 's'}, {"Noisemaker", "Throw it. The guard goes to look.", 't'}, {"Smoke", "Throw it. Nobody sees through for ten seconds.", 't'}, {"Decoy", "A wind-up lure. Holds a guard longer than noise.", 't'}, {"Magnet", "Keep it on you: the safe forgives a wider miss.", 'k'}, {"Fuse jumper", "Set it at the fuse box. Lights out six seconds later.", 'f'}, {"Sleeping gas", "Puts a room to sleep. Stay out of it yourself.", 't'}, {"Spring trap", "Set it in a doorway. Takes one guard down.", 's'}};
constexpr const char* Prepared[16] = {"He sits up by the back door. That lock takes far longer now.", "The skylight is bolted. It takes far longer.", "The cellar grate is welded. It takes far longer.", "The windows are barred.", "His men look down for wires and traps.", "His men no longer walk towards odd noises.", "His men carry gas masks.", "There are spare fuses by the box. Darkness will be short.", "Two men walk the shop, not one.", "Your face is on a poster behind the counter.", "His men are armed.", "A steel shutter hangs in front. It can be cranked up, slowly.", "The bell has its own battery. Cut it by the back room door.", "A sergeant stands on the street. Watch where he looks.", "Police wait on the short way home. Take another street.", "The safe door is reinforced. The drill needs longer; the dial does not care."}; // by nr::ECounter
constexpr const char* Facts[20] = {"how you got in: the back door", "how you got in: the skylight", "how you got in: the grate", "the window", "the tripwire", "the noisemaker", "the smoke", "the decoy", "the magnet", "the fuse trick", "the gas", "the spring trap", "your face", "gunfire", "how you got in: the front", "the drill", "the dark", "the dead telephone", "four masks and a lot of noise", "the car"}; // by nr::EFact
static_assert(std::size(Facts) == size_t(nr::EFact::Count), "words for every fact");
constexpr Named Finds[4] = {{"The gramophone", "It plays better than it should. Somebody oiled it this week."}, {"Letter on the desk", "\"Keep the page in the safe with the rest. If a Calloway comes back to Port Sorrow, you never saw it. Meridian does not pay twice.\""}, {"The stopped clock", "Seventeen minutes past two. The papers said a quarter past. Somebody made sure nobody asked."}, {"Ticket 4471", "\"Gentleman's pocket watch, engraved. W. CALLOWAY. Unredeemed.\" It still runs."}};
constexpr const char* GunPictures[8] = {"M8 30h50v-9h-7l-3-6H30l-5 5H10l-2 4zM52 30l14 26-13 5-12-24z", "M2 27h100v7H2zM28 34h32v7H28zM102 25l20 3 24 14-3 11-28-10-14-9z", "M2 24h36v5H2zM8 20h3v4H8zM36 20h50l8 3v11H36zM30 31h20v7H30zM94 25l18 2 32 9-2 16-26-8-22-8zM84 34l3 17 9-1-2-16z", "M2 28h76v5H2zM78 25h28l40 8-2 14-34-8-32-3zM66 14h46v7H66z", "M50 20h44l4 3v11H50zM66 34h32l12 25-15 4-11-24H66z", "M30 18h72l5 4v13H30zM38 35h66l13 27-17 4-11-25H38z", "M10 22h74v6H10zM10 29h74v6H10zM34 36h34l-3 6H37zM84 20l20 2 34 15-3 12-34-10-17-4z", "M6 25h34v5H6zM36 20h62v15H36zM98 22l10 2 34 2v21l-9 1-20-12-15-2zM58 35h13l-3 23H56z"}; // from 4 on: Sparrow, Courier, Doorman, Canal, as in Art/unreal/guns // filled, on a sheet of 148 x 66
constexpr const char* GunStrokes[8] = {"M41 37q2 8 10 6", "M100 35q1 9 10 7", "", "M76 21v5M102 21v5M104 35q2 9 10 6", "M70 35q1 9 12 8", "M62 36q1 10 17 9", "M86 37q2 9 12 6", "M78 36q1 10 11 8"};

// ---- settings: every row of OptionRows() that the player may turn, with its words ----
struct Setting { const char* Id; const char* Name; const char* Note; char Unit; std::vector<const char*> Choices; }; // Unit % as percent, d degrees, x factor, s stops, 0 choices. Choices empty: On and Off
struct Page { const char* Name; std::vector<Setting> Rows; };
inline const std::vector<Page>& Settings() {
	static const std::vector<Page> L{
		{"Sound", {{"master", "Everything", "", '%', {}}, {"music", "Music", "", '%', {}}, {"fx", "Guns and effects", "", '%', {}}, {"voice", "Voices", "", '%', {}}, {"ambience", "Rain and city", "", '%', {}}, {"mute", "Silence", "", 0, {}}, {"subs", "Subtitles", "", 0, {}}}},
		{"Picture", {{"bright", "Brightness", "One step to the right lets in a fifth more light", 's', {}}, {"gfx", "Quality", "Low runs fast. High lights everything fully and needs a strong card", 0, {"Low", "Medium", "High"}}, {"limit", "Frame limit", "", 0, {"None", "30", "60", "90", "120"}}, {"fov", "Field of view", "", 'd', {}}, {"noir", "Black and white film", "Only red keeps its colour", 0, {}}, {"text", "Text size", "", '%', {}}, {"contrast", "Strong contrast", "", 0, {}}, {"fps", "Show frames per second", "", 0, {}}}},
		{"Comfort", {{"shake", "Screen shake", "", '%', {}}, {"flash", "Flashes and flicker", "Off softens muzzle light and lightning", 0, {}}, {"motion", "Less motion", "No head sway, no tilting, calm menus", 0, {}}, {"bob", "Head movement when walking", "", 0, {}}, {"marks", "Signs in the street", "Goal, bags and partners", 0, {}}, {"advice", "Tips while playing", "", 0, {}}}},
		{"Play", {{"level", "Difficulty", "For the next job", 0, {"Easy", "Normal", "Hard"}}, {"seat", "View in the car", "Can be changed while driving", 0, {"From behind", "Driver seat"}}, {"films", "Cinematic sequences", "Short scenes, like the first police car. Hold a key to skip one", 0, {"Never", "Only the first time", "Always"}}, {"hints", "Keys at the bottom of the screen", "What you can press right now", 0, {"Never", "When something changes", "Always"}}}},
		{"Mouse and keys", {{"sens", "Look speed", "", 'x', {}}, {"aimSens", "Look speed while aiming", "1.00 moves the picture as fast as without aiming", 'x', {}}, {"invert", "Invert up and down", "", 0, {}}, {"holdAim", "Aim", "", 0, {"Press once", "Hold"}}, {"holdSprint", "Run", "", 0, {"Press once", "Hold"}}, {"holdCrouch", "Crouch", "", 0, {"Press once", "Hold"}}}},
		{"Controller", {{"padSens", "Look speed", "", 'x', {}}, {"padAimSens", "Look speed while aiming", "", 'x', {}}, {"padInvert", "Invert up and down", "", 0, {}}, {"swapSticks", "Swap the sticks", "Walk with the right one", 0, {}}, {"deadL", "Rest zone, walking stick", "Raise it if you walk without touching the stick", '%', {}}, {"deadR", "Rest zone, looking stick", "Raise it if the view drifts", '%', {}}, {"padCurve", "Fine control near the centre", "", 'x', {}}, {"aimHelp", "Aim help", "Slows down near a target and follows it a little", '%', {}}, {"padHoldAim", "Aim", "", 0, {"Press once", "Hold"}}, {"padHoldSprint", "Run", "", 0, {"Press once", "Hold"}}, {"padHoldCrouch", "Crouch", "", 0, {"Press once", "Hold"}}, {"vibrate", "Vibration", "", 0, {}}, {"padFamily", "Names of the buttons", "", 0, {"Xbox", "PlayStation", "Nintendo"}}}}};
	return L;
}
constexpr int Limits[5] = {0, 30, 60, 90, 120};

// ---- the morning paper ----
struct Front { std::string Head, Below; std::vector<std::string> Story; };
inline std::string Many(int N, const char* One, const char* More) { if (N == 1) return One; std::string S = More; const size_t I = S.find('#'); return I == std::string::npos ? S : S.substr(0, I) + std::to_string(N) + S.substr(I + 1); }
inline Front Write(const nrg::News& P) { // the headline comes from what really happened
	const nr::JobResult& R = P.R; const std::string Cash = Money(R.Gross); Front F; const auto Tell = [&](std::string S) { F.Story.push_back(std::move(S)); };
	if (R.Stage == nr::EJobStage::Lost) { F.Head = R.Sent ? "One caught, the loot gone" : R.Bags ? "Four masks, no escape" : "Pawnshop gang caught"; F.Below = R.Why != nr::ELoss::None ? std::string(nr::Losses[size_t(R.Why)].Paper) : "Police say the Canal Street job ended where it began."; }
	else if (R.bLoud && R.CopsDown >= 25) { F.Head = "War on Canal Street"; F.Below = Cash + " gone from Moreau's Loans. " + std::to_string(R.CopsDown) + " officers carried out of the rain, all of them breathing."; }
	else if (R.bLoud) { F.Head = R.Downs ? "Masked four shoot their way out" : "Out the front door"; F.Below = Cash + " taken from Moreau's Loans while half the precinct watched."; }
	else if (!P.Seen) { F.Head = "Night Crew strikes"; F.Below = Cash + " gone from Moreau's Loans, and nobody saw a thing."; }
	else { F.Head = P.Night > 1 ? "Pawnshop robbed again" : "Pawnshop robbed"; F.Below = Cash + " lifted from Moreau's Loans on Canal Street."; }
	const int M = int(std::lround(R.Seconds / 60.f)); const std::string Minutes = std::to_string(M) + " minutes";
	if (R.bLoud) Tell("The siege lasted " + (M < 2 ? "barely two minutes" : Minutes) + (R.Waves ? " and " + Many(R.Waves, "one police charge", "# police charges") : "") + ". Neighbours counted " + (R.Shots == 1 ? "one shot" : R.Shots ? std::to_string(R.Shots) + " shots, then stopped counting" : "no shots") + "."); else Tell("They were inside for about " + (M < 2 ? "a minute" : Minutes) + ". The rain washed off whatever they left on the step.");
	if (R.bPage) Tell("Mr. Moreau says one page of an old ledger is also missing. Asked what was on it, he closed the door."); if (R.Hostages) Tell(Many(R.Hostages, "One customer was", "# customers were") + " found tied with good rope and in good health."); if (R.CivHurt) Tell("Not everybody who was hurt last night wore a badge. This city will remember that.");
	if (float(R.ByCrew) > float(R.CopsDown) * .5f) Tell("Officers describe a tall woman with a pump gun \"who seemed to enjoy her work.\""); if (R.Left) Tell(Many(R.Left, "One of the gang was", "# of the gang were") + " left behind and will not be talking to this newspaper."); if (R.Sent) Tell("His partners got away on foot, each by another street, with " + Many(R.Sent, "one bag", "# bags") + " of the loot."); if (R.Stage == nr::EJobStage::Paid) Tell("The car was last seen going west with its lights off.");
	return F;
}

} // namespace nrs
