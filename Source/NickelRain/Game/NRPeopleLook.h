// People in Unreal, the part without Unreal in it: who wears what. Colours are rows of the palette that Art/unreal/people/make_people.py paints.
#pragma once
#include "Game/NRPeopleAct.h"
#include "Game/NRGameState.h"
#include "Game/NRTownStores.h"

namespace nrp {

enum class EFigure : uint8_t { Officer, Trench, Suit, Woman, Count };
constexpr const char* FigureNames[] = {"SK_P_Officer", "SK_P_Trench", "SK_P_Suit", "SK_P_Woman"}; // and _L1, _L2 further off
enum class EPiece : uint8_t { Helmet, Plate, Tank, GasMask, Coil, StripesL, StripesR, Brim, Case, Heron, Moon, Furnace, Clock, Alderman, Harbor, Riveter, Longshore, Torch, Umbrella, Suitcase, Bag, Phone, Club, Cutters, Spanner, Grenade, Paper, Lantern, Tray, Toolbag, Glass, Brooch, Silver, Fur, Notes, Pipe, Handbag, Envelope, Extra, Bundle, Rope, Apron, Cap, Bow, CapDark, Flat, Bib, Long, VestCoat, VestPadded, VestSteel, LadyHat, Tape, CapSea, HatSailor, Sparrow, Courier, Doorman, Canal, Count }; // the last four are the models of the hands, in the folder Hands
constexpr const char* PieceNames[] = {"SM_P_Helmet", "SM_P_Plate", "SM_P_Tank", "SM_P_GasMask", "SM_P_Coil", "SM_P_Stripes_L", "SM_P_Stripes_R", "SM_P_Brim", "SM_P_Case", "SM_P_Mask_Heron", "SM_P_Mask_Moon", "SM_P_Mask_Furnace", "SM_P_Mask_Clock", "SM_P_Alderman", "SM_P_Harbor", "SM_P_Riveter", "SM_P_Longshore",
	"SM_P_Torch", "SM_P_Umbrella", "SM_P_Suitcase", "SM_P_Bag", "SM_P_Phone", "SM_P_Club", "SM_P_Cutters", "SM_P_Spanner", "SM_P_Grenade", "SM_P_Paper", "SM_P_Lantern", "SM_P_Tray", "SM_P_Toolbag", "SM_P_Glass", "SM_P_Brooch", "SM_P_Silver", "SM_P_Fur", "SM_P_Notes", "SM_P_Pipe", "SM_P_Handbag", "SM_P_Envelope", "SM_P_Extra", "SM_P_Bundle", "SM_P_Rope", "SM_P_Apron", "SM_P_Cap", "SM_P_Bow", "SM_P_CapDark", "SM_P_Flat", "SM_P_Bib", "SM_P_Long", "SM_P_VestCoat", "SM_P_VestPadded", "SM_P_VestSteel", "SM_P_LadyHat", "SM_P_Tape", "SM_P_CapSea", "SM_P_HatSailor", "SM_Gun_Sparrow", "SM_Gun_Courier", "SM_Gun_Doorman", "SM_Gun_Canal"};
inline int Borrowed = 0; // what he himself wears: 0 his own coat, 1 night watchman, 2 telephone man, 3 waiter, 4 policeman, 5 his second coat. nr.Suit sets it until the rules know it
inline int Vest = 0, TryVest = -1; // nr::EVest: what he wears over his own coat, from the rules. nr.Vest 0 to 3 sets another one
inline int VestOn() { const int V = TryVest >= 0 ? TryVest : Vest; return V > 0 && V < int(nr::EVest::Count) ? V : 0; }
inline float ShowHim = 0.f; // below 0: from behind; for testers: he stands so many metres before himself, as in a tall mirror
static_assert(std::size(FigureNames) == size_t(EFigure::Count) && std::size(PieceNames) == size_t(EPiece::Count));

struct Outfit { const char* Name; int First, Count; };
constexpr Outfit Outfits[] = {
#include "Game/NRPeopleData.inl"
};
constexpr int FirstScene = 900; // the people of chance, NRPeopleCity.h: 0 her with the purse, 1 the driver, 2 and 3 who quarrel, 4 the sailor, 5 the man in the doorway, 6 of the tow truck, 7 the boy, 8 the officer at the counter
constexpr int FirstBuyer = 920; // Person::Id of Mrs. Pell, Captain Rourke and Otto
constexpr int PaletteRows = 128;
constexpr bool Same(const char* A, const char* B) { while (*A && *A == *B) { ++A; ++B; } return *A == *B; }
constexpr int RowOf(const char* Name, unsigned Which) { for (const Outfit& O : Outfits) if (Same(O.Name, Name)) return O.First + int(Which % unsigned(O.Count)); return 0; }

struct Clothes { EFigure Figure = EFigure::Suit; int Row = 0; float Scale = 1.f; EPiece Worn[4]; int WornCount = 0; bool bHat = true; }; // bHat: the hat of the figure is seen, not a helmet
constexpr unsigned Mixed_(unsigned A) { A ^= A >> 15; A *= 0x2c1b3c6du; A ^= A >> 12; A *= 0x297a2d39u; return A ^ (A >> 15); }

inline Clothes DressOf(const nrg::Person& P, bool bTankGone = false) {
	using enum nr::EKind; const bool bBroken = P.Flags & nr::FlagBroken; Clothes C; // the rules give a helmet to the riot officer alone: nobody else may show one, it tells the player where to shoot
	 const unsigned N = Mixed_(unsigned(P.Key()) * 31u + unsigned(P.Look) * 7u + unsigned(P.Kind)); const float Tall = .965f + .07f * float((N >> 9) & 255u) / 255.f; const auto Wear = [&](EPiece W) { C.Worn[C.WornCount++] = W; };
	const auto Cop = [&](const char* Row) { C.Figure = EFigure::Officer; C.Row = RowOf(Row, N); C.Scale = .98f + .05f * float((N >> 9) & 255u) / 255.f; };
	if (const int K = P.Id - FirstBuyer; !P.bWalker && K >= 0 && K < 3) { C.Figure = K ? EFigure::Suit : EFigure::Woman; C.Row = RowOf("Buyers", unsigned(K)); C.Scale = K == 0 ? .915f : K == 1 ? 1.02f : .96f; C.bHat = false; Wear(K == 0 ? EPiece::LadyHat : K == 1 ? EPiece::CapSea : EPiece::Tape); return C; } // phase 4, step 3
	if (const int K = P.Id - FirstScene; !P.bWalker && K >= 0 && K < 9) { // phase 4, step 3, point 13
		if (K == 8) { C.Figure = EFigure::Officer; C.Row = RowOf("Patrolman", 2); C.Scale = 1.01f; C.bHat = false; return C; } // his cap lies on the counter
		C.Figure = K == 0 ? EFigure::Woman : K == 2 || K == 4 || K == 5 ? EFigure::Trench : EFigure::Suit; C.bHat = K != 4 && K != 6 && K != 7; C.Scale = K == 0 ? .93f : K == 7 ? .79f : K == 2 ? 1.04f : K == 4 ? 1.02f : .98f;
		C.Row = K == 0 ? RowOf("Woman", 5) : K == 4 ? RowOf("Borrowed", 0) : K == 6 ? RowOf("Borrowed", 1) : K == 7 ? RowOf("Suit", 9) : C.Figure == EFigure::Suit ? RowOf("Suit", unsigned(K * 5)) : RowOf("Trench", unsigned(K * 3)); if (K == 4) Wear(EPiece::HatSailor); if (K == 6) { Wear(EPiece::Flat); Wear(EPiece::Bib); } if (K == 7) Wear(EPiece::Flat); return C; }
	switch (P.Kind) {
	case Watchman: Cop("Watchman"); break; case Patrolman: Cop("Patrolman"); break; case nr::EKind::Marksman: Cop("Marksman"); C.bHat = false; Wear(EPiece::Brim); Wear(EPiece::Case); break; case Sergeant: Cop("Sergeant"); C.Scale = 1.02f; Wear(EPiece::StripesL); Wear(EPiece::StripesR); break;
	case Riot: Cop("Riot"); C.bHat = false; if (!bBroken) Wear(EPiece::Helmet); break;
	case Bulldog: Cop("Bulldog"); C.Scale = 1.07f; if (!bBroken) Wear(EPiece::Plate); break;
	case Gasser: Cop("Gasser"); C.bHat = false; Wear(EPiece::GasMask); if (!bTankGone) Wear(EPiece::Tank); break;
	case Lineman: Cop("Lineman"); Wear(EPiece::Coil); break;
	case Woman: if (P.Id == Waitress && !P.bWalker) { C.Figure = EFigure::Woman; C.Row = RowOf("Waitress", 0); C.Scale = .93f; C.bHat = false; Wear(EPiece::Apron); break; } // the cafe: no hat, NRPeopleRooms.h
		C.Figure = EFigure::Woman; C.Row = RowOf("Woman", N); C.Scale = .935f * Tall; break;
	case Dot: if (P.Id == 990 && Borrowed > 0) { C.Figure = Borrowed == 4 ? EFigure::Officer : Borrowed == 1 || Borrowed == 5 ? EFigure::Trench : EFigure::Suit; C.Row = RowOf("Borrowed", unsigned(Borrowed - 1)); C.Scale = 1.f; C.bHat = C.Figure == EFigure::Officer; if (Borrowed == 1) Wear(EPiece::CapDark); else if (Borrowed == 2) { Wear(EPiece::Cap); Wear(EPiece::Bib); } else if (Borrowed == 3) { Wear(EPiece::Bow); Wear(EPiece::Long); } else if (Borrowed == 5) Wear(EPiece::Flat); if (P.Masked()) Wear(EPiece::Heron); break; }
		if (P.Id == 990) { C.Figure = EFigure::Trench; C.Row = RowOf("Wren", 0); C.Scale = 1.f; if (const int V = VestOn()) Wear(EPiece(int(EPiece::VestCoat) + V - 1)); /* under borrowed clothes nobody sees it */ if (P.Masked()) Wear(EPiece::Heron); break; } C.Figure = EFigure::Woman; C.Row = RowOf("Dot", 0); C.Scale = .945f; if (P.Masked()) Wear(EPiece::Moon); break; // 990: the player himself in the opening
	case Sal: C.Figure = EFigure::Trench; C.Row = RowOf("Sal", 0); C.Scale = 1.045f; if (P.Masked()) Wear(EPiece::Furnace); break;
	case Augie: C.Figure = EFigure::Trench; C.Row = RowOf("Augie", 0); C.Scale = .975f; if (P.Masked()) Wear(EPiece::Clock); break;
	default: if (!P.bWalker && P.Id == HotelClerk) { C.Figure = EFigure::Suit; C.Row = RowOf("Porter", 0); C.Scale = 1.01f; C.bHat = false; break; }
		if (!P.bWalker && P.Id >= FirstNewsman && P.Id < FirstNewsman + 2) { C.Figure = EFigure::Trench; C.Row = RowOf("Trench", P.Id == FirstNewsman ? 11 : 6); C.Scale = .965f; break; }
		if (P.Id == 400 && !P.bWalker) { C.Figure = EFigure::Suit; C.Row = RowOf("Clerk", 0); C.Scale = .97f; C.bHat = false; break; } // he works here: no hat
		if (const int K = P.Id - nrt::FirstKeeper; !P.bWalker && K >= 0 && K <= nrt::StoreCount) { if (K == nrt::TicketBox) { C.Figure = EFigure::Woman; C.Row = RowOf("Woman", 1); C.Scale = .925f; C.bHat = false; break; } /* the cashier */ if (K >= 4) { C.Figure = EFigure::Suit; C.Row = K == 4 ? RowOf("Suit", 3) : RowOf("Clerk", 0); C.Scale = K == 4 ? 1.01f : .87f; C.bHat = false; break; } /* Halloran and his boy */ if (K == 3) { C.Figure = EFigure::Woman; C.Row = RowOf("Woman", 3); C.Scale = .93f; C.bHat = false; break; } /* Mrs. Ackerly */ C.Figure = K == 1 ? EFigure::Trench : EFigure::Suit; C.Row = K == 0 ? RowOf("Clerk", 0) : K == 1 ? RowOf("Trench", 5) : RowOf("Borrowed", 1); C.Scale = K == 2 ? 1.04f : K == 1 ? 1.f : .96f; C.bHat = K == 1; if (K == 2) { Wear(EPiece::Flat); Wear(EPiece::Bib); } break; } // the scrap dealer: overalls and a flat cap
		C.Figure = (N & 3u) < 2u ? EFigure::Suit : EFigure::Trench; C.Row = RowOf(C.Figure == EFigure::Suit ? "Suit" : "Trench", N >> 3); C.Scale = Tall; break; }
	return C;
}
constexpr EBone BoneOf(EPiece W) { switch (W) { case EPiece::Plate: case EPiece::Tank: case EPiece::Case: return Spine2; case EPiece::Bow: case EPiece::Bib: case EPiece::VestPadded: case EPiece::VestSteel: return Spine2; case EPiece::VestCoat: return Spine1; case EPiece::Long: return Pelvis; case EPiece::Tape: return Spine2; case EPiece::Coil: return Spine1; case EPiece::StripesL: return UpperArmL; case EPiece::StripesR: return UpperArmR; case EPiece::Apron: return Pelvis; default: return Head; } } // what a worn piece hangs on
constexpr EPiece PieceOf(EHeld H) { return EPiece(int(EPiece::Torch) + int(H) - int(EHeld::Torch)); } // same order in both lists
static_assert(PieceOf(EHeld::Grenade) == EPiece::Grenade && PieceOf(EHeld::Bag) == EPiece::Bag && PieceOf(EHeld::Phone) == EPiece::Phone && PieceOf(EHeld::Spanner) == EPiece::Spanner && PieceOf(EHeld::Toolbag) == EPiece::Toolbag && PieceOf(EHeld::Bundle) == EPiece::Bundle);
inline float SizeOf(EFigure F) { return F == EFigure::Woman ? .935f : 1.f; } // how the model was built; what is left of Clothes::Scale goes onto the component

} // namespace nrp
