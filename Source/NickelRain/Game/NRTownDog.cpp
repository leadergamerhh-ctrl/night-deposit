// The guard dog of Low Tide Salvage (phase 4, step 3). Models and joints: Art/dog.py. Places: dog_things() in Content/Python/nr_plan.py.
// He has no clips: fifteen parts are turned here. Each leg is two bones that reach for a foot on the ground, so he can go from any state to any other.
// Until the rules tell it, he lies, lifts his head when somebody comes near and stands up when one stands before him. Testers: nr.Dog 0 lies, 1 lifts his head, 2 stands, 3 barks, 4 eats, 5 sleeps; nr.Dog alone: back.
#include "Game/NRTownWork.h"
#include "Components/StaticMeshComponent.h"

static int32 TryDog = -1;
#if !UE_BUILD_SHIPPING
static FAutoConsoleCommand SetDog(TEXT("nr.Dog"), TEXT("the dog of the salvage yard: 0 lies, 1 lifts his head, 2 stands, 3 barks, 4 eats, 5 sleeps; without a number as he likes"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { TryDog = A.IsEmpty() ? -1 : FMath::Clamp(FCString::Atoi(*A[0]), 0, 5); }));
#endif

namespace NRDog
{
	enum EPart { Body, Neck, Head, Lids, Jaw, Tail, Tip, Arm0, Arm1, Fore0, Fore1, Paw0, Paw1, Thigh0, Thigh1, Shank0, Shank1, Foot0, Foot1, Sausage, Link0, Parts = Link0 + FNRTownWork::FDog::Links };
	const TCHAR* const Names[] = {TEXT("Body"), TEXT("Neck"), TEXT("Head"), TEXT("Lids"), TEXT("Jaw"), TEXT("Tail"), TEXT("Tip"), TEXT("Arm0"), TEXT("Arm1"), TEXT("Fore0"), TEXT("Fore1"), TEXT("Paw0"), TEXT("Paw1"), TEXT("Thigh0"), TEXT("Thigh1"), TEXT("Shank0"), TEXT("Shank1"), TEXT("Foot0"), TEXT("Foot1"), TEXT("Sausage")};
	// JOINTS in Art/dog.py: across, along (nose to -y), up; he stands
	const FVector JBody(0, .28, .47), JNeck(0, -.25, .53), JHead(0, -.385, .70), JJaw(0, -.43, .675), JTail(0, .35, .55), JTip(0, .46, .44), JArm(.080, -.20, .44), JFore(.088, -.135, .29), JPaw(.088, -.165, .065), JThigh(.072, .27, .45), JShank(.090, .18, .27), JFoot(.090, .335, .145);
	const FVector Ring(0, -.134, -.026); // of his collar, in the frame of the neck
	const nrw::V3 Hook{73.f, -37.27f, .46f}; const FVector2D Spot(71.5, -36.5); // the ring in the wall beside the side gate, and the sack he lies on: DogAt in Core/NRStores.h
	constexpr float Roam = 1.15f, Link = .25f;
	// height of the hip, then degrees: body, neck, head (as the world has it), jaw, tail, its tip; where front and hind feet stand, and how the hind foot lies
	constexpr float Poses[6][12] = {
		{.205f, 0, 25, 10, 0, -20, -25, -.43f, .062f, .30f, .05f, -82}, {.205f, 0, -8, -4, 0, -10, -25, -.43f, .062f, .30f, .05f, -82}, {.47f, 0, 0, 0, 0, 10, 0, -.165f, .065f, .335f, .145f, 0},
		{.455f, -5, -6, -14, 6, 45, 25, -.22f, .065f, .37f, .145f, 0}, {.465f, 7, 112, 52, 8, 0, 0, -.20f, .065f, .33f, .145f, 0}, {.20f, 0, 92, 4, 0, -30, -35, -.43f, .062f, .30f, .05f, -82}};

