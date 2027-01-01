// What one sees of a street that is still hot (phase 4, step 3, point 11): notices on its lamp posts, a squad car at the curb without lights, the shutters of the small places. Models: Art/hotstreet.py. The officers: NRPeopleCity.h. Data: NRTownCity.h.
// Nothing here stands in the map: the pieces are made when the first street gets hot, and moved to the hot street nearest to him.
#include "Game/NRTownCity.h"
#include "Game/NRTownWork.h"
#include "Game/NRGameFlow.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "EngineUtils.h"
#include "Game/NRTownGroup.h"
#include "Game/NRHandsHeld.h"
#include "Core/NRNooks.h"
#include "Materials/MaterialInstanceDynamic.h"

#if !UE_BUILD_SHIPPING
static int32 CityNumber(const TArray<FString>& A, int32 K, int32 Without, int32 Most) { return A.IsValidIndex(K) ? FMath::Clamp(FCString::Atoi(*A[K]), 0, Most) : Without; }
using FCityTry = FConsoleCommandWithArgsDelegate;
static FAutoConsoleCommand SetCrowd(TEXT("nr.Crowd"), TEXT("0 to 36 people in Canal Street, in pairs who stop at windows, and groups out of hotel, Comet and theater; as many bodies are drawn. Without a number: off"), FCityTry::CreateLambda([](const TArray<FString>& A) { nrt::TryCrowd = A.Num() ? FMath::Clamp(FCString::Atoi(*A[0]), 0, 36) : -1; }));
static FAutoConsoleCommand SetDoubt(TEXT("nr.Doubt"), TEXT("0 to 3 [1: an officer]: somebody before him looks away, turns the head, turns the body, comes; without a number nobody"), FCityTry::CreateLambda([](const TArray<FString>& A) { const int32 Who = CityNumber(A, 1, 0, 1); if (Who != nrt::TryDoubtWho) nrt::TryDoubt = -1; nrt::TryDoubtWho = Who; nrt::TryDoubt = CityNumber(A, 0, -1, 3); ++nrt::DoubtAsked; }));
static FAutoConsoleCommand SetHeat(TEXT("nr.Heat"), TEXT("street 0 to 16, heat 0 to 100: how hot it is; without numbers all are calm"), FCityTry::CreateLambda([](const TArray<FString>& A) { if (A.Num() < 2) { nrt::Hot = nr::HotStreets(); nrt::bHot = false; return; } nrt::bHot = true; nrt::Hot.Heat[CityNumber(A, 0, nr::HotelStreet, nr::StreetCount - 1)] = float(CityNumber(A, 1, 0, 100)); nrt::Hot.Paper(); }));
static FAutoConsoleCommand SetBuyer(TEXT("nr.Buyer"), TEXT("0 Mrs. Pell, 1 Captain Rourke, 2 Otto [0 waits, 1 looks at the piece, 2 nods, 3 shakes the head, 4 counts]; he stands before them; without a number by the clock"), FCityTry::CreateLambda([](const TArray<FString>& A) { const int32 Was = nrt::TryBuyer; nrt::TryBuyer = CityNumber(A, 0, -1, 2); nrt::TryBuyerDoes = CityNumber(A, 1, -1, 4); if (nrt::TryBuyer >= 0 && nrt::TryBuyer != Was) { const nr::Pt P = nr::Buyers[nrt::TryBuyer].At; IConsoleManager::Get().ProcessUserConsoleInput(*FString::Printf(TEXT("nr.At %f %f"), P.X, P.Y), *GLog, nullptr); } }));
static void TryChance(const TArray<FString>& A)
{
	const int32 K = CityNumber(A, 0, -1, nr::ChanceCount - 1), C = CityNumber(A, 1, -1, 1);
	nrt::Scene& Q = nrt::Chanced;
	if (K >= 0 && K == Q.Who) { Q.Choice = C; Q.Since = Q.T; return; } // the same one: what he chose
	Q = nrt::Scene();
	if (K < 0) return;
	const nr::ChanceSpot Spots[] = {nr::PurseSpots[0], {{-30.f, -12.f}, {1.f, 0.f}, {-29.7f, -10.1f}}, {{14.f, -12.f}, {0.f, 1.f}, {14.f, -12.f}}, nr::HumSpots[0], nr::BoothSpots[0], nr::CoffeeSpots[0], {{32.f, -11.9f}, {1.f, 0.f}, {32.3f, -10.f}}, nr::SailorSpots[0], {{12.f, -10.f}, {0.f, 1.f}, {}}, nr::DoorSpots[0], {{9.f, -12.f}, {1.f, 0.f}, {}}, nr::PaperSpots[0]};
	nr::ChanceSpot P = Spots[K];
	if (nr::EChance(K) == nr::EChance::Stalled) { P.At = {nr::district::Streets[4].A.X, nr::district::Streets[1].A.Y - 2.f}; P.Other = P.At + nr::Pt{.3f, 1.9f}; }
	Q.bTry = true; Q.Who = K; Q.Choice = C; Q.At = P.At; Q.Face = P.Face; Q.Other = P.Other;
	nr::Pt To = P.At + P.Face * 5.f;
	if (nr::EChance(K) == nr::EChance::LostPurse) To = P.At - P.Face * 3.4f;
	if (nr::EChance(K) == nr::EChance::CoffeeForLaw) To = P.At;
	IConsoleManager::Get().ProcessUserConsoleInput(*FString::Printf(TEXT("nr.At %f %f"), To.X, To.Y), *GLog, nullptr);
}
static FAutoConsoleCommand SetChance(TEXT("nr.Chance"), TEXT("0 to 11 [0 or 1: what he chose]: purse, stalled car, crate, humming car, booth, coffee, bump, sailor, lamps out, wrong man, tow truck, headlines; without a number nothing"), FCityTry::CreateStatic(&TryChance));
#endif

