// Night Deposit core: what can be put on a gun, on the car, on the drill and on him, and what each piece changes (Docs/PHASE4_STEP2.md, sections 4 and 5). Every number of these stands here and nowhere else.
//   Fit F; F.Kind[int(EFitSlot::Barrel)] = 1;  const GunDef G = Fitted(EGun::Courier, F);   everything that reads the player's gun reads such a copy. Which gun it is travels beside it as an EGun, never as its place in Guns
//   CarWith(bits), DrillWith(bits, oiled), VestWith(vest, lining), BagUses, SkillEarly and the others: what the rest of his things change
#pragma once
#include "NRGuns.h"

namespace nr {

enum class EFitSlot : uint8_t { Barrel, Sight, Magazine, Grip, Action, Count }; // the order of nrh::ESlot, the workbench seen from close by
constexpr int FitSlots = int(EFitSlot::Count), FitKinds = 3, GunCount = int(EGun::Count);
struct Fit { uint8_t Kind[FitSlots] = {}; bool operator==(const Fit&) const = default; }; // for each slot 0 the old piece, 1 or 2 the bought one
constexpr bool TakesSilencer(EGun G) { return G == EGun::Sparrow || G == EGun::Courier || G == EGun::Canal; } // for the others the second barrel is the short one
constexpr bool TakesShells(EGun G) { return G == EGun::Alderman || G == EGun::Doorman; }                      // no longer magazine for these: stronger shells
constexpr int LongMagazine[GunCount] = {0, 2, 10, 2, 2, 4, 0, 5}; // rounds more

// A changed copy of the gun. The same pieces always give the same gun, and a piece that only lies on the shelf is not in F: it changes nothing
inline GunDef Fitted(EGun Gun, const Fit& F) {
	Gun = GunFrom(int(Gun)); GunDef G = Def(Gun); const auto K = [&F](EFitSlot S) { return int(F.Kind[int(S)]); }; const auto Kick = [&G](float By) { G.KickPitch *= By; G.KickYaw *= By; };
	if (K(EFitSlot::Barrel) == 1) { G.Near *= 1.25f; G.Far *= 1.2f; G.AimIn *= 1.2f; G.Ready *= 1.2f; }
	if (K(EFitSlot::Barrel) == 2) { if (TakesSilencer(Gun)) { G.Loud *= 0.35f; G.Body *= 0.9f; G.Near *= 0.9f; G.Ready *= 1.1f; } else { G.AimIn *= 0.8f; G.Ready *= 0.8f; G.SpreadMove *= 0.8f; G.Near *= 0.8f; G.Far *= 0.85f; } }
	if (K(EFitSlot::Sight) == 1) { G.AimIn *= 0.75f; G.Spread *= 1.15f; }
	if (K(EFitSlot::Sight) == 2) { G.SpreadAim *= 0.55f; G.SpreadShot *= 0.9f; G.AimIn *= 1.15f; }
	const auto Spare = [&G](float By) { G.Reserve = int(std::lround(float(G.Reserve) * By)); };
	if (K(EFitSlot::Magazine) == 1) { if (!TakesShells(Gun)) { G.Magazine += LongMagazine[int(Gun)]; G.Reload *= 1.15f; } else { if (Gun == EGun::Doorman) G.Near *= 1.4f; else G.Body *= 1.12f; Spare(0.8f); } }
	if (K(EFitSlot::Magazine) == 2) { G.Reload *= 0.8f; if (const int Less = int(float(G.Magazine) * 0.85f + 0.001f); Less >= 6) G.Magazine = Less; else Spare(0.85f); } // few rounds stay as many: then he carries fewer spare ones
	if (K(EFitSlot::Grip) == 1) { Kick(0.75f); G.SpreadShot *= 0.85f; G.Ready *= 1.15f; }
	if (K(EFitSlot::Grip) == 2) { G.Ready *= 0.75f; G.SpreadMove *= 0.8f; Kick(1.2f); }
	if (K(EFitSlot::Action) == 1) { G.Rate *= 1.15f; Kick(1.15f); G.SpreadShot *= 1.15f; }
	if (K(EFitSlot::Action) == 2) { G.Body *= 1.1f; G.Head *= 1.1f; G.Rate *= 0.9f; }
	return G;
}

// A part as one number, for the save, the events and EGoods::Part. EOwn::Fitted has the gun in Who and only slot * 10 + kind in Value
constexpr int PartCode(int Gun, int Slot, int Kind) { return Gun * 100 + Slot * 10 + Kind; }
constexpr int PartGun(int Code) { return Code / 100; } constexpr int PartSlot(int Code) { return Code / 10 % 10; } constexpr int PartKind(int Code) { return Code % 10; }
constexpr uint8_t PartReady[GunCount][FitSlots] = {{3, 3, 3, 3, 3}, {3, 3, 3, 3, 3}, {3, 3, 3, 3, 3}, {3, 3, 3, 3, 3}, {3, 3, 3, 3, 3}, {3, 3, 3, 3, 3}, {3, 3, 3, 3, 3}, {3, 3, 3, 3, 3}}; // bit 1: kind 1 has a finished model, bit 2: kind 2. Without it the part is not for sale. All 80 are made (nrh::Made, 2027-01-01)
constexpr bool IsPart(int Code) { return Code >= 0 && PartGun(Code) < GunCount && PartSlot(Code) < FitSlots && PartKind(Code) >= 1 && PartKind(Code) < FitKinds; }

struct PartWords { const char* Name; const char* Plus; const char* Minus; }; // Plus and Minus: at most 24 letters, they stand on the card
constexpr PartWords PartTexts[2][FitSlots] = {
	{{"Long barrel", "Hits farther away", "Slower to raise"}, {"Tall sight", "Faster on the mark", "Wide from the hip"}, {"Long magazine", "More rounds", "Slower to load"}, {"Broad grip", "Kicks less", "Slower to draw"}, {"Light action", "Fires faster", "Kicks more"}},
	{{"Silencer", "Hardly heard", "Hits less hard"}, {"Fine sight", "Steady far away", "Slower to aim"}, {"Quick magazine", "Loads faster", "Fewer rounds"}, {"Slim grip", "Steady on the run", "Kicks more"}, {"Heavy action", "Hits harder", "Fires slower"}}};
constexpr PartWords ShortBarrelText = {"Short barrel", "Quick in the hand", "Hits less far"}, HardShellsText = {"Strong shells", "Hits harder", "Fewer spare rounds"};
constexpr const PartWords& PartSays(EGun G, int Slot, int Kind) { return Slot == int(EFitSlot::Barrel) && Kind == 2 && !TakesSilencer(G) ? ShortBarrelText : Slot == int(EFitSlot::Magazine) && Kind == 1 && TakesShells(G) ? HardShellsText : PartTexts[Kind == 2][Slot < 0 || Slot >= FitSlots ? 0 : Slot]; }
constexpr const char* SlotWords[FitSlots] = {"Barrel", "Sight", "Magazine", "Grip", "Action"};

// ---- car, drill, vest, doctor's bag ----
enum ECarPart : uint32_t { CarTyres = 1, CarBoot = 2, CarPlates = 4, CarEngine = 8 }; // Drive::CarParts, only on his own car
enum EDrillPart : uint32_t { DrillCradle = 1, DrillBit = 2, DrillMotor = 4 };
enum class EVest : uint8_t { None, Coat, Padded, Steel, Count };
constexpr int CarPartCount = 4, DrillPartCount = 3;
constexpr const char* CarPartNames[] = {"Tyres", "Boot", "Plates", "Engine"};
constexpr const char* DrillPartNames[] = {"Cradle", "Bit", "Motor"};
constexpr const char* VestNames[] = {"", "Coat", "Padded vest", "Steel vest"};
static_assert(sizeof(VestNames) / sizeof(VestNames[0]) == size_t(EVest::Count) && sizeof(CarPartNames) / sizeof(CarPartNames[0]) == size_t(CarPartCount) && sizeof(DrillPartNames) / sizeof(DrillPartNames[0]) == size_t(DrillPartCount));

struct CarGear { float Grip = 1.f, Brake = 1.f, Pull = 1.f, Tough = 1.f, Top = 0.f, Mass = 0.f, Bag = 0.018f; }; // the first four: times the number of the car. Top (m/s) and Mass (kg): added. Bag: how much of the pull one bag costs
constexpr CarGear CarWith(uint32_t Parts) {
	CarGear G; if (Parts & CarTyres) { G.Grip *= 1.1f; G.Brake *= 1.08f; G.Top -= 1.5f; } if (Parts & CarBoot) { G.Bag = 0.010f; G.Grip *= 0.96f; }
	if (Parts & CarPlates) { G.Tough *= 1.4f; G.Mass += 180.f; G.Pull *= 0.94f; } if (Parts & CarEngine) { G.Pull *= 1.12f; G.Top += 2.f; G.Tough *= 0.9f; } return G;
}
struct DrillGear { float Time = 1.f; int Jams = 0; float Mend = 0.f; }; // Time: times the seconds of the level, with the trick Oiled Bit in it. Jams: added to those of the level, with the one that Oiled Bit saves; never under 1 in all (DrillJams). Mend: seconds more for mending
constexpr DrillGear DrillWith(uint32_t Parts, bool bOiled) {
	DrillGear G; if (bOiled) { G.Time *= 0.85f; --G.Jams; } if (Parts & DrillBit) { G.Time *= 0.9f; G.Mend += 1.f; } if (Parts & DrillMotor) { G.Time *= 0.88f; ++G.Jams; } if (Parts & DrillCradle) { G.Time *= 1.05f; --G.Jams; }
	G.Time = std::max(0.7f, G.Time); return G;
}
constexpr int DrillJams(int OfLevel, const DrillGear& G) { return std::max(1, OfLevel + G.Jams); }
struct VestGear { float Armour = 0.f, Wait = 0.f, Spare = 1.f, Walk = 1.f, Run = 1.f; }; // Armour: added, with the trick Steel Lining in it. Wait: seconds until the armour comes back, 0: as on this level. Spare: times the spare rounds. Walk, Run: times his speed
constexpr VestGear VestWith(EVest V, bool bLining) {
	VestGear G; if (bLining) G.Armour += 20.f; if (V == EVest::Coat) { G.Spare = 1.25f; G.Armour -= 5.f; } if (V == EVest::Padded) { G.Wait = 2.2f; G.Armour -= 10.f; } if (V == EVest::Steel) { G.Armour = std::min(35.f, G.Armour + 25.f); G.Walk = 0.96f; G.Run = 0.94f; } return G;
}
constexpr int BagUses[2] = {3, 4}; constexpr float BagSlower = 1.f; // the doctor's bag, and the bigger one: how often it helps, and how many seconds longer he needs to put the bigger one down
// What a partner can do once the bond is there: nothing, from 30, from 70 (JobSetup::Skill)
constexpr float SkillEarly[3] = {0.f, 4.f, 6.f};        // Dot tells the side of the next wave so many seconds earlier
constexpr float SkillCarry[3] = {1.f, 1.15f, 1.25f};    // Sal's speed with a bag
constexpr float SkillCar[3] = {0.f, 8.f, 14.f};         // and the car comes so many seconds sooner
constexpr int SkillJams[3] = {0, 1, 2};                 // Augie mends so many jams alone

struct GearShow { float Fit[FitSlots] = {}, Vest = 0.f, Skill = 0.f, Slot2 = 1.f; }; // numbers 188 to 195 of the state, Job::ShowGear. Fit: kinds on the gun in his hands. Vest: EVest. Skill: bits of the partners whose skill works now, 1 Dot, 2 Sal, 4 Augie. Slot2: 1 when he has a second gun, 0 when that hand is empty

} // namespace nr
