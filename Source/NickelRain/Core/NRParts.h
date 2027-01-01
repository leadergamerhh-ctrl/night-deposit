// Night Deposit core: what can be put on a gun, on the car, on the drill and on him. The types, the words and the signatures of phase 4, step 2; the numbers come from MONEY (Docs/PHASE4_STEP2.md, sections 4 and 5).
//   Fit F; F.Kind[int(EFitSlot::Barrel)] = 1;  const GunDef G = Fitted(EGun::Courier, F);   everything that reads the player's gun reads such a copy. Which gun it is travels beside it as an EGun, never as its place in Guns
#pragma once
#include "NRGuns.h"

namespace nr {

enum class EFitSlot : uint8_t { Barrel, Sight, Magazine, Grip, Action, Count }; // the order of nrh::ESlot, the workbench seen from close by
constexpr int FitSlots = int(EFitSlot::Count), FitKinds = 3, GunCount = int(EGun::Count);
struct Fit { uint8_t Kind[FitSlots] = {}; bool operator==(const Fit&) const = default; }; // for each slot 0 the old piece, 1 or 2 the bought one
inline GunDef Fitted(EGun G, const Fit& F) { (void)F; return Def(G); } // MONEY: the table of section 4. Until then every piece is like the old one

// A part as one number, for the save, the events and EGoods::Part. EOwn::Fitted has the gun in Who and only slot * 10 + kind in Value
constexpr int PartCode(int Gun, int Slot, int Kind) { return Gun * 100 + Slot * 10 + Kind; }
constexpr int PartGun(int Code) { return Code / 100; } constexpr int PartSlot(int Code) { return Code / 10 % 10; } constexpr int PartKind(int Code) { return Code % 10; }
constexpr uint8_t PartReady[GunCount][FitSlots] = {{3, 3, 3, 3, 3}, {3, 3, 3, 3, 3}, {3, 3, 3, 3, 3}, {3, 3, 3, 3, 3}, {3, 3, 3, 3, 3}, {3, 3, 3, 3, 3}, {3, 3, 3, 3, 3}, {3, 3, 3, 3, 3}}; // bit 1: kind 1 has a finished model, bit 2: kind 2. Without it the part is not for sale. All 80 are made (nrh::Made, 2027-01-01)

struct PartWords { const char* Name; const char* Plus; const char* Minus; }; // Plus and Minus: at most 24 letters, they stand on the card
constexpr PartWords PartTexts[2][FitSlots] = {
	{{"Long barrel", "Hits farther away", "Slower to raise"}, {"Tall sight", "Faster on the mark", "Wide from the hip"}, {"Long magazine", "More rounds", "Slower to load"}, {"Broad grip", "Kicks less", "Slower to draw"}, {"Light action", "Fires faster", "Kicks more"}},
	{{"Silencer", "Hardly heard", "Hits less hard"}, {"Fine sight", "Steady far away", "Slower to aim"}, {"Quick magazine", "Loads faster", "Fewer rounds"}, {"Slim grip", "Steady on the run", "Kicks more"}, {"Heavy action", "Hits harder", "Fires slower"}}};
constexpr PartWords ShortBarrelText = {"Short barrel", "Quick in the hand", "Hits less far"}, HardShellsText = {"Strong shells", "Hits harder", "Fewer spare rounds"};
constexpr bool TakesSilencer(EGun G) { return G == EGun::Sparrow || G == EGun::Courier || G == EGun::Canal; } // for the others the second barrel is the short one
constexpr const PartWords& PartSays(EGun G, int Slot, int Kind) { return Slot == int(EFitSlot::Barrel) && Kind == 2 && !TakesSilencer(G) ? ShortBarrelText : Slot == int(EFitSlot::Magazine) && Kind == 1 && (G == EGun::Alderman || G == EGun::Doorman) ? HardShellsText : PartTexts[Kind == 2][Slot < 0 || Slot >= FitSlots ? 0 : Slot]; }

// ---- car, drill, vest, doctor's bag ----
enum ECarPart : uint32_t { CarTyres = 1, CarBoot = 2, CarPlates = 4, CarEngine = 8 }; // Drive::CarParts, only on his own car
enum EDrillPart : uint32_t { DrillCradle = 1, DrillBit = 2, DrillMotor = 4 };
enum class EVest : uint8_t { None, Coat, Padded, Steel, Count };
constexpr const char* CarPartNames[] = {"Tyres", "Boot", "Plates", "Engine"};
constexpr const char* DrillPartNames[] = {"Cradle", "Bit", "Motor"};
constexpr const char* VestNames[] = {"", "Coat", "Padded vest", "Steel vest"};
static_assert(sizeof(VestNames) / sizeof(VestNames[0]) == size_t(EVest::Count));

struct GearShow { float Fit[FitSlots] = {}, Vest = 0.f, Skill = 0.f, Slot2 = 1.f; }; // numbers 188 to 195 of the state, Job::ShowGear. Fit: kinds on the gun in his hands. Vest: EVest. Skill: bits of the partners whose skill works now, 1 Dot, 2 Sal, 4 Augie. Slot2: 1 when he has a second gun, 0 when that hand is empty

} // namespace nr