namespace
{
constexpr int32 Notices = 8, CarAt = Notices, CarBits = 5, ShutAt = CarAt + CarBits; // one body and four wheels
struct FShutter { const TCHAR* Half; const TCHAR* Full; float X, Y, Yaw; };
constexpr FShutter Shutters[] = {{TEXT("SM_Heat_Cafe_Half"), TEXT("SM_Heat_Cafe_Full"), 37.7f, 0.f, 0.f}, {TEXT("SM_Heat_News_Half"), TEXT("SM_News_Shut"), 21.6f, -17.f, 0.f}, {TEXT("SM_Heat_News_Half"), TEXT("SM_News_Shut"), 66.34f, -30.8f, 180.f}, {TEXT("SM_Heat_Box_Half"), TEXT("SM_Store_Box_Shut"), 13.7f, 0.f, 0.f}};
constexpr int32 ShutCount = UE_ARRAY_COUNT(Shutters);
}

void ANRTown::ShowCity(const nrg::Moment& M)
{
	const float Day = 1.f - M.Game.Day.Lamps; // the lamps of the city burn only in the evening, but this alley is dark at four already
	const bool bOtto = Day > .01f && FMath::Square(M.S.X - 13.42f) + FMath::Square(M.S.Y - 12.84f) < 900.f && nrt::BuyerThere(2, M.Game.Day.Hour) && (nrt::TryBuyer == 2 || (M.World.Rules() && M.World.Rules()->W.Free({26.4f, -23.f})));
	if (bOtto && !StageLight) { StageLight = Bulb(FLinearColor(1.f, .72f, .42f), 0.f, 700.f); StageLight->SetWorldLocation(NRPlace::At(13.42f, 13.1f, 2.34f)); }
	if (StageLight) { if (StageLight->IsVisible() != bOtto) StageLight->SetVisibility(bOtto); if (bOtto) StageLight->SetIntensity(5.f * Day); }
	static int32 Was = -1; static TWeakObjectPtr<ANRTown> Of;
	if (Of.Get() != this) { Of = this; Was = -1; }
	const int32 S = nrt::HotNear(M.S.X, M.S.Y, nr::EBand::Hot), Band = S < 0 ? 0 : int32(nrt::Hot.BandOf(S)), Now = S < 0 ? -1 : S * 4 + Band;
	if (Now == Was) return;
	Was = Now;
	if (HotPieces.IsEmpty())
	{
		if (S < 0) return;
		for (int32 K = 0; K < Notices; ++K) HotPieces.Add(Piece(TEXT("SM_Heat_Notice"), TEXT("Town"), false));
		HotPieces.Add(Piece(TEXT("SM_PoliceCar_Body"), TEXT("Models")));
		for (int32 K = 1; K < CarBits; ++K) HotPieces.Add(Piece(TEXT("SM_Wheel_Sedan"), TEXT("Models")));
		for (const FShutter& Q : Shutters) { HotPieces.Add(Piece(Q.Half, TEXT("Town"))); HotPieces.Add(Piece(Q.Full, TEXT("Town"))); }
	}
	for (UStaticMeshComponent* C : HotPieces) C->SetVisibility(false);
	if (S < 0) return;
	const auto Stand = [&](int32 K, float X, float Y, float Z, float Yaw) { HotPieces[K]->SetWorldTransform(FTransform(FRotator(0., -Yaw, 0.), NRPlace::At(X, Y, Z))); HotPieces[K]->SetVisibility(true); };
	const nr::StreetPiece Q = nr::PieceOf(S);
	// the lamp posts of this street: on every one a notice, turned to those who walk along it
	int32 N = 0;
	for (const auto& B : nr::district::Boxes)
	{
		if (N >= Notices || FMath::Abs(B.HX - .2f) > .01f || FMath::Abs(B.HY - .2f) > .01f || FMath::Abs(B.Z1 - 3.4f) > .05f) continue;
		const float Along = Q.bNorth ? B.Y - Q.A.Y : B.X - Q.A.X, Aside = Q.bNorth ? B.X - Q.A.X : B.Y - Q.A.Y, Long = Q.bNorth ? Q.B.Y - Q.A.Y : Q.B.X - Q.A.X;
		if (Along < 4.f || Along > Long - 4.f || FMath::Abs(Aside) > 8.5f) continue;
		const float Base = Q.bNorth ? 0.f : 90.f, Flip = N & 1 ? 180.f : 0.f, In = Aside > 0.f ? 24.f : -24.f; // a little towards the pavement
		Stand(N++, B.X, B.Y, M.World.Ground(B.X, B.Y) + 1.7f, Base + Flip + (N & 1 ? -In : In));
	}
	if (nr::Pt At, Face; nr::HotStreets::CurbAt(S, At, Face))
	{
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Face.Y, Face.X)), Z = 0.f, C = Face.X, D = Face.Y;
		Stand(CarAt, At.X, At.Y, Z, Yaw);
		int32 K = CarAt + 1;
		for (const float X : {-1.62f, 1.62f}) for (const float Y : {-.805f, .805f}) Stand(K++, At.X + X * C - Y * D, At.Y + X * D + Y * C, Z + .35f, Yaw + (Y > 0.f ? 180.f : 0.f));
	}
	for (int32 K = 0; K < ShutCount; ++K) if (nr::StreetOf({Shutters[K].X, Shutters[K].Y}) == S)
		Stand(ShutAt + K * 2 + (Band >= int32(nr::EBand::Boiling) ? 1 : 0), Shutters[K].X, Shutters[K].Y, 0.f, Shutters[K].Yaw);
}