	/** Metres of the model to centimetres here: the y of Unreal runs the other way, and so do turns round x and z. */
	FVector At(const FVector& V) { return FVector(V.X, -V.Y, V.Z) * 100.; }
	FQuat Nod(double Rad) { return FQuat(FVector(1, 0, 0), -Rad); }
	FQuat Turn(double Rad) { return FQuat(FVector(0, 0, 1), -Rad); }
	double Angle(const FVector2D& From, const FVector2D& To) { return FMath::Atan2(To.Y, To.X) - FMath::Atan2(From.Y, From.X); }
	FVector2D Side(const FVector& V) { return FVector2D(V.Y, V.Z); }
}

bool ANRTown::FindDog(AActor& A)
{
	if (!A.ActorHasTag(TEXT("NRDog")) || !A.GetRootComponent()) return false;
	if (DogParts.IsEmpty()) DogParts.SetNum(NRDog::Parts);
	for (int32 K = 0; K < NRDog::Link0; ++K) if (A.ActorHasTag(NRDog::Names[K])) DogParts[K] = A.GetRootComponent();
	for (int32 K = 0; K < FNRTownWork::FDog::Links; ++K) if (A.ActorHasTag(FName(*FString::Printf(TEXT("Link%d"), K)))) DogParts[NRDog::Link0 + K] = A.GetRootComponent();
	return true;
}

