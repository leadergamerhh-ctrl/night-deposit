// What one sees of a street that is still hot (phase 4, step 3, point 11): notices on its lamp posts, a squad car at the curb without lights, the shutters of the small places. Models: Art/hotstreet.py. The officers: NRPeopleCity.h. Data: NRTownCity.h.
// Nothing here stands in the map: the pieces are made when the first street gets hot, and moved to the hot street nearest to him.
#include "Game/NRTownCity.h"
#include "Game/NRTown.h"
#include "Game/NRGameFlow.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"

#if !UE_BUILD_SHIPPING
static int32 CityNumber(const TArray<FString>& A, int32 K, int32 Without, int32 Most) { return A.IsValidIndex(K) ? FMath::Clamp(FCString::Atoi(*A[K]), 0, Most) : Without; }
using FCityTry = FConsoleCommandWithArgsDelegate;
static FAutoConsoleCommand SetDoubt(TEXT("nr.Doubt"), TEXT("0 to 3 [1: an officer]: somebody before him looks away, turns the head, turns the body, comes; without a number nobody"), FCityTry::CreateLambda([](const TArray<FString>& A) { const int32 Who = CityNumber(A, 1, 0, 1); if (Who != nrt::TryDoubtWho) nrt::TryDoubt = -1; nrt::TryDoubtWho = Who; nrt::TryDoubt = CityNumber(A, 0, -1, 3); ++nrt::DoubtAsked; }));
static FAutoConsoleCommand SetHeat(TEXT("nr.Heat"), TEXT("street 0 to 16, heat 0 to 100: how hot it is; without numbers all are calm"), FCityTry::CreateLambda([](const TArray<FString>& A) { if (A.Num() < 2) { nrt::Hot = nr::HotStreets(); nrt::bHot = false; return; } nrt::bHot = true; nrt::Hot.Heat[CityNumber(A, 0, nr::HotelStreet, nr::StreetCount - 1)] = float(CityNumber(A, 1, 0, 100)); nrt::Hot.Paper(); }));
static FAutoConsoleCommand SetBuyer(TEXT("nr.Buyer"), TEXT("0 Mrs. Pell, 1 Captain Rourke, 2 Otto [0 waits, 1 looks at the piece, 2 nods, 3 shakes the head, 4 counts]; he stands before them; without a number by the clock"), FCityTry::CreateLambda([](const TArray<FString>& A) { const int32 Was = nrt::TryBuyer; nrt::TryBuyer = CityNumber(A, 0, -1, 2); nrt::TryBuyerDoes = CityNumber(A, 1, -1, 4); if (nrt::TryBuyer >= 0 && nrt::TryBuyer != Was) { const nr::Pt P = nr::Buyers[nrt::TryBuyer].At; IConsoleManager::Get().ProcessUserConsoleInput(*FString::Printf(TEXT("nr.At %f %f"), P.X, P.Y), *GLog, nullptr); } }));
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