// ---------------------------------------------------------------- what happens by chance (point 13). Models: Art/chance.py. People: NRPeopleCity.h. Data: nrt::Chanced
namespace { enum EScenePiece : int32 { ScPurse, ScCrate, ScBurst, ScStalled, ScTow, ScFront, ScBack, ScCap, ScWheel, ScCount = ScWheel + 4 }; constexpr double ParcelGone = nrh::Pocket::StashGone; }

/** Small warm clouds of a motor, drawn with the steam of the street: NRTownSky.cpp asks here. */
int32 ANRTown::SceneSteam(FVector (&At)[2], float& Size, float& Tall) const
{
	const nrt::Scene& Q = nrt::Chanced;
	const auto From = [&](float Ahead, float Aside, float Up) { const float X = Q.At.X + Q.Face.X * Ahead + Q.Face.Y * Aside, Y = Q.At.Y + Q.Face.Y * Ahead - Q.Face.X * Aside; return FVector(X, Y, Up); };
	if (Q.Is(nr::EChance::Stalled)) { Size = .78f; Tall = .62f; At[0] = From(2.02f + Q.Roll(), 0.f, .84f); return Q.T - Q.Since > 20.f && Q.Choice == 0 ? 0 : 1; }
	if (Q.Is(nr::EChance::Bump)) { Size = .55f; Tall = .50f; At[0] = From(2.25f, .15f, .80f); return 1; }
	if (Q.Is(nr::EChance::EngineRunning)) { Size = .24f; Tall = .16f; At[0] = From(-2.72f, .37f, .22f); return 1; } // out of its exhaust
	return 0;
}