void ANRTown::ShowDog(const nrg::Moment& M)
{
	using namespace NRDog;
	if (DogParts.IsEmpty() || DogParts.Contains(nullptr)) return;
	FNRTownWork::FDog& D = W->Dog;
	const FVector2D Him(M.View.Eye.X, M.View.Eye.Y); const double Far = (Him - Spot).Size();
	if (D.bPlaced && (Far > 45. || M.WorldDt <= 0.f)) return;
	const float Dt = FMath::Min(M.WorldDt, .05f);
	D.Time += Dt;
	int32 Now = TryDog >= 0 ? TryDog : Far < 3.4 ? 2 : Far < 8. ? 1 : 0;
	if (D.bPlaced && Now != 3 && Now != 4 && (Spot - D.At).Size() > .12) Now = 2; // first back to his blanket, then he lies down
	if (!D.bPlaced) { FMemory::Memcpy(D.Pose, Poses[Now], sizeof D.Pose); D.At = Spot; D.Face = 2.9f; }

	// where he wants to be: on his sack, or as near to the stranger as he likes, held by the chain
	const bool bUp = Now == 2 || Now == 3; const FVector2D ToHim = Him - D.At;
	const FVector2D Goal = Spot + (Now == 3 ? (Him - Spot).GetSafeNormal() * FMath::Clamp(Far - 1.3, 0., double(Roam)) : FVector2D::ZeroVector);
	const FVector2D Way = Goal - D.At; const double Left = Way.Size();
	const bool bStands = D.Pose[0] > .40f; const float Speed = Left > .04 && bStands ? FMath::Min(Now == 3 ? 2.4f : 1.f, float(Left) * 5.f) : 0.f;
	D.Gait = FMath::FInterpTo(D.Gait, FMath::Min(Speed, 1.f), Dt, 10.f);
	if (Speed > 0.f) { D.At += Way / Left * FMath::Min(Left, double(Speed * Dt)); D.Step += Speed * Dt / .5f * UE_TWO_PI; }
	const float Want = bUp && ToHim.Size() > .3 ? FMath::Atan2(ToHim.Y, ToHim.X) : D.Face;
	float Off = FMath::FindDeltaAngleRadians(D.Face, Want);
	if (FMath::Abs(Off) > (D.bTurns ? .06f : .6f) && bStands) { D.bTurns = true; const float By = FMath::Clamp(Off, -3.4f * Dt, 3.4f * Dt); D.Face += By; D.Step += FMath::Abs(By) * 5.f; D.Gait = FMath::Max(D.Gait, .7f); } else D.bTurns = false;

	// the pose glides over; getting up is quicker than lying down
	float P[12]; const float Rate = D.Pose[0] < Poses[Now][0] - .02f ? 7.f : 3.6f;
	for (int32 K = 0; K < 12; ++K) { D.Pose[K] = FMath::FInterpTo(D.Pose[K], Poses[Now][K], Dt, Rate); P[K] = D.Pose[K]; }
	const float T = D.Time, Breath = FMath::Sin(T * (Now == 5 ? 1.5f : Now == 3 ? 7.f : 2.4f));
	P[0] += .003f * Breath; P[1] += .5f * Breath;
	float Lunge = 0.f;
	if (Now == 3) { const float C = FMath::Fmod(T, 2.1f); for (const float S : {.0f, .40f, .78f}) if (C >= S && C < S + .24f) { const float E = FMath::Sin((C - S) / .24f * UE_PI); P[4] += 27.f * E; P[3] -= 9.f * E; P[1] -= 3.5f * E; P[0] -= .012f * E; Lunge = .055f * E; } }
	if (Now == 4) { P[4] += 9.f * FMath::Max(0.f, FMath::Sin(T * 9.f)); P[3] += 4.f * FMath::Sin(T * 4.5f); P[2] += 2.5f * FMath::Sin(T * 2.1f); P[5] += 14.f * FMath::Sin(T * 8.f); }
	if (Now == 1 || Now == 2) P[6] += 5.f * FMath::Sin(T * 1.7f);

	// his head follows the stranger
	const float Look = Now >= 1 && Now <= 3 ? FMath::Clamp(FMath::FindDeltaAngleRadians(D.Face, float(FMath::Atan2(ToHim.Y, ToHim.X))), -1.25f, 1.25f) : 0.f;
	D.Look = FMath::FInterpTo(D.Look, Look, Dt, 6.f);

	const FVector2D Nose(FMath::Cos(D.Face), FMath::Sin(D.Face)); const FVector2D Foot = D.At + Nose * Lunge;
	const FQuat Base = Turn(D.Face + UE_HALF_PI); const FVector Root(NRPlace::At(Foot.X, Foot.Y, .0f));
	const auto Put = [&](int32 K, const FVector& Where, const FQuat& Q) { DogParts[K]->SetWorldLocationAndRotation(Root + Base.RotateVector(At(Where)), Base * Q); };
	const auto Go = [](const FVector& From, const FQuat& Q, const FVector& By) { const FVector R = Q.RotateVector(At(By)); return From + FVector(R.X, -R.Y, R.Z) / 100.; };
	const double Pitch = FMath::DegreesToRadians(P[1]); const FQuat QB = Nod(Pitch); const FVector B(0, JBody.Y, P[0]);
	Put(Body, B, QB);
	const FQuat QN = Turn(D.Look * .5) * Nod(Pitch + FMath::DegreesToRadians(P[2])); const FVector N = Go(B, QB, JNeck - JBody); Put(Neck, N, QN);
	const FQuat QH = Turn(D.Look) * Nod(FMath::DegreesToRadians(P[3])); const FVector H = Go(N, QN, JHead - JNeck); Put(Head, H, QH); Put(Lids, H, QH);
	Put(Jaw, Go(H, QH, JJaw - JHead), QH * Nod(FMath::DegreesToRadians(P[4])));
	const FQuat QT = QB * Nod(FMath::DegreesToRadians(P[5])); const FVector S = Go(B, QB, JTail - JBody); Put(Tail, S, QT); Put(Tip, Go(S, QT, JTip - JTail), QT * Nod(FMath::DegreesToRadians(P[6])));
	for (int32 L = 0; L < 2; ++L)
		for (int32 R = 0; R < 2; ++R)
		{
			const bool bHind = L == 1; const double Sg = R ? 1. : -1.; const FVector &J1 = bHind ? JThigh : JArm, &J2 = bHind ? JShank : JFore, &J3 = bHind ? JFoot : JPaw;
			const float Ph = D.Step + (bHind != (R == 1) ? 0.f : UE_PI); // across: left front with right hind
			FVector2D F(P[bHind ? 9 : 7] - .11f * D.Gait * FMath::Cos(Ph), P[bHind ? 10 : 8] + .055f * D.Gait * FMath::Max(0.f, FMath::Sin(Ph)));
			const FVector2D Hip = Side(Go(B, QB, J1 - JBody)), V1 = Side(J2 - J1), V2 = Side(J3 - J2); const double A = V1.Size(), C = V2.Size();
			const FVector2D To = F - Hip; const double Len = FMath::Clamp(To.Size(), FMath::Abs(A - C) + .002, A + C - .002);
			F = Hip + To.GetSafeNormal() * Len; // no leg gets longer
			const double Up = FMath::Atan2(To.Y, To.X) + (bHind ? -1. : 1.) * FMath::Acos(FMath::Clamp((A * A + Len * Len - C * C) / (2. * A * Len), -1., 1.)); const FVector2D Knee = Hip + FVector2D(FMath::Cos(Up), FMath::Sin(Up)) * A;
			Put((bHind ? Thigh0 : Arm0) + R, FVector(Sg * J1.X, Hip.X, Hip.Y), Nod(Angle(V1, Knee - Hip))); Put((bHind ? Shank0 : Fore0) + R, FVector(Sg * J2.X, Knee.X, Knee.Y), Nod(Angle(V2, F - Knee)));
			Put((bHind ? Foot0 : Paw0) + R, FVector(Sg * J3.X, F.X, F.Y), Nod(FMath::DegreesToRadians(bHind ? P[11] : 0.) + .5 * D.Gait * FMath::Max(0., FMath::Sin(double(Ph)))));
		}
	const bool bShut = Now == 5 ? D.Pose[0] < .24f : FMath::Fmod(T, 3.7f) < .12f, bFood = Now == 4;
	if (!D.bPlaced || bShut != D.bShut) DogParts[Lids]->SetVisibility(bShut, true);
	if (!D.bPlaced || bFood != D.bFood) DogParts[Sausage]->SetVisibility(bFood, true);
	D.bShut = bShut; D.bFood = bFood;
	Put(Sausage, FVector(.0, -.50, .022), Turn(1.2));

	// The slack lies on the side away from the trash can.
	// the chain: a rope of sixteen pieces between the wall and his collar. It lies on the ground, and where he goes it follows
	const FVector Neckring = Root + Base.RotateVector(At(Go(N, QN, Ring))), Wall = NRPlace::At(Hook.X, Hook.Y, Hook.Z);
	constexpr int32 Num = FNRTownWork::FDog::Links; FVector* const C = D.Chain;
	if (!D.bPlaced) for (int32 K = 0; K <= Num; ++K) { const double U = double(K) / Num; C[K] = FMath::Lerp(Wall, Neckring, U) + FVector(0., 45. * FMath::Abs(FMath::Sin(U * 9.)), 0.); C[K].Z = 1.5; D.Was[K] = C[K]; }
	for (int32 K = 1; K < Num; ++K) { const bool bLies = C[K].Z < 2.; const FVector V = (C[K] - D.Was[K]) * (bLies ? .55 : .97); D.Was[K] = C[K]; C[K] += V; C[K].Z -= 981. * Dt * Dt; }
	for (int32 Round = 0; Round < 14; ++Round)
	{
		C[0] = Wall; C[Num] = Neckring;
		for (int32 K = 0; K < Num; ++K) { const FVector V = C[K + 1] - C[K]; const double L = V.Size(); if (L < 1e-3) continue; const FVector By = V * ((L - Link * 100.) / L * .5); if (K > 0) C[K] += K == Num - 1 ? By * 2. : By; if (K < Num - 1) C[K + 1] -= K == 0 ? By * 2. : By; }
		for (int32 K = 1; K < Num; ++K) C[K].Z = FMath::Max(C[K].Z, 1.4);
	}
	for (int32 K = 0; K < Num; ++K) DogParts[Link0 + K]->SetWorldLocationAndRotation((C[K] + C[K + 1]) * .5, FRotationMatrix::MakeFromX(C[K + 1] - C[K]).ToQuat());
	D.bPlaced = true;
}