/** All street lamps share their glass. Those of the dark street step aside for copies with a glass of their own; -1 puts everything back. */
void ANRTown::DarkLamps(int32 Street)
{
	for (TActorIterator<ANRTownGroup> It(GetWorld()); It; ++It)
	{
		UHierarchicalInstancedStaticMeshComponent* C = It->Copies;
		if (!C || !C->GetStaticMesh() || C->GetStaticMesh()->GetName() != TEXT("SM_StreetLamp")) continue;
		for (int32 K = 0; K < C->GetInstanceCount(); ++K)
		{
			FTransform At;
			if (!C->GetInstanceTransform(K, At, true)) continue;
			const bool bAside = At.GetScale3D().X < .1;
			const nr::Pt P{float(At.GetLocation().X) * .01f, -float(At.GetLocation().Y) * .01f};
			const bool bWant = Street >= 0 && nr::StreetOf(P) == Street;
			if (bWant == bAside) continue;
			if (bWant)
			{
				UStaticMeshComponent* L = Piece(TEXT("SM_StreetLamp"), TEXT("Models"));
				L->SetWorldTransform(At);
				for (int32 Q = 0; Q < L->GetNumMaterials(); ++Q)
				{
					float Full = 0.f;
					UMaterialInterface* const Paint = C->GetMaterial(Q);
					L->SetMaterial(Q, Paint);
					if (!Paint || !Paint->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("Glow")), Full) || Full < .01f) continue;
					DarkGlass.Add(L->CreateDynamicMaterialInstance(Q, Paint));
					DarkFull.Add(Full);
				}
				DarkPosts.Add(L);
			}
			At.SetScale3D(FVector(bWant ? .001 : 1.));
			C->UpdateInstanceTransform(K, At, true, true, true);
		}
	}
	if (Street >= 0) return;
	for (UStaticMeshComponent* L : DarkPosts) if (L) L->DestroyComponent();
	DarkPosts.Reset(); DarkGlass.Reset(); DarkFull.Reset();
}

void ANRTown::ShowChance(const nrg::Moment& M)
{
	// the parcel where he hid it: it lies there from the moment his hand lets go (point 16)
	if (const nrh::Pocket& H = nrh::Pocket_; H.Stash >= 0.)
	{
		const bool bIn = H.Pushed() >= ParcelGone;
		if (bIn && nrt::StashAt < 0) { float Near = 9.f; for (int32 K = 0; K < nr::NookCount; ++K) if (const float D = FMath::Sqrt(FMath::Square(nr::Nooks[K].X - M.S.X) + FMath::Square(nr::Nooks[K].Y - M.S.Y)); D < Near) { Near = D; nrt::StashAt = K; } }
		if (!bIn) nrt::StashAt = -1;
	}
	if (nrt::StashAt >= 0 && !Parcel) Parcel = Piece(TEXT("SM_Ch_Parcel"), TEXT("Town"));
	if (Parcel)
	{
		const bool bLies = nrt::StashAt >= 0 && nrt::StashAt < nr::NookCount;
		if (Parcel->IsVisible() != bLies) Parcel->SetVisibility(bLies);
		if (bLies) { const nr::Nook& N = nr::Nooks[nrt::StashAt]; const float PX = N.X + N.RightX() * .34f - N.OutX * .22f, PY = N.Y + N.RightY() * .34f - N.OutY * .22f; Parcel->SetWorldTransform(FTransform(NRTownTo::Turned('Z', FMath::Atan2(N.RightY(), N.RightX()) + .35f), NRPlace::At(PX, PY, M.World.Ground(PX, PY) + (N.Kind == nr::ENook::Doorway ? .094f : .044f)))); }
	}
	const nrt::Scene& Q = nrt::Chanced;
	const bool bNow = Q.On() && nrg::EScreen(M.Game.Screen) == nrg::EScreen::Roam;
	// the lamps of one street. ShowDay switches them by the hour; here they go out on top of that
	if (const bool bDark = bNow && Q.Is(nr::EChance::LampsOut); bDark || bSceneDark)
	{
		const int32 S = bDark ? nr::StreetOf(Q.At) : -1;
		if (bDark != bSceneDark) DarkLamps(S);
		for (int32 K = 0; K < DarkGlass.Num(); ++K) DarkGlass[K]->SetScalarParameterValue(TEXT("Glow"), Q.Lit(float(K % 7)) ? DarkFull[K] : .004f);
		for (int32 K = 0; K < DuskLights.Num(); ++K)
		{
			const FNRTownWork::FDusk& D = W->Dusk[K];
			const nr::Pt P{float(DuskLights[K]->GetComponentLocation().X) * .01f, -float(DuskLights[K]->GetComponentLocation().Y) * .01f};
			const bool bOn = D.bOn && !(bDark && !D.bSign && nr::StreetOf(P) == S && !Q.Lit(float(K % 7)));
			if (DuskLights[K]->IsVisible() != bOn) DuskLights[K]->SetVisibility(bOn);
		}
		bSceneDark = bDark;
	}
	// a lamp: amber on the roof of the tow truck, or the one of the booth, which blinks with the bell
	const bool bTow = bNow && Q.Is(nr::EChance::TowTruck), bBooth = bNow && Q.Is(nr::EChance::BoothRings) && Q.Choice < 0;
	if ((bTow || bBooth) && !SceneLight) SceneLight = Bulb(FLinearColor(1.f, .55f, .16f), 0.f, 900.f);
	if (SceneLight)
	{
		SceneLight->SetVisibility(bTow || bBooth);
		if (bTow)
		{
			const float Turn = FMath::Pow(FMath::Max(0.f, FMath::Sin(Q.T * 4.4f)), 2.f);
			if (!Beacon && ScenePieces.IsValidIndex(ScTow) && ScenePieces[ScTow])
				for (int32 K = 0; K < ScenePieces[ScTow]->GetNumMaterials(); ++K)
					if (UMaterialInterface* const P = ScenePieces[ScTow]->GetMaterial(K); P && P->GetName().Contains(TEXT("TwnBeacon"))) Beacon = ScenePieces[ScTow]->CreateDynamicMaterialInstance(K, P);
			if (Beacon) Beacon->SetScalarParameterValue(TEXT("Glow"), .25f + 9.f * Turn);
			SceneLight->SetLightColor(FLinearColor(1.f, .50f, .12f)); SceneLight->SetWorldLocation(NRPlace::At(Q.At.X + Q.Face.X * 6.3f, Q.At.Y + Q.Face.Y * 6.3f, 2.55f)); SceneLight->SetIntensity(2.f + 95.f * Turn);
		}
		if (bBooth) { const float T = FMath::Fmod(Q.T, 5.f); SceneLight->SetLightColor(FLinearColor(1.f, .78f, .46f)); SceneLight->SetWorldLocation(NRPlace::At(8.9f, -2.95f, 2.08f)); SceneLight->SetIntensity(T < 2.f ? (FMath::Sin(Q.T * 40.f) > 0.f ? 6.f : 1.5f) : 2.f); }
	}
	if (!bNow) { for (UStaticMeshComponent* C : ScenePieces) if (C && C->IsVisible()) C->SetVisibility(false); return; }
	if (ScenePieces.IsEmpty()) ScenePieces.SetNum(ScCount);
	bool Seen[ScCount] = {};
	const auto Stand = [&](int32 K, const TCHAR* Name, const TCHAR* Folder, FVector At, FQuat Turn, FVector Size = FVector(1.)) {
		if (!ScenePieces[K]) ScenePieces[K] = Piece(Name, Folder);
		ScenePieces[K]->SetWorldTransform(FTransform(Turn, At, Size)); if (!ScenePieces[K]->IsVisible()) ScenePieces[K]->SetVisibility(true); Seen[K] = true; };
	const float X = Q.At.X, Y = Q.At.Y, Z = M.World.Ground(X, Y), Way = FMath::Atan2(Q.Face.Y, Q.Face.X);
	const FQuat Along = NRTownTo::Turned('Z', Way);
	const auto Ahead = [&](float D, float Aside = 0.f) { return NRPlace::At(X + Q.Face.X * D + Q.Face.Y * Aside, Y + Q.Face.Y * D - Q.Face.X * Aside, 0.f); };
	const auto Sedan = [&](float D, float Aside, float Turn) { // a black one: its wheels are pieces of their own
		const float Yaw = Way + Turn; Stand(ScFront, TEXT("SM_Sedan_Body"), TEXT("Models"), Ahead(D, Aside), NRTownTo::Turned('Z', Yaw));
		const FTransform Of(NRTownTo::Turned('Z', Yaw), Ahead(D, Aside));
		for (int32 K = 0; K < 4; ++K) Stand(ScWheel + K, TEXT("SM_Wheel_Sedan"), TEXT("Models"), Of.TransformPosition(FVector(K < 2 ? -162. : 162., K & 1 ? 80.5 : -80.5, 35.)), NRTownTo::Turned('Z', Yaw + (K & 1 ? 0.f : PI))); };
	switch (nr::EChance(Q.Who))
	{
	case nr::EChance::LostPurse: if (Q.Choice < 0) Stand(ScPurse, TEXT("SM_Ch_Purse"), TEXT("Town"), NRPlace::At(Q.Other.X, Q.Other.Y, M.World.Ground(Q.Other.X, Q.Other.Y) + .003f), NRTownTo::Turned('Z', .5f)); break;
	case nr::EChance::Stalled: { const float Shake = Q.Rolls() ? .006f * FMath::Sin(Q.T * 7.f) : 0.f; Stand(ScStalled, TEXT("SM_Ch_Stalled"), TEXT("Town"), Ahead(Q.Roll()) + FVector(0., 0., Shake * 100.), Along); break; }
	case nr::EChance::Crate:
		if (Q.Choice == 1) Stand(ScBurst, TEXT("SM_Ch_Burst"), TEXT("Town"), NRPlace::At(X, Y, Z), NRTownTo::Turned('Z', 2.7f));
		else if (Q.Choice < 0)
		{ // it falls off at the height of the bed, turns over once and comes to lie
			constexpr float Top = 1.05f, Down = .463f, Up = .36f; const float T = Q.T - 1.2f, U = FMath::Clamp((T - Down) / Up, 0.f, 1.f);
			const float H = T < 0.f ? Top : T < Down ? Top - 4.905f * T * T : .18f * 4.f * U * (1.f - U), Slide = FMath::Clamp(T / (Down + Up), 0.f, 1.f), Tip = T < 0.f ? 0.f : T < Down ? .55f * T / Down : .55f * (1.f - FMath::SmoothStep(0.f, 1.f, U));
			if (T > 0.f) Stand(ScCrate, TEXT("SM_Ch_Crate"), TEXT("Town"), NRPlace::At(X - .9f * (1.f - Slide), Y, Z + H + .24f * FMath::Sin(Tip)), NRTownTo::Turned('Z', .4f + .5f * Slide) * NRTownTo::Turned('X', Tip));
		}
		break;
	case nr::EChance::Bump:
		Stand(ScBack, TEXT("SM_Sedan_Maroon"), TEXT("Models"), Ahead(0.f), NRTownTo::Turned('Z', Way + .05f));
		Sedan(5.12f, .22f, -.07f); break;
	case nr::EChance::TowTruck: Stand(ScTow, TEXT("SM_Ch_Tow"), TEXT("Town"), Ahead(5.98f), Along); if (Q.bTry) Sedan(0.f, 0.f, 0.f); break;
	case nr::EChance::CoffeeForLaw: Stand(ScCap, TEXT("SM_P_CapDark"), TEXT("People"), NRPlace::At(37.7f + 2.62f, 1.93f, .05f + 1.004f - 1.723f), FQuat::Identity); break; // the crown is up; it was made where a head is
	default: break;
	}
	for (int32 K = 0; K < ScCount; ++K) if (ScenePieces[K] && !Seen[K] && ScenePieces[K]->IsVisible()) ScenePieces[K]->SetVisibility(false);
}
