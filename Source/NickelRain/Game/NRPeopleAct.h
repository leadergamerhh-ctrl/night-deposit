// People in Unreal, the part without Unreal in it: one person, picture after picture. Takes what the rules say of him (nrg::Person) and gives every bone, his gun and what he holds.
// Four things are laid over one another: the body (legs, hips, back), the arms, the gun, and what happens to him (kick, flinch, look, talk). A change of pose starts from wherever he is, never from a fixed pose.
#pragma once
#include "Game/NRPeopleMove.h"
#include "Game/NRPeopleRooms.h"

namespace nrp {

enum class EHeld : uint8_t { None, Torch, Umbrella, Suitcase, Bag, Phone, Club, Cutters, Spanner, Grenade, Paper, Lantern, Tray, Toolbag, Glass, Brooch, Silver, Fur, Notes, Pipe, Handbag, Envelope, Extra, Bundle, Count };
struct Held { EHeld What = EHeld::None; Spot At; };

// ---- what lies in a fist. A held thing has its grip at 0, z runs to the thumb, -y the way the fingers point
inline Spot FistRest(int S) { const Skeleton& R = Rest(); const V X = S ? Other(R.Fingers) : R.Fingers, Z = S ? Other(R.Thumbs) : R.Thumbs, K = S ? Other(R.Knuckles) : R.Knuckles, Y = X * -1.f; return {X * .088f - K * .030f, Axes(Cross(Y, Z), Y, Z)}; } // from the wrist at rest
inline Spot InFist(const Body& B, int S) { static const Spot L = FistRest(0), R = FistRest(1); const int H = HandL + S * Side; return B.Of(H) * (S ? R : L); }
inline Q Upright(V Up, V Fingers) { const V Z = Unit(Up), Y = Unit(Fingers - Z * Dot(Fingers, Z)) * -1.f; return Axes(Cross(Y, Z), Y, Z); }
inline Grip GripOn(int S, const Spot& Item, V Elbow, float K = 1.f) { static const Spot L = FistRest(0), R = FistRest(1); const Spot& F = S ? R : L; Grip G; G.K = K; G.Turn = Item.Turn * F.Turn.Back(); G.At = Item.At - G.Turn * F.At; G.Elbow = Elbow; return G; }
inline Grip HandAt(int S, V At, V Fingers, V Knuckles, V Elbow, float K = 1.f) { Grip G; G.K = K; G.At = At; G.Turn = HandTo(S, Fingers, Knuckles); G.Elbow = Elbow; return G; }

struct Spring { float K = 180.f, D = 18.f, X = 0.f, S = 0.f; void Go(float Dt) { const int N = std::max(1, int(std::ceil(Dt / .012f))); const float H = Dt / float(N); for (int I = 0; I < N; ++I) { S += (-X * K - S * D) * H; X += S * H; } } };

inline float ReachOf() { static const float L = Len(Rest().At[LowerArmL] - Rest().At[UpperArmL]) + Len(Rest().At[HandL] - Rest().At[LowerArmL]); return L; }
inline V Eyes(const Body& B) { return B.On(Head, {0.f, -.088f, 1.683f}); }

class Mover {
public:
	// ---- read these after Step. Everything but Face and X, Y, Z is in his own frame, in metres of a man; Scale makes a woman of it
	float X = 0.f, Y = 0.f, Z = 0.f, Face = 0.f, Scale = 1.f; // Face: turn of the figure, which looks to -y at 0
	Body B;
	bool bGun = false; Spot Gun; int GunKind = -1;
	Held Holds[3]; int HoldCount = 0;
	bool bHatOff = false;          // his hat has left his head: B says where it is
	bool bTorchLit = false;
	int Rounds = 3;                // how carefully his coat is worked out: 3 near, 1 further off, 0 far
	// ---- what the tests look at
	bool Planted[2] = {true, true}; Foot Feet[2];

	V World(V P) const { const V Q_ = Rz(Face) * (P * Scale); return {X + Q_.X, Y + Q_.Y, Z + Q_.Z}; }
	V Muzzle() const { const GunShape& G = ShapeOf(GunKind); return World(Gun * (G.Muzzle * (1.f / Scale))); }
	V Middle() const { return World(B.On(Head, {0.f, -.01f, 1.69f})); }
	void Reset() { const float S = Scale; *this = Mover(); Scale = S; }

	// ---- what happens to him
	void Shot() { Kick.S = std::min(Kick.S + (GunKind == 1 ? 26.f : GunKind == 3 ? 22.f : GunKind == 2 ? 9.f : 17.f), 30.f); TellFor = 0.f; }
	void Tell() { TellFor = .38f; }
	void Hit(float DirX, float DirY, float K) { const V L = Rz(-Face) * V{DirX, DirY, 0.f}; const float N = std::hypot(L.X, L.Y); if (N < 1e-4f) return; PushX = L.X / N; PushY = L.Y / N; Fx.S += PushX * K * 7.f; Fy.S += PushY * K * 7.f; Fx.S = Clamp(Fx.S, -9.f, 9.f); Fy.S = Clamp(Fy.S, -9.f, 9.f); } // Dir: the way the shot flies, in the frame of the rules

	// Tick is nrg::Person as it is in this picture. EyeX, EyeY: the player, whom people near him look at. bHat: his hat can fall off
	static constexpr int Himself = 990, PutsMaskOn = 128, ShowsDoor = 256, Doubts = 512 /* times 1 to 3: he looks at him, turns to him, goes at him */, AtBelt = 2048, Deals = 4096 /* one of the three buyers, times 1 to 5: waits, looks at the piece, nods, shakes the head, counts notes. Person::Look says which of them */, Plays = 32768 /* one of the small scenes of chance, times 1 to 7: waves, holds on to a post, quarrels, waits in a doorway, hands over an envelope, sells papers, pushes a car. nrt::Scene */; static inline float PostX = 0.f, PostY = 0.f; /* what the sailor holds on to */ static constexpr float OutX = 3.1f, OutY = 6.75f; /* the way out of the back room */ // the player as a person, seen only in cinematic sequences and in the opening; and the flag while he lifts the mask to his face
	float MaskK = 1.f;                                    // 0 the mask is still in his hands before the chest, 1 on his face
	V MaskFrom() const { return V{0.f, -.17f - .06f * MaskK, -.40f} * (1.f - MaskK); } // how far it is from its place
	void Step(const nrg::Person& P, float Dt, float EyeX, float EyeY, bool bHat = true) {
		MaskK = P.Flags & PutsMaskOn ? Smooth(.40f, 1.05f, P.PoseTime) : 1.f;
		const bool bFirst = !bSet; if (bFirst) { Face = P.Yaw + Pi; X = P.X; Y = P.Y; Z = P.Z; Seed = unsigned(P.Key() * 7 + int(P.Kind) * 3); Clock = float(Seed % 97) * .37f; bShe = P.Kind == nr::EKind::Woman || P.Kind == nr::EKind::Dot; }
		if (Dt <= 0.f && !bFirst) return; Clock += Dt;
		const EMain Want = MainOf(P); const float Dx = P.X - X, Dy = P.Y - Y; float Gone = std::hypot(Dx, Dy); const bool bJump = bFirst || Gone > std::max(1.5f, 9.f * Dt); if (bJump) { Gone = 0.f; Vx = Vy = 0.f; Z = P.Z; bPlaced = false; Tails.Reset(); }
		X = P.X; Y = P.Y; Z += (P.Z - Z) * (std::fabs(P.Z - Z) > .8f ? 1.f : Ease(14.f, Dt)); const float Lag = Round(P.Yaw + Pi - Face), Turn = bJump ? Lag : Lag * Ease(Want == EMain::Fallen ? 0.f : 13.f, Dt); Face = Round(Face + Turn);
		if (!bJump && Dt > 0.f) { const float K = Ease(16.f, Dt); Vx += (Dx / Dt - Vx) * K; Vy += (Dy / Dt - Vy) * K; } const float Fast = std::hypot(Vx, Vy);
		if (Want != Main || bFirst) Change(P, Want, bFirst);
		Clip += Dt * ClipRate; Mixed = std::min(1.f, Mixed + Dt / std::max(.01f, MixFor));
		Weigh(P, Dt, Fast, bFirst);
		Pose C; Foot T[2]; bool bFixed = true; Base(P, C, T, bFixed, Gone, Fast);
		if (Mixed < 1.f) C = Mix(FromC, C, Smooth(0.f, 1.f, Mixed)); Over(P, C, Dt, EyeX, EyeY); LastC = C;
		Place(T, bFixed, Dt, C); if (Main == EMain::Up) { const float Low = std::min(0.f, std::min(Feet[0].At.Z, Feet[1].At.Z) - Sole); C.Z += Low; }
		if (Main == EMain::Up) { // a leg is only so long: the hips give way before a foot that stands is dragged along
			const V* H = Rest().At; const Q Pe = Rz(C.Yaw * Deg) * Rx(C.Pitch * Deg) * Ry(C.Roll * Deg); const float L = (Len(H[CalfL] - H[ThighL]) + Len(H[FootL] - H[CalfL])) * .998f; float Need = 0.f; for (int S = 0; S < 2; ++S) if (Planted[S]) { const V W = H[Pelvis] + V{C.X, C.Y, C.Z} + Pe * (H[ThighL + S * LegSide] - H[Pelvis]) - Feet[S].At; const float Flat2 = W.X * W.X + W.Y * W.Y; Need = std::max(Need, W.Z - std::sqrt(std::max(.09f, L * L - Flat2))); }
			Need = std::min(Need, .11f); Dip = Need > Dip ? Need : Dip + (Need - Dip) * Ease(9.f, Dt); C.Z -= Dip; } else Dip = 0.f;
		Stand(B, C, Feet); HandsOn(P, C, Dt); for (int S = 0; S < 2; ++S) nrp::Hand(B, S, C.A[S]);
		const float Ahead = Rounds ? -(Rz(-Face) * V{Vx, Vy, 0.f}).Y : 0.f; const int N = Rounds ? std::clamp(int(Dt * 60.f + .5f), 1, 3) : 1; for (int I = 0; I < N; ++I) Tails.Hang(B, Clamp(Ahead, -1.5f, 4.f), bShe ? .062f : .032f, Main == EMain::Fallen && Rounds ? std::max(Rounds, 2) : Rounds);
		bHatOff = false; if (Main == EMain::Fallen && bHat && !bAheadFall && Clip > 5.f) { const Spot H = HatFlies(Clip, bShe); B.P[Hat] = H.At; B.D[Hat] = H.Turn; bHatOff = true; }
		bSet = true;
	}

	// He sits in a car: where his eye has to be is known, the rest hangs from it. EyeAt and Turned in the frame of the rules, Turned.Z the yaw of the car
	void Seat(int Id, nr::EKind Kind, V EyeAt, float CarYaw, float Steer, bool bDrives, bool bDucks, float Dt) {
		if (!bSet) { Seed = unsigned(Id * 7 + int(Kind) * 3); Clock = float(Seed % 97) * .37f; bShe = Kind == nr::EKind::Woman || Kind == nr::EKind::Dot; } bSet = true; Main = EMain::Drive; Mixed = 1.f; Clock += Dt; Wheel += (Clamp(Steer, -1.f, 1.f) - Wheel) * Ease(14.f, Dt); Duck += ((bDucks ? 1.f : 0.f) - Duck) * Ease(6.f, Dt); Face = Round(CarYaw + Pi);
		Pose C; Seated(bDrives ? Wheel : 0.f, Clock, C, Feet); C.ChestPitch += 52.f * Duck; C.HeadPitch += 46.f * Duck; if (!bDrives) C.HeadYaw = 22.f * Swing(Clock / 7.1f) * Smooth(-.2f, .6f, Swing(Clock / 11.f)); Stand(B, C, Feet); const float Floor = Eyes(B).Z - Drop(Duck) / Scale + Sole; for (Foot& F : Feet) if (F.At.Z < Floor) { F.At.Y -= (Floor - F.At.Z) * .5f; F.At.Z = Floor; } Stand(B, C, Feet); const V E0 = Eyes(B); bGun = false; HoldCount = 0;
		if (bDrives) for (int S = 0; S < 2; ++S) { const float A = (S ? -1.f : 1.f) * 62.f * Deg + Wheel * 1.25f, R = .196f; const V Hub = E0 * (1.f - Duck) + V{E0.X, E0.Y - .02f, E0.Z} * Duck + V{0.f, -.435f, -.275f} * (1.f / Scale), Up{0.f, -.571f, .821f}, Axis{0.f, .821f, .571f}, Rim = V{std::sin(A), 0.f, 0.f} + Up * std::cos(A), On = Hub + Rim * (R / Scale), Along = Cross(Axis, Rim) * (S ? 1.f : -1.f); Hold(B, S, GripOn(S, {On, Upright(Along, V{0.f, -1.f, .1f})}, {S ? -.75f : .75f, .25f, -.8f})); C.A[S].Curl = 74.f; C.A[S].Thumb = 40.f; }
		else for (int S = 0; S < 2; ++S) { Hold(B, S, HandAt(S, B.P[ThighL + S * LegSide] + V{S ? .02f : -.02f, -.24f, .13f}, {S ? .35f : -.35f, -1.f, -.12f}, {0.f, -.1f, 1.f}, {S ? -.8f : .8f, .4f, -.5f})); C.A[S].Curl = 24.f; }
		for (int S = 0; S < 2; ++S) nrp::Hand(B, S, C.A[S]); for (int K = 0; K < 8; ++K) { const Q L = Slerp(B.D[ThighL], B.D[ThighR], K == 0 || K == 4 ? .5f : K < 4 ? .12f : .88f); B.D[CoatA + 2 * K] = L; B.D[CoatA + 2 * K + 1] = K == 0 || K == 1 || K == 7 ? L * Rx(-.35f) : L; } Follow(B, CoatA, Bones - 1); // the coat lies along the thighs, he sits on the back of it
		const V At = Rz(Face) * (E0 * Scale); X = EyeAt.X - At.X; Y = EyeAt.Y - At.Y; Z = EyeAt.Z - At.Z;
	}

	// He sits at the counter or at the table of the cafe, or reads the paper in an armchair. Fright: 0 to 1, hands up
	void Sits(const nrg::Person& P, const SitAt& At, float Dt) {
		const bool bStool = At.How == ESit::Stool, bChair = At.How == ESit::Armchair, bTalks = At.bTalks; const float Top = At.Top, Board = At.Board, Fright = At.Fright; const V Cup{At.CupX / Scale, At.CupY / Scale, 0.f};
		if (!bSet) { Seed = unsigned(P.Id * 7 + int(P.Kind) * 3); Clock = float(Seed % 97) * .37f; bShe = P.Kind == nr::EKind::Woman || P.Kind == nr::EKind::Dot; } bSet = true; Main = EMain::Drive; Mixed = 1.f; Clock += Dt; Face = Round(P.Yaw + Pi); X = P.X; Y = P.Y; Z = P.Z; bGun = false; HoldCount = 0; Duck += (Fright - Duck) * Ease(7.f, Dt); const float S_ = 1.f / Scale, U = Duck;
		const float Br = Wave(Clock / 3.9f), Look_ = Swing(Clock / 9.3f) * Smooth(-.1f, .6f, Swing(Clock / 14.f)), Nod = bTalks ? std::max(0.f, Swing(Clock * .9f)) * Smooth(.1f, .5f, Swing(Clock / 6.1f)) : 0.f, Tell_ = bTalks ? Smooth(.05f, .45f, Swing(Clock / 7.7f + (bShe ? .5f : 0.f))) * (1.f - U) : 0.f;
		Pose C; C.Z = (Top + .105f) * S_ - Rest().At[ThighL].Z; C.Pitch = bStool ? 7.f : 2.f; C.ChestPitch = (bStool ? 17.f : 12.f) * (1.f - U) + .8f * Br - 3.f * Tell_; C.HeadPitch = (bTalks ? 1.f : 9.f) * (1.f - U) + 7.f * Nod; C.HeadYaw = (bTalks ? 7.f : 26.f) * Look_; C.ChestYaw = (bTalks ? 2.f : 5.f) * Look_;
		if (bChair) { C.Pitch = -13.f; C.ChestPitch = -9.f + .8f * Br; C.HeadPitch = 11.f * (1.f - U) + 2.f * Br; C.HeadYaw = 7.f * Swing(Clock / 3.3f) * (1.f - U); C.ChestYaw = 0.f; }
		const int Trades = DealOf(P); if (Trades) { C.ChestPitch = 4.f * (1.f - U) + .8f * Br; C.HeadPitch = 3.f; LookY += (Clamp(P.Aim, -88.f, 88.f) * (Trades == 2 || Trades == 5 ? .45f : 1.f) - LookY) * Ease(4.f, Dt); C.HeadYaw = LookY * .62f + 2.f * Look_; C.ChestYaw = LookY * .34f; DealHead(P, C, Dt); }
		for (int S = 0; S < 2; ++S) { const float G = S ? -1.f : 1.f; Foot F = Flat(S, bStool ? .02f : .03f, bStool ? -.31f + .03f * G : bChair ? -.50f - .07f * G : -.36f - .05f * G, G * .12f); if (bStool) F.At.Z += .235f * S_; F.Free = 1.f; F.Knee = {G * .26f, -1.f, bStool ? .45f : 1.f}; Feet[S] = F; C.A[S].Curl = 30.f; C.A[S].Thumb = 16.f; } Stand(B, C, Feet);
		const float H = Board * S_ + .035f; const V ShL = B.P[UpperArmL], ShR = B.P[UpperArmR];
		const Grip Up0 = HandAt(0, ShL + V{.15f, -.16f, .30f}, {-.10f, -.06f, 1.f}, {.12f, 1.f, .1f}, {1.f, .15f, -.55f}), Up1 = HandAt(1, ShR + V{-.15f, -.16f, .30f}, {.10f, -.06f, 1.f}, {-.12f, 1.f, .1f}, {-1.f, .15f, -.55f});
		Grip L = HandAt(0, {.15f, -.50f * S_, H}, {-.62f, -1.f, -.05f}, {0.f, 0.f, 1.f}, {.7f, .55f, -.35f}), R = HandAt(1, {Cup.X - .075f, Cup.Y + .085f, H + .045f}, {.22f, -1.f, -.06f}, {-1.f, -.1f, .25f}, {-.65f, .6f, -.45f});
		const V Talk{.20f + .05f * Swing(Clock * .83f), -.42f - .03f * Swing(Clock * 1.1f), H + .19f + .05f * Swing(Clock * 1.37f)}; L.At = Mix(L.At, Talk, Tell_); L.Turn = Slerp(L.Turn, HandTo(0, {-.35f, -.8f, .55f}, {.75f, -.1f, .6f}), Tell_); C.A[1].Curl = 50.f; C.A[1].Thumb = 30.f; C.A[0].Curl = 30.f - 12.f * Tell_;
		if (bChair) { // both hands at the edges of the paper; now and then he turns a page: the right hand goes over to the left
			const float T = std::fmod(Clock, 17.f), Pg = Smooth(0.f, .5f, T) - Smooth(.8f, 1.5f, T); const V Mid = Mix(ShL, ShR, .5f) + V{0.f, -.40f, -.10f + .006f * Br}; const Q Tilt = Rx(-.38f); if (U < .25f) { Holds[0].What = EHeld::Paper; Holds[0].At = {Mid, Tilt}; HoldCount = 1; }
			for (int S = 0; S < 2; ++S) { const float G = S ? -1.f : 1.f; (S ? R : L) = HandAt(S, Mid + Tilt * V{G * .300f - (S ? -.40f * Pg : 0.f), .055f + (S ? .05f * Pg : 0.f), -.13f}, {-G * .45f, -.55f, .62f}, {G * .80f, -.20f, .40f}, {G * .75f, .35f, -.75f}); C.A[S].Curl = 46.f; C.A[S].Thumb = 20.f; } }
		if (Trades && U < .3f) { const auto Give = [&](EHeld W, const Spot& At_) { if (HoldCount < 3) Holds[HoldCount++] = {W, At_}; }; const V Lap = (B.P[CalfL] + B.P[CalfR] + B.P[ThighL] + B.P[ThighR]) * .25f + V{0.f, -.045f, .085f}; Give(EHeld::Handbag, {Lap, Rz(.12f)}); Grip G[2];
			if (Trades == 1) { for (int S = 0; S < 2; ++S) { const float K = S ? -1.f : 1.f; G[S] = HandAt(S, Lap + V{K * .085f, .030f - .010f * K, .205f + .012f * K}, {-K * .80f, -.55f, -.15f}, {K * .1f, -.25f, .95f}, {K * .7f, .55f, -.35f}); C.A[S].Curl = 34.f; C.A[S].Thumb = 14.f; } } else { nrg::Person Q_ = P; Q_.Look = 0; DealHands(Q_, C, G, Give); } if (G[0].K > 0.f) L = G[0]; if (G[1].K > 0.f) R = G[1]; }
		L.At = Mix(L.At, Up0.At, U); L.Turn = Slerp(L.Turn, Up0.Turn, U); L.Elbow = Mix(L.Elbow, Up0.Elbow, U); R.At = Mix(R.At, Up1.At, U); R.Turn = Slerp(R.Turn, Up1.Turn, U); R.Elbow = Mix(R.Elbow, Up1.Elbow, U); for (int S = 0; S < 2; ++S) { C.A[S].Curl += (8.f - C.A[S].Curl) * U; C.A[S].Thumb *= 1.f - U; } Hold(B, 0, L); Hold(B, 1, R);
		for (int S = 0; S < 2; ++S) nrp::Hand(B, S, C.A[S]); for (int K = 0; K < 8; ++K) { const Q T = Slerp(B.D[ThighL], B.D[ThighR], K == 0 || K == 4 ? .5f : K < 4 ? .12f : .88f); const bool bFront = K == 0 || K == 1 || K == 7; const float A_ = float(K) * Pi * .25f; B.D[CoatA + 2 * K] = bFront ? T * Rx(bStool ? .09f : .04f) : !bStool ? T : Slerp(T, B.D[Pelvis], K == 4 ? 1.f : K == 3 || K == 5 ? .92f : .22f) * Rx(-.46f * std::max(0.f, -std::cos(A_))) * Ry(-.46f * std::sin(A_)) /* outwards, round the seat */; B.D[CoatA + 2 * K + 1] = bFront ? T * Rx(-.35f) : B.D[CoatA + 2 * K]; } Follow(B, CoatA, Bones - 1); // the coat lies along the thighs; on a stool it hangs down behind
	}

private:
	static float Drop(float Ducked) { return .985f - .45f * Ducked; } // from the eyes of somebody in a car down to its floor
	enum class EMain : uint8_t { Up, Struck, Punch, Knees, Tied, Kneel, Wounded, Fallen, Cower, Drive }; // bodies that do not share their legs. Up: everything on two feet
	enum class ECarry : uint8_t { Free, Gun, HandsUp, Phone, Use, Throw, Behind, Neck, Help, Wound, Shield, Rest, Mask, Point, Deal, Belt, Play }; // what the arms are for
	EMain Main = EMain::Up; ECarry Arms_ = ECarry::Free;
	Pose FromC, LastC; Grip FromG[2], LastG[2]; Spot FromGun, LastGun; Coat Tails;
	struct Off { V At; float Yaw = 0.f, Pitch = 0.f, Toe = 0.f, Free = 0.f; V Knee; } Away[2], Began[2]; float LockX[2] = {}, LockY[2] = {}, LockYaw[2] = {}, StepT[2] = {-1.f, -1.f}, StepFor[2] = {.3f, .3f}; bool Was[2] = {}, bPlaced = false;
	Spring Kick{240.f, 21.f}, Fx{130.f, 15.f}, Fy{130.f, 15.f};
	float Phase = 0.f, WalkK = 0.f, RunK = 0.f, LowK = 0.f, AimK = 0.f, LoadK = 0.f, DrawK = 0.f, WaryK = 0.f, BagK = 0.f, Vx = 0.f, Vy = 0.f, LegYaw = 0.f, Clip = 0.f, Mixed = 1.f, MixFor = .25f, ArmMix = 1.f, ArmFor = .25f, Clock = 0.f, TellFor = 0.f, PushX = 0.f, PushY = 0.f, LookY = 0.f, TalkK = 0.f, TalkT = 0.f, AimYaw = 0.f, AimUp = 0.f, Wheel = 0.f, Duck = 0.f, Dip = 0.f, WalkLen = 1.f, Still = 0.f;
	unsigned Seed = 0; bool bSet = false, bShe = false, bBack = false, bAheadFall = false, bGait = false; Gait G_ = WalkOf[0]; V Aimed{0.f, -1.f, 0.f};

	static EMain MainOf(const nrg::Person& P) {
		using enum nr::EPose; switch (P.Pose) { case Hurt: return EMain::Struck; case nr::EPose::Punch: return EMain::Punch; case nr::EPose::Knees: return EMain::Knees; case nr::EPose::Tied: return EMain::Tied; case Revive: return EMain::Kneel;
			case Downed: return P.Crew() ? EMain::Wounded : EMain::Fallen; case Dead: return EMain::Fallen; case nr::EPose::Cower: return EMain::Cower; case nr::EPose::Drive: return EMain::Drive; default: return EMain::Up; }
	}
	static ECarry CarryOf(const nrg::Person& P) {
		if (P.Flags & PutsMaskOn) return ECarry::Mask;
		if (DealOf(P) && P.Pose == nr::EPose::Stand) return ECarry::Deal;
		if (PlayOf(P) && (P.Pose == nr::EPose::Stand || P.Pose == nr::EPose::Walk)) return ECarry::Play;
		if (P.Flags & AtBelt && P.Gun < 0 && (P.Pose == nr::EPose::Stand || P.Pose == nr::EPose::Walk)) return ECarry::Belt;
		if (P.Flags & ShowsDoor && P.Gun < 0 && (P.Pose == nr::EPose::Stand || P.Pose == nr::EPose::Walk)) return ECarry::Point; // the clerk sends somebody out
		using enum nr::EPose; switch (P.Pose) { case nr::EPose::HandsUp: return ECarry::HandsUp; case nr::EPose::Phone: return ECarry::Phone; case nr::EPose::Use: return ECarry::Use; case nr::EPose::Throw: return ECarry::Throw; case nr::EPose::Tied: return ECarry::Behind; case nr::EPose::Knees: return ECarry::Neck; case Revive: return ECarry::Help; case Downed: return P.Crew() ? ECarry::Wound : ECarry::Free; case nr::EPose::Cower: return ECarry::Shield; case nr::EPose::Drive: return ECarry::Rest;
			case Dead: case nr::EPose::Punch: return ECarry::Free; default: return P.Gun >= 0 ? ECarry::Gun : ECarry::Free; }
	}

	void Change(const nrg::Person& P, EMain To, bool bFirst) { // a new body: remember where he is and blend from there
		const EMain Old = Main; Main = To; FromC = LastC; Clip = P.PoseTime * ClipRate; if (To == EMain::Fallen && !bFirst) Clip = std::min(Clip, 2.f); if (bFirst) { Mixed = ArmMix = 1.f; } else { Mixed = 0.f; MixFor = To == EMain::Struck || To == EMain::Punch ? .13f : To == EMain::Fallen ? .12f : Old == EMain::Fallen ? .95f : Old == EMain::Struck ? .18f : .42f; }
		if (To == EMain::Fallen) { const float Fast = -(Rz(-Face) * V{Vx, Vy, 0.f}).Y; bAheadFall = std::fabs(Fy.S) + std::fabs(Fy.X) > .05f ? PushY < -.35f : Fast > 2.2f ? true : Seed % 5 == 0; if (!bFirst && (Old == EMain::Knees || Old == EMain::Tied || Old == EMain::Kneel || Old == EMain::Cower)) { bAheadFall = true; Clip = 13.f; MixFor = .3f; } if (!bFirst && Old == EMain::Wounded) { bAheadFall = false; Clip = 27.f; MixFor = .6f; } }
	}

	void Weigh(const nrg::Person& P, float Dt, float Fast, bool bFirst) { // how much of each part of the picture there is
		using enum nr::EPose; const float V0 = Fast / Scale; const auto To = [&](float& K, bool b, float Rate) { K = bFirst ? (b ? 1.f : 0.f) : K + ((b ? 1.f : 0.f) - K) * Ease(Rate, Dt); if (K < .002f) K = 0.f; if (K > .998f) K = 1.f; };
		const bool bMoves = Main == EMain::Up && V0 > .14f, bArmed = P.Gun >= 0 && CarryOf(P) == ECarry::Gun, bAims = bArmed && (P.Pose == Aim || P.Pose == Fire || P.Pose == CrouchAim); To(WalkK, bMoves, 9.f); Still = bMoves ? 0.f : Still + Dt; const float R = Smooth(1.9f, 2.7f, V0); RunK += (R - RunK) * (bFirst ? 1.f : Ease(8.f, Dt));
		To(LowK, P.Pose == Crouch || P.Pose == CrouchAim, 7.f); To(AimK, bAims || (P.Pose == Reload && AimK > .5f), bAims ? 10.f : 6.f); To(LoadK, P.Pose == Reload, 9.f); To(DrawK, bArmed || (P.Gun >= 0 && Main == EMain::Struck), 8.f); To(WaryK, P.Kind == nr::EKind::Watchman && (P.Flags & nr::FlagSeen) && !bArmed, 5.f); To(BagK, P.Carries() && !P.bWalker, 7.f);
		if (bMoves) { const V L = Rz(-Face) * V{Vx, Vy, 0.f}; const float A = std::atan2(L.X, -L.Y), Lim = bBack ? 75.f : 108.f; bBack = std::fabs(A) > Lim * Deg; const float To_ = bBack ? Round(A + Pi) : A; LegYaw += Round(To_ - LegYaw) * Ease(11.f, Dt); } else LegYaw -= LegYaw * Ease(6.f, Dt);
		if (P.Gun >= 0) GunKind = P.Gun; Kick.Go(Dt); Fx.Go(Dt); Fy.Go(Dt); TellFor = std::max(0.f, TellFor - Dt); AimUp += (P.Aim - AimUp) * (bFirst ? 1.f : Ease(12.f, Dt)); AimYaw = Clamp(Round(P.Yaw + Pi - Face), -.6f, .6f);
		const bool bTalks = P.Talks() && (P.Pose == nr::EPose::Stand || P.Pose == Walk || P.Pose == Aim); TalkT = bTalks ? TalkT + Dt : 0.f; To(TalkK, bTalks, 6.f);
	}

	void Base(const nrg::Person& P, Pose& C, Foot T[2], bool& bFixed, float Gone, float Fast) {
		switch (Main) {
		case EMain::Struck: Struck(std::min(32.f, Clip + 2.f), bShe, C, T); return; case EMain::Punch: nrp::Punch(std::min(36.f, Clip * 1.6f), bShe, C, T); return;
		case EMain::Knees: OnKnees(Clock, false, C, T); return; case EMain::Tied: OnKnees(Clock, true, C, T); return; case EMain::Kneel: OneKnee(24.f + 4.f * Swing(Clock * 1.1f), Clock, C, T); return; case EMain::Wounded: Wounded(Clock, C, T); return; case EMain::Cower: Cowering(Clock, C, T); return;
		case EMain::Drive: Seated(0.f, Clock, C, T); return;
		case EMain::Fallen: if (bAheadFall) FallAhead(std::min(60.f, Clip), bShe, C, T); else FallBack(std::min(60.f, Clip), bShe, C, T); if (P.Pose == nr::EPose::Downed) { const float Br = Wave(Clock / 3.1f); C.ChestPitch += 1.2f * Br; C.HeadYaw += 7.f * Swing(Clock / 5.3f); C.A[0].Elbow += 5.f * Swing(Clock / 4.1f); } return;
		default: break; }
		// on two feet
		const float Round_ = 4.f + float(Seed % 7) * .15f; Pose S = Relaxed(Clock / Round_, bShe); if (P.Gun < 0 && !P.Crew()) { const float L = std::fmod(Clock, 13.f + float(Seed % 5)); if (L < 5.f && Still > .5f && TalkK < .01f) S = LookAround(L * ClipRate, bShe); } if (WaryK > 0.f) S = Mix(S, Alert(Clock * .5f), WaryK);
		const float Go = Fast / Scale, W = WalkK; G_ = MixGait(WalkOf[bShe], RunOf[bShe], RunK); WalkLen = W > .01f && Go > .05f ? Clamp(std::sqrt(Go / G_.Speed), .42f, 1.14f) * (1.f - .12f * LowK) : WalkLen; bGait = W > .02f && Go > .06f; if (Gone > 0.f) Phase += (bBack ? -1.f : 1.f) * Gone / Scale / (G_.Way() * WalkLen);
		if (Phase > 64.f || Phase < -64.f) Phase -= std::floor(Phase); C = S; if (W > 0.f) { Pose M = Mix(WalkPose(Phase, bShe), RunPose(Phase, bShe), RunK); M.Yaw += Clamp(LegYaw / Deg, -75.f, 75.f) * .55f; M.ChestYaw += Clamp(LegYaw / Deg, -75.f, 75.f) * .16f * (1.f - AimK); if (WaryK > 0.f) M = Mix(M, Alert(Clock * .5f), WaryK * .4f); C = Mix(S, M, W); }
		if (LowK > 0.f) { Pose L; Foot Q_[2]; Squat(Clock, L, Q_); Pose M = C; M.Z -= .24f; M.Pitch += 9.f; M.ChestPitch += 20.f; M.HeadPitch += 2.f; C = Mix(C, Mix(L, M, W), LowK); }
		if (BagK > 0.f) { C.ChestRoll -= 7.f * BagK; C.ChestPitch += 6.f * BagK; C.X -= .02f * BagK; C.HeadRoll -= 5.f * BagK; C.Z -= .012f * BagK; C.A[1].Away += 6.f * BagK; }
		if (DrawK > 0.f && AimK < 1.f) { C.ChestPitch += 3.f * DrawK * (1.f - AimK); C.Z -= .012f * DrawK; }
		if (AimK > 0.f) { const bool bLong = ShapeOf(GunKind).bLong; const float U = AimUp / Deg; Pose A = C; A.ChestYaw = (bLong ? -34.f : -10.f) + C.ChestYaw * .25f * W; A.Yaw = Mix(bLong ? -20.f : -8.f, C.Yaw, W); A.ChestPitch = (bLong ? 9.f : 6.f) - U * .55f + (C.ChestPitch - 3.f) * (LowK * .55f + W * .3f); A.ChestRoll = C.ChestRoll * .4f; A.HeadPitch = (bLong ? 9.f : 4.f) - U * .92f; A.HeadYaw = bLong ? -3.f : 0.f; A.HeadRoll = bLong ? -9.f : -2.f; A.Z = C.Z - .035f * (1.f - LowK); A.Y -= .015f; for (int S_ = 0; S_ < 2; ++S_) { A.A[S_].Lift = bLong && S_ ? 7.f : 3.f; A.A[S_].Reach = S_ == 0 && bLong ? 13.f : 5.f; } C = Mix(C, A, AimK); }
		// the feet
		if (bGait) { bFixed = false; for (int S_ = 0; S_ < 2; ++S_) { const float U = Phase + float(S_) * .5f, F = U - std::floor(U); T[S_] = G_.At(S_, U, WalkLen, Ahead_); if (LowK > 0.f) T[S_].At.X += (S_ ? -1.f : 1.f) * .03f * LowK; Turned_(T[S_], LegYaw); Planted[S_] = F <= G_.Stance; } }
		else { bFixed = true; Foot H[2]; Home(H, bShe); if (AimK > .5f || WaryK > .5f) Guarded(H); else if (DrawK > .5f && P.Police()) { H[0] = Flat(0, .035f, -.06f, .08f); H[1] = Flat(1, .035f, .06f, -.28f); } if (LowK > .5f) { Pose L; if (AimK > .5f) { Pose K_; Foot Kn[2]; OneKnee(0.f, Clock, K_, Kn); H[0] = Kn[0]; H[1] = Kn[1]; const float Kn_ = Smooth(.5f, 1.f, AimK) * Smooth(.5f, 1.f, LowK); C.Z = Mix(C.Z, K_.Z, Kn_); C.Y = Mix(C.Y, K_.Y, Kn_); C.Pitch = Mix(C.Pitch, 3.f, Kn_); C.A[0].Knee = K_.A[0].Knee; } else Squat(Clock, L, H); } T[0] = H[0]; T[1] = H[1]; }
	}
	static void Turned_(Foot& F, float A) { const V P = Rz(A) * F.At; F.At = {P.X, P.Y, F.At.Z}; F.Yaw += A; if (F.Free > 0.f) F.Knee = Rz(A) * F.Knee; }
	static Gait MixGait(const Gait& A, const Gait& B, float K) { Gait R = A; float* X_ = &R.Speed; const float* Y_ = &B.Speed; for (int I = 0; I < 12; ++I) X_[I] = nrp::Mix(X_[I], Y_[I], K); return R; }

	void Over(const nrg::Person& P, Pose& C, float Dt, float EyeX, float EyeY) { // what happens to him, on top of everything
		C.ChestPitch += Clamp(-Fy.X * 26.f, -17.f, 17.f) - Kick.X * 3.6f * AimK; C.ChestRoll += Clamp(Fx.X * 24.f, -15.f, 15.f); C.HeadPitch += Clamp(-Fy.X * 34.f, -22.f, 22.f) - Kick.X * 1.6f * AimK; C.HeadRoll += Clamp(Fx.X * 30.f, -20.f, 20.f); C.Y += Clamp(Fy.X * .10f, -.05f, .05f);
		if (P.Pose == nr::EPose::Throw) { const float T_ = P.PoseTime; C.ChestYaw += -34.f * Smooth(0.f, .34f, T_) + 62.f * Smooth(.40f, .58f, T_) - 28.f * Smooth(.72f, 1.05f, T_); C.ChestPitch += -7.f * Smooth(0.f, .34f, T_) + 22.f * Smooth(.40f, .58f, T_) - 15.f * Smooth(.72f, 1.05f, T_); } // the shoulders turn with the arm
		if (TellFor > 0.f) { const float K = std::sin(Pi * Clamp1(TellFor / .38f)); C.ChestPitch += 4.5f * K; C.Z -= .022f * K; }
		if (TalkK > 0.f && Main == EMain::Up) { C.HeadPitch += TalkK * (3.2f * Swing(Clock * 1.7f) + 2.f * Swing(Clock * 2.9f)); C.HeadYaw += TalkK * 5.f * Swing(Clock * .63f); if (Arms_ == ECarry::Free && !P.bWalker) { Arm& L = C.A[0]; L.Flex = Mix(L.Flex, 24.f + 13.f * Swing(Clock * 1.15f), TalkK); L.Elbow = Mix(L.Elbow, 78.f + 17.f * Swing(Clock * 1.45f + .2f), TalkK); L.In = Mix(L.In, 4.f + 12.f * Swing(Clock * .8f), TalkK); L.Curl = Mix(L.Curl, 16.f, TalkK); } }
		const bool bLooks = Main == EMain::Up && AimK < .2f && P.Id != Himself && P.Pose != nr::EPose::Phone && P.Pose != nr::EPose::Use; float Ly = 0.f; const float D = std::hypot(EyeX - X, EyeY - Y); if (bLooks && D < 9.f && D > .3f) { const V L = Rz(-Face) * V{EyeX - X, EyeY - Y, 0.f}; const float A = std::atan2(L.X, -L.Y); if (std::fabs(A) < 1.2f) Ly = A / Deg * (.55f + .3f * TalkK) * Smooth(9.f, 6.f, D); } if (const int Q_ = DoubtOf(P); bLooks && Q_ && D > .3f) { /* his eyes do not leave him: the head first, then the shoulders; the body itself is turned by whoever asks for it */ const V L = Rz(-Face) * V{EyeX - X, EyeY - Y, 0.f}; Ly = Clamp(std::atan2(L.X, -L.Y) / Deg, -78.f, 78.f); C.ChestYaw += (LookY * .28f) * (1.f - .5f * WalkK); Ly *= .80f; C.HeadPitch += Q_ > 1 ? 3.f : 0.f; } DealHead(P, C, Dt); PlayBody(P, C, Ly); LookY += (Ly - LookY) * Ease(5.f, Dt); C.HeadYaw = C.HeadYaw * (1.f - .8f * Clamp1(std::fabs(LookY) / 20.f)) + LookY;
	}

	// Feet stay where they have come down. T is where the pose wants them; Away is how far they are from that, and only a foot in the air may make it up
	void Place(Foot T[2], bool bFixed, float Dt, const Pose& C_) {
		const float C = std::cos(Face), S_ = std::sin(Face); const auto Out = [&](V P) { return V{X + (P.X * C - P.Y * S_) * Scale, Y + (P.X * S_ + P.Y * C) * Scale, 0.f}; };
		const auto In = [&](float Wx, float Wy) { return V{(Wx * C + Wy * S_) / Scale, (-Wx * S_ + Wy * C) / Scale, 0.f}; }; const bool bLoose = Main != EMain::Up; // bodies on the ground: no steps, only a soft way into the pose
		if (bFixed) Up_[0] = Up_[1] = false;
		if (!bPlaced) { for (int S = 0; S < 2; ++S) { Away[S] = Off(); StepT[S] = -1.f; const V W = Out(T[S].At); LockX[S] = W.X; LockY[S] = W.Y; LockYaw[S] = T[S].Yaw + Face; Feet[S] = T[S]; Was[S] = false; } bPlaced = true; WasFixed = bFixed; WasLoose = bLoose; OldMain = Main; OldLow = LowK > .5f; OldFace = Face; OldX = X; OldY = Y; return; }
		const bool bNew = bFixed != WasFixed || bLoose != WasLoose || (bLoose && Main != OldMain) || (bFixed && OldLow != (LowK > .5f));
		for (int S = 0; S < 2; ++S) {
			Off& A = Away[S]; const V W = Out(T[S].At); // the contact is what must not move; the roll over heel and ball comes from the pose
			if (bNew) { const float Co = std::cos(OldFace), So = std::sin(OldFace); const V Shown{OldX + (Feet[S].At.X * Co - Feet[S].At.Y * So) * Scale, OldY + (Feet[S].At.X * So + Feet[S].At.Y * Co) * Scale, 0.f}, D = In(Shown.X - W.X, Shown.Y - W.Y); A.At = {D.X, D.Y, Feet[S].At.Z - T[S].At.Z}; A.Yaw = Round(Feet[S].Yaw + OldFace - Face - T[S].Yaw); A.Pitch = Feet[S].Pitch - T[S].Pitch; A.Toe = Feet[S].Toe - T[S].Toe; A.Free = Feet[S].Free - T[S].Free; A.Knee = Feet[S].Knee; Was[S] = false; StepT[S] = -1.f; if (bFixed) { Began[S] = A; StepT[S] = 0.f; StepFor[S] = bLoose ? .34f : S == LandFirst() ? .24f : .36f; } }
			if (StepT[S] >= 0.f) { // a step on the spot
				StepT[S] += Dt; const float K = Smooth(0.f, 1.f, StepT[S] / StepFor[S]), Long = Clamp1(std::hypot(Began[S].At.X, Began[S].At.Y) / .22f + std::fabs(Began[S].Yaw) / .9f), I = 1.f - K; A.At = Began[S].At * I; A.Yaw = Began[S].Yaw * I; A.Pitch = Began[S].Pitch * I; A.Toe = Began[S].Toe * I; A.Free = Began[S].Free * I; if (!bLoose) A.At.Z = std::max(0.f, A.At.Z) + .055f * std::sin(Pi * Clamp1(StepT[S] / StepFor[S])) * Long; if (StepT[S] >= StepFor[S]) { StepT[S] = -1.f; A = Off(); } LockX[S] = W.X; LockY[S] = W.Y; LockYaw[S] = T[S].Yaw + Face; Was[S] = StepT[S] < 0.f; if (Was[S]) Keep(S, T[S], W); }
			else if (bFixed) { if (bLoose) { A = Off(); } else { // stands: the ground holds the foot while the body turns or drifts
					if (!Was[S]) Keep(S, T[S], W); const V D = In(LockX[S] - W.X, LockY[S] - W.Y); A.At = {D.X, D.Y, 0.f}; A.Yaw = Round(LockYaw[S] - Face - T[S].Yaw); A.Pitch = A.Toe = A.Free = 0.f; Was[S] = true; const float L = std::hypot(D.X, D.Y), Y_ = std::fabs(A.Yaw); const bool bOther = StepT[1 - S] >= 0.f && StepT[1 - S] < StepFor[1 - S] * .8f; if (!bOther && (L > .11f || Y_ > .42f || (Still > .7f && (L > .035f || Y_ > .16f)))) { Began[S] = A; StepT[S] = 0.f; StepFor[S] = L > .3f || Y_ > .9f ? .22f : .30f; } } }
			else if (Up_[S] && Planted[S]) { // it came up early because the leg could not reach any further: on with it through the air to where the step wants it
				Planted[S] = Was[S] = false; const float E = 1.f - Ease(15.f, Dt); A.At.X *= E; A.At.Y *= E; A.At.Z += (.035f - A.At.Z) * Ease(20.f, Dt); A.Yaw *= E; A.Pitch *= E; A.Toe *= E; A.Free *= E; if (std::hypot(A.At.X, A.At.Y) < .012f && PhaseOf(S) < G_.Rise) Up_[S] = false; }
			else if (Planted[S]) { // walks, this foot carries him
				const V Ref = Contact(S); const V Wc = Out(Ref); if (!Was[S]) { const V D = V{A.At.X, A.At.Y, 0.f}; const V W2 = Out(Ref + D); LockX[S] = W2.X; LockY[S] = W2.Y; LockYaw[S] = Face + T[S].Yaw + A.Yaw; Was[S] = true; } const V D = In(LockX[S] - Wc.X, LockY[S] - Wc.Y); A.At = {D.X, D.Y, A.At.Z * (1.f - Ease(25.f, Dt))}; A.Yaw = Round(LockYaw[S] - Face - T[S].Yaw); const V Roll{T[S].At.X - Ref.X, T[S].At.Y - Ref.Y, 0.f}; A.At += Rz(A.Yaw) * Roll - Roll; if (std::hypot(D.X, D.Y) > .30f || TooFar(S, T[S].At + A.At, C_)) { Up_[S] = true; Was[S] = Planted[S] = false; } const float E = 1.f - Ease(20.f, Dt); A.Pitch *= E; A.Toe *= E; A.Free *= E; }
			else { const float E = 1.f - Ease(Clamp(4.6f * (std::hypot(Vx, Vy) / Scale) / std::max(.1f, G_.Way() * WalkLen * (1.f - G_.Stance)), 9.f, 34.f), Dt); A.At = A.At * E; A.Yaw *= E; A.Pitch *= E; A.Toe *= E; A.Free *= E; Was[S] = Up_[S] = false; }
			Feet[S] = T[S]; Feet[S].At += A.At; Feet[S].Yaw += A.Yaw; Feet[S].Pitch += A.Pitch; Feet[S].Toe += A.Toe; Feet[S].Free = Clamp1(Feet[S].Free + A.Free); if (A.Free > 0.f) Feet[S].Knee = A.Knee; if (bFixed) Planted[S] = StepT[S] < 0.f;
		}
		WasFixed = bFixed; WasLoose = bLoose; OldMain = Main; OldLow = LowK > .5f; OldFace = Face; OldX = X; OldY = Y;
	}
	bool Up_[2] = {}; float PhaseOf(int S) const { const float U = Phase + float(S) * .5f; return U - std::floor(U); }
	bool TooFar(int S, V At, const Pose& C) const { const V* H = Rest().At; const Q Pe = Rz(C.Yaw * Deg) * Rx(C.Pitch * Deg) * Ry(C.Roll * Deg); const V W = H[Pelvis] + V{C.X, C.Y, C.Z - .07f} + Pe * (H[ThighL + S * LegSide] - H[Pelvis]) - At; const float L = Len(H[CalfL] - H[ThighL]) + Len(H[FootL] - H[CalfL]); return Dot(W, W) > L * L * .975f; }
	void Keep(int S, const Foot& T, V W) { LockX[S] = W.X; LockY[S] = W.Y; LockYaw[S] = T.Yaw + Face; Was[S] = true; }
	V Contact(int S) const { float U = Phase + float(S) * .5f; U -= std::floor(U); const Gait& G = G_; Foot F = Flat(S, G.Width + .03f * LowK); F.At += V{0.f, 1.f, 0.f} * (G.Lead * WalkLen + G.Way() * WalkLen * U); return Rz(LegYaw) * F.At; } // where the sole is, without the roll
	int LandFirst() const { return Feet[0].At.Z < Feet[1].At.Z ? 0 : 1; }
	bool WasFixed = true, WasLoose = false, OldLow = false; EMain OldMain = EMain::Up; float OldFace = 0.f, OldX = 0.f, OldY = 0.f;

	void HandsOn(const nrg::Person& P, Pose& C, float Dt) { // the arms, the gun and what is in the hands
		ECarry To = CarryOf(P); if (Main == EMain::Struck && P.Gun >= 0) To = ECarry::Gun; if (To != Arms_) { FromG[0] = LastG[0]; FromG[1] = LastG[1]; FromGun = LastGun; ArmMix = Mixed >= 1.f && !LastG[0].K && !LastG[1].K && To == ECarry::Free ? 1.f : 0.f; ArmFor = To == ECarry::Free && Main == EMain::Fallen ? .16f : To == ECarry::Gun ? .30f : .34f; Arms_ = To; } if (!bSet) ArmMix = 1.f; ArmMix = std::min(1.f, ArmMix + Dt / ArmFor);
		const float U = 1.f / Scale; const V ShL = B.P[UpperArmL], ShR = B.P[UpperArmR]; Grip G[2]; HoldCount = 0; bTorchLit = false; const auto Give = [&](EHeld W, const Spot& At) { if (HoldCount < 3) Holds[HoldCount++] = {W, At}; }; EHeld Fist = EHeld::None; int FistOf = 1; const float Sway = Swing(Phase) * WalkK;
		const V OutL{.8f, .35f, -.8f}, OutR{-.8f, .35f, -.8f};
		// ---- the gun, wherever it is: low across the body, up at the eye, or drawn in to be loaded
		const GunShape& Sh = ShapeOf(GunKind); bGun = false;
		if (DrawK > .02f && P.Gun >= 0 && (Arms_ == ECarry::Gun || Arms_ == ECarry::Throw)) {
			bGun = DrawK > .35f; const V Hips = B.P[Pelvis], Ch = B.On(Spine3, {-.02f, -.20f, 1.28f}); const bool bOne = BagK > .5f || Arms_ == ECarry::Throw; Spot Low;
			if (Sh.bLong && !bOne) Low = {Ch + V{-.045f, -.075f, -.10f + .012f * Swing(Phase * 2.f) * WalkK}, GunTo({.56f + .05f * Sway, -.62f, -.50f - .15f * RunK}, {.18f, -.35f, 1.f})}; else if (Sh.bLong) Low = {Hips + V{-.235f, -.12f + .03f * Sway, .02f}, GunTo({.12f, -.80f, -.55f})}; else Low = {Hips + V{-.262f, -.115f + .07f * Sway, -.075f + .09f * RunK}, GunTo({.06f, -.50f, -.86f}, {0.f, -.86f, .5f})};
			const V Dir = Rz(AimYaw) * V{0.f, -std::cos(AimUp), std::sin(AimUp)}, Eye = B.On(Head, {-.030f, -.090f, 1.683f}); const Q Tu = GunTo(Dir, {.02f, 0.f, 1.f}); Spot Up{Eye + Dir * ((Sh.Relief + (Sh.bLong ? .02f : 0.f)) * U) - Tu * (Sh.Rear * U), Tu}; Aimed = Dir;
			Gun = {Mix(Low.At, Up.At, AimK), Slerp(Low.Turn, Up.Turn, AimK)};
			if (LoadK > 0.f) { const Spot In{Ch + V{-.05f, -.13f, .00f}, GunTo({.20f, -.86f, .34f}, {-.45f, -.1f, 1.f})}; Gun = {Mix(Gun.At, In.At, LoadK), Slerp(Gun.Turn, In.Turn, LoadK)}; }
			if (TellFor > 0.f) { const float K = std::sin(Pi * Clamp1(TellFor / .38f)); Gun.At += V{0.f, .02f, -.045f} * K; Gun.Turn = Gun.Turn * Rx(.12f * K); }
			if (Kick.X != 0.f) { Gun.At += Gun.Turn * V{0.f, .055f * Kick.X, .012f * Kick.X}; Gun.Turn = Gun.Turn * Rx(-(Sh.bLong ? .075f : .17f) * Kick.X); }
			const bool bTwo = !bOne && (Sh.bLong || AimK > .3f || LoadK > .3f); const auto On = [&](const Grab& A) { Grip Q_; Q_.At = Gun.At + Gun.Turn * (A.At * U); Q_.Turn = Gun.Turn * A.Turn; return Q_; };
			for (int Go = 0; Go < 2; ++Go) for (int S = 0; S < 2; ++S) { if (!S && !bTwo) continue; const V W = On(S ? Sh.R : Sh.L).At - (S ? ShR : ShL); const float Far = Len(W) - ReachOf() * .985f; if (Far > 0.f) Gun.At = Gun.At - Unit(W) * Far; } // no arm is longer than it is: the gun comes to him
			G[1] = On(Sh.R); G[1].K = DrawK; G[1].Elbow = Sh.bLong && AimK > .5f ? V{-1.f, .25f, -.55f} : Sh.bLong ? V{-.6f, .55f, -.8f} : V{-.25f, 1.f, -.4f}; if (bTwo) { G[0] = On(Sh.L); G[0].K = Sh.bLong ? DrawK : DrawK * Smooth(.3f, .8f, std::max(AimK, LoadK)); G[0].Elbow = {.35f, .1f, -1.f}; }
			if (LoadK > 0.f && bTwo) { const float T = std::fmod(P.PoseTime, GunKind == 1 ? .62f : 1.15f) / (GunKind == 1 ? .62f : 1.15f), K = LoadK * (Smooth(0.f, .28f, T) - Smooth(.62f, .92f, T)), In = LoadK; const V Feed = Gun * (Sh.Feed * U), Belt = Hips + V{.17f, -.13f, .06f}; const Grip Q_ = HandAt(0, Mix(Feed + V{.03f, -.02f, -.085f}, Belt, K), {-.45f, -.35f, .8f}, {.7f, .1f, -.6f}, OutL); G[0].At = Mix(G[0].At, Q_.At, In); G[0].Turn = Slerp(G[0].Turn, Q_.Turn, In); G[0].K = std::max(G[0].K, In); }
			if (P.Torch()) { Give(EHeld::Torch, Gun * Spot{V{0.f, Sh.Muzzle.Y * .62f, -.052f} * U, Rx(90.f * Deg)}); bTorchLit = true; } // clamped below the barrel
			C.A[1].Curl = Mix(C.A[1].Curl, 62.f, DrawK); C.A[1].Thumb = Mix(C.A[1].Thumb, 30.f, DrawK); if (bTwo) { C.A[0].Curl = Mix(C.A[0].Curl, Sh.bLong ? 52.f : 66.f, G[0].K); C.A[0].Thumb = Mix(C.A[0].Thumb, 26.f, G[0].K); }
		}
		switch (Arms_) {
		case ECarry::HandsUp: { const float Tr = .006f * std::sin(Clock * 21.f); for (int S = 0; S < 2; ++S) { const float K = S ? -1.f : 1.f; G[S] = HandAt(S, (S ? ShR : ShL) + V{K * .135f, -.11f, .335f + Tr + .012f * Swing(Clock * .4f)}, {-K * .10f, -.06f, 1.f}, {K * .12f, 1.f, .1f}, {K, .15f, -.55f}); C.A[S].Curl = 8.f; C.A[S].Thumb = 0.f; } break; }
		case ECarry::Point: { V D = Rz(-Face) * V{OutX - X, OutY - Y, 0.f}; D = Unit(V{Clamp(D.X, -9.f, 9.f), std::min(D.Y, .15f * std::fabs(D.X)), .02f}); const float Jab = .035f * std::max(0.f, Swing(Clock * 1.1f)); const int Q = D.X > 0.f ? 0 : 1; const float K = Q ? -1.f : 1.f; G[Q] = HandAt(Q, (Q ? ShR : ShL) + D * (.50f + Jab) + V{0.f, 0.f, -.02f}, D, {0.f, -.2f, -1.f}, {K * .5f, .3f, -.8f}); C.A[Q].Curl = 14.f; C.A[Q].Thumb = 10.f; break; } // with the arm on the side of the door
		case ECarry::Belt: { G[1] = HandAt(1, B.On(Pelvis, {-.215f, -.045f, 1.000f}), {.22f, -.62f, -.75f}, {-.95f, -.25f, -.05f}, {-.75f, .85f, -.1f}); C.A[1].Curl = 38.f; C.A[1].Thumb = 4.f; break; }
		case ECarry::Deal: DealHands(P, C, G, Give); break;
		case ECarry::Play: PlayHands(P, C, G, Give); break;
		case ECarry::Neck: for (int S = 0; S < 2; ++S) { const float K = S ? -1.f : 1.f; G[S] = HandAt(S, B.On(Head, {K * .105f, .075f, 1.665f}), {-K * .82f, .42f, .22f}, {K * .35f, .9f, .1f}, {K, .05f, -.05f}); C.A[S].Curl = 34.f; } break;
		case ECarry::Behind: for (int S = 0; S < 2; ++S) { const float K = S ? -1.f : 1.f; G[S] = HandAt(S, B.On(Spine1, {K * .055f, .185f, 1.03f - (S ? .03f : 0.f)}), {-K * .75f, .10f, -.66f}, {K * .1f, -.95f, 0.f}, {K * .75f, .8f, -.2f}); C.A[S].Curl = 38.f; } break;
		case ECarry::Phone: { const Spot Ph{B.On(Head, {-.112f, -.030f, 1.640f}), B.D[Head] * Upright({0.f, .38f, 1.f}, {1.f, -.10f, 0.f})}; G[1] = GripOn(1, {Ph.At + Ph.Turn * V{0.f, .012f, 0.f}, Ph.Turn}, {-.75f, -.45f, -.8f}); Give(EHeld::Phone, Ph); C.A[1].Curl = 62.f; C.A[1].Thumb = 34.f; C.HeadRoll -= 4.f; if (P.bWalker) { G[0] = HandAt(0, B.On(Spine3, {.10f, -.36f, 1.30f + .02f * Swing(Clock * .7f)}), {-.55f, -.62f, .35f}, {.45f, .2f, .8f}, OutL, .9f); C.A[0].Curl = 20.f; } break; }
		case ECarry::Use: { const float T = Clock * 1.25f; const V At{0.f, -.47f, 1.14f}; const bool bCut = P.Kind == nr::EKind::Lineman, bRam = P.Police() && !bCut; const float Pull = bRam ? .10f * std::max(0.f, Swing(T * 1.3f)) : 0.f; const Spot Tool{At + V{-.11f, Pull, .02f * Swing(T)}, bRam ? Upright({.2f, -1.f, .15f}, {.6f, 0.f, .8f}) : Upright({.42f * Swing(T) + (bCut ? .3f : .1f), -.75f, .55f}, {.8f, .1f, .5f})}; G[1] = GripOn(1, Tool, OutR); Fist = bCut ? EHeld::Cutters : bRam ? EHeld::Club : EHeld::Spanner; const V L = bCut ? Tool * V{-.115f, 0.f, 0.f} : At + V{.13f, .02f, .06f + .012f * Swing(T * 1.7f)}; G[0] = bCut ? GripOn(0, {L, Tool.Turn * Rz(Pi)}, OutL) : HandAt(0, L, {-.35f, -.9f, .2f}, {.55f, 0.f, .8f}, OutL); C.A[0].Curl = bCut ? 66.f : 26.f; C.A[1].Curl = 70.f; C.A[1].Thumb = 36.f; break; }
		case ECarry::Help: { const float T = Clock * 1.6f; for (int S = 0; S < 2; ++S) { const float K = S ? -1.f : 1.f; G[S] = HandAt(S, {K * .085f, -.50f - .012f * K, .40f + .035f * std::max(0.f, Swing(T + (S ? .12f : 0.f)))}, {-K * .35f, -.85f, -.35f}, {K * .15f, -.35f, .9f}, S ? OutR : OutL); C.A[S].Curl = 20.f; } break; }
		case ECarry::Wound: { G[0] = HandAt(0, {.30f, .60f, .115f}, {.25f, .85f, -.25f}, {.05f, .25f, 1.f}, {.6f, .8f, .2f}); C.A[0].Curl = 6.f; G[1] = HandAt(1, B.On(Spine1, {-.045f + .006f * Swing(Clock * .6f), -.195f, 1.115f}), {.93f, .12f, -.12f}, {.1f, -.98f, .1f}, OutR); C.A[1].Curl = 24.f; break; }
		case ECarry::Shield: { const float Tr = .006f * std::sin(Clock * 19.f); for (int S = 0; S < 2; ++S) { const float K = S ? -1.f : 1.f; G[S] = HandAt(S, B.On(Head, {K * (.120f + Tr), .045f, 1.775f}), Unit(B.D[Head] * V{-K * .55f, .60f, .35f}), B.D[Head] * V{K * .55f, .15f, .85f}, {K * .9f, -.75f, -.35f}); C.A[S].Curl = 30.f; } break; }
		case ECarry::Throw: { const float T = P.PoseTime, W = Smooth(0.f, .34f, T), Th = Smooth(.40f, .58f, T), Dn = Smooth(.72f, 1.05f, T); const V Rdy = ShR + V{-.06f, -.30f, -.10f}, Bk = ShR + V{-.22f, .26f, .20f}, Fw = ShR + V{.06f, -.44f, .20f}, End = ShR + V{.14f, -.30f, -.32f}; const V At = Mix(Mix(Mix(Rdy, Bk, W), Fw, Th), End, Dn); G[1] = HandAt(1, At, Unit(Mix(V{0.f, .25f, 1.f}, V{0.f, -1.f, -.1f}, Th)), Unit(Mix(V{-.2f, 1.f, 0.f}, V{0.f, -.1f, 1.f}, Th)), {-1.f, .2f, -.35f}); if (T < .50f) Fist = EHeld::Grenade; C.A[1].Curl = T < .50f ? 62.f : 12.f; if (bGun) G[0] = GripAtGun(U); break; }
		case ECarry::Free: if (Main == EMain::Up) {
				if (P.Umbrella() && P.bWalker) { const Spot It{B.On(Spine3, {-.135f, -.245f, 1.245f}) + V{0.f, 0.f, .008f * Swing(Phase * 2.f)}, Upright({.11f + .015f * Sway, .16f, 1.f}, {.75f, -.6f, 0.f})}; G[1] = GripOn(1, It, OutR); Fist = EHeld::Umbrella; }
				else if (P.Torch() && WaryK < .5f) { const float Lo = .10f + .05f * Swing(Clock * .21f); const Spot It{B.On(Spine3, {-.215f, -.325f, 1.10f}) + V{.02f * Swing(Clock * .31f), 0.f, 0.f}, Upright({.16f * Swing(Clock * .23f), -1.f, -Lo}, {.5f, 0.f, .85f})}; G[1] = GripOn(1, It, OutR); Fist = EHeld::Torch; }
				else if (P.Talks() && P.bWalker) { const float T = TalkT, K = Smooth(0.f, .34f, T) - Smooth(1.05f, 1.5f, T); if (bShe) { G[1] = HandAt(1, ShR + V{-.10f + .055f * Swing(T * 2.4f), -.17f, .235f}, {.12f * Swing(T * 2.4f), -.05f, 1.f}, {-.1f, 1.f, .1f}, {-.9f, .2f, -.8f}, K); C.A[1].Curl = 10.f; } else { G[1] = HandAt(1, B.On(Head, {-.070f, -.225f, 1.735f}), {.55f, .52f, .35f}, {-.45f, -.5f, .65f}, {-.8f, -.35f, -.6f}, K); C.A[1].Curl = 34.f; } }
				if (P.Carries() && P.bWalker) { const int S = P.Umbrella() ? 0 : 1; const float K = S ? -1.f : 1.f; G[S] = GripOn(S, {B.On(Pelvis, {K * .285f, .012f, .815f}) + V{0.f, -.035f * Sway * (S ? 1.f : -1.f), 0.f}, Upright({K * .04f, -1.f, 0.f}, {0.f, .05f * Sway, -1.f})}, {K * .3f, .8f, -.2f}, .999f); Fist2 = S; C.A[S].Curl = 74.f; C.A[S].Thumb = 34.f; }
				if (P.Id == Himself && !P.bWalker && (P.Look == 1 || P.Look == 2)) { G[1] = GripOn(1, {B.On(Pelvis, {-.285f, .012f, P.Look == 1 ? .80f : .815f}) + V{0.f, -.035f * Sway, 0.f}, Upright({-.04f, -1.f, 0.f}, {0.f, .05f * Sway, -1.f})}, {-.3f, .8f, -.2f}, .999f); Fist2 = 1; Hung = P.Look == 1 ? EHeld::Lantern : EHeld::Toolbag; C.A[1].Curl = 74.f; C.A[1].Thumb = 34.f; } // borrowed clothes and what goes with them, NRPeopleLook.h
				else if (P.Id == Himself && !P.bWalker && P.Look == 3) { const V Palm = B.On(Spine3, {.235f, -.300f, 1.235f}) + V{0.f, 0.f, .006f * Swing(Phase * 2.f)}; G[0] = HandAt(0, Palm, {-.25f, -.95f, .05f}, {0.f, 0.f, -1.f}, {.55f, .35f, -.85f}); C.A[0].Curl = 8.f; C.A[0].Thumb = 6.f; Give(EHeld::Tray, {Palm + V{-.02f, -.075f, .018f}, Rz(.5f)}); }
				if (P.Kind == nr::EKind::Watchman && WaryK > .5f) { Fist = EHeld::Club; C.A[1].Curl = 70.f; C.A[1].Thumb = 36.f; } if (Fist != EHeld::None) { C.A[1].Curl = 70.f; C.A[1].Thumb = 36.f; }
			} else if (Main == EMain::Punch && P.Kind == nr::EKind::Watchman) Fist = EHeld::Club; break;
		case ECarry::Mask: { const V Low = MaskFrom(); for (int S = 0; S < 2; ++S) { const float K = S ? -1.f : 1.f; G[S] = HandAt(S, B.On(Head, {K * .125f, -.045f, 1.600f}) + Low, {-K * .22f, -.62f, .74f}, {K * .95f, .18f, .20f}, {K * .85f, -.10f, -.85f}); C.A[S].Curl = 26.f; C.A[S].Thumb = 22.f; } C.HeadPitch += 14.f * (1.f - MaskK); break; }
		default: break; }
		if (BagK > .02f) { const Spot Bg{B.On(Spine3, {.235f, .075f, 1.615f}), B.D[Spine3] * Ry(.30f) * Rz(-.10f)}; Give(EHeld::Bag, Bg); if (Arms_ == ECarry::Gun || Arms_ == ECarry::Free) { G[0] = HandAt(0, Bg * V{.06f, -.305f, -.03f}, {-.35f, .25f, .85f}, {.35f, -.9f, .1f}, {.75f, -.55f, -.5f}, BagK); C.A[0].Curl = 34.f; } }
		if (ArmMix < 1.f) { const float K = Smooth(0.f, 1.f, ArmMix); for (int S = 0; S < 2; ++S) G[S] = MixGrip(FromG[S], G[S], K); } LastG[0] = G[0]; LastG[1] = G[1]; LastGun = Gun;
		for (int S = 0; S < 2; ++S) Hold(B, S, G[S]);
		if (Fist != EHeld::None) { const Spot F = InFist(B, FistOf); Give(Fist, F); bTorchLit = Fist == EHeld::Torch; } if (Fist2 >= 0) { Give(Hung, InFist(B, Fist2)); Fist2 = -1; Hung = EHeld::Suitcase; }
	}
	int Fist2 = -1; EHeld Hung = EHeld::Suitcase;

	// ---- the small scenes of chance, phase 4, step 3, point 13 ----
	static int PlayOf(const nrg::Person& P) { return (P.Flags / Plays) & 7; }
	static float Row(float T, float From, float To) { return Smooth(From, From + .35f, T) - Smooth(To - .35f, To, T); } // up and down again
	void PlayBody(const nrg::Person& P, Pose& C, float& Ly) { // what hips, back and head do
		const int Act = PlayOf(P); if (!Act) return; const float T = Clock;
		if (Act == 1) { C.ChestPitch -= 2.f; C.ChestYaw += 5.f * Swing(T * .9f); }
		else if (Act == 2) { const float A = Swing(T * .31f), B_ = Swing(T * .47f + .3f); C.X += .075f * A; C.Y += .030f * B_; C.Roll += 3.5f * A; C.ChestRoll += 9.f * A + 3.f * B_; C.ChestPitch += 13.f + 5.f * B_; C.HeadPitch += 12.f + 9.f * Swing(T * .23f); C.HeadRoll += 11.f * Swing(T * .37f + .1f); C.Z -= .030f + .012f * B_; Ly *= .6f; }
		else if (Act == 3) { const float K = std::fmod(T * .36f + (P.Id & 1 ? .5f : 0.f), 1.f), On = Row(K * 2.8f, .05f, 1.5f); C.ChestPitch += 4.f + 7.f * On + 2.f * On * Swing(T * 2.3f); C.HeadPitch += 5.f * On * Swing(T * 2.9f); C.ChestYaw += 7.f * On * Swing(T * 1.1f); C.HeadYaw += (1.f - On) * 9.f * Swing(T * 1.3f); }
		else if (Act == 4) { C.ChestPitch += 5.f; C.HeadPitch += 7.f; if (std::fabs(Ly) < 3.f) Ly = 52.f * Clamp(2.2f * Swing(T * .19f), -1.f, 1.f); C.ChestRoll += 2.f; } // along the street, one way and the other
		else if (Act == 5) { C.ChestPitch += 6.f; C.HeadPitch += 3.f; C.HeadYaw *= .15f; C.ChestYaw *= .2f; } // he looks at whom he gives it to
		else if (Act == 6) { C.ChestPitch -= 4.f; C.HeadPitch -= 7.f + 4.f * Swing(T * 1.1f); C.ChestYaw += 9.f * Swing(T * .33f); }
		else if (Act == 7) { C.Pitch += 21.f; C.ChestPitch += 31.f + 3.f * Swing(Phase * 2.f); C.HeadPitch -= 2.f; C.Z -= .09f; C.Y += .10f; }
	}
	template <class Give_> void PlayHands(const nrg::Person& P, Pose& C, Grip (&G)[2], Give_&& Give) {
		const int Act = PlayOf(P); const float T = Clock; const V ShL = B.P[UpperArmL], ShR = B.P[UpperArmR], M = Mix(ShL, ShR, .5f), OutL{.75f, .35f, -.8f}, OutR{-.75f, .35f, -.8f};
		const auto Fingers = [&](int S, float Curl, float Thumb) { C.A[S].Curl = Curl; C.A[S].Thumb = Thumb; }; const auto Pocket = [&](int S) { const float K = S ? -1.f : 1.f; G[S] = HandAt(S, B.On(Pelvis, {K * .215f, -.065f, .955f}), {-K * .18f, -.42f, -.88f}, {-K * .95f, -.15f, .1f}, {K * .75f, .8f, -.2f}); Fingers(S, 30.f, 10.f); };
		if (Act == 1) { // over his head, for a car a long way off
			const float W = Swing(T * 1.35f); G[1] = HandAt(1, ShR + V{-.10f - .17f * W, -.10f, .50f - .05f * W * W}, {-.45f * W - .05f, -.08f, 1.f}, {0.f, -1.f, .1f}, {-1.f, .15f, -.2f}); Fingers(1, 8.f, 4.f); G[0] = HandAt(0, B.On(Pelvis, {.205f, .010f, 1.010f}), {-.55f, -.55f, -.55f}, {-.75f, .1f, -.35f}, {1.f, .35f, .1f}); Fingers(0, 40.f, 14.f); }
		else if (Act == 2) { // one arm round the post, the other hand flat against it
			const float C_ = std::cos(-Face), S_ = std::sin(-Face), Dx = (PostX - X) / Scale, Dy = (PostY - Y) / Scale; const V At{Dx * C_ - Dy * S_, Dx * S_ + Dy * C_, 0.f}; const V To = Unit(At); const int Q_ = At.X > 0.f ? 0 : 1; const float K = Q_ ? -1.f : 1.f;
			G[Q_] = HandAt(Q_, V{At.X, At.Y, 1.50f} - To * .115f, {-K * .15f, -.25f, 1.f}, To, {K * .6f, .1f, -.9f}); Fingers(Q_, 30.f, 24.f); G[1 - Q_] = HandAt(1 - Q_, V{At.X, At.Y, 1.20f} - To * .125f + V{0.f, -.02f, 0.f}, {K * .55f, -.45f, .70f}, To, {-K * .5f, -.2f, -1.f}); Fingers(1 - Q_, 22.f, 16.f); }
		else if (Act == 3) { const float K = std::fmod(T * .36f + (P.Id & 1 ? .5f : 0.f), 1.f), On = Row(K * 2.8f, .05f, 1.5f), Off = 1.f - On, J = Swing(T * 2.6f);
			if (P.Id & 1) { for (int S = 0; S < 2; ++S) { const float Q_ = S ? -1.f : 1.f; G[S] = HandAt(S, (S ? ShR : ShL) + V{Q_ * (.06f + .17f * On), -.27f - .06f * On, -.24f + .15f * On + .03f * J * On}, {Q_ * (.15f + .5f * On), -.9f, .15f}, {Q_ * .1f, -.25f * Off, On - .35f * Off}, {Q_ * .6f, .4f, -.8f}); Fingers(S, 46.f - 34.f * On, 14.f); } } // what do you want of me
			else { const V Car = V{-.30f, -.52f, -.06f + .06f * J}; G[1] = HandAt(1, ShR + Mix(V{-.03f, -.20f, -.34f}, Car, On), {-.25f * On, -1.f, .1f * J}, {.25f, -.1f, -.95f}, {-.7f, .4f, -.7f}); Fingers(1, 54.f - 30.f * On, 30.f); G[0] = HandAt(0, B.On(Pelvis, {.205f, .010f, 1.010f}), {-.55f, -.55f, -.55f}, {-.75f, .1f, -.35f}, {1.f, .35f, .1f}); Fingers(0, 40.f, 14.f); } } // look at that
		else if (Act == 4) { Pocket(0); Pocket(1); }
		else if (Act == 5) { Pocket(0); const float In = Smooth(.1f, .9f, P.PoseTime); const V At = M + Mix(V{-.10f, -.17f, -.20f}, V{-.05f, -.50f, -.15f}, In); const Spot En{At + V{.02f, -.075f, .006f}, Rz(.12f) * Rx(-.10f)}; G[1] = HandAt(1, At, {.15f, -1.f, .05f}, {.9f, .05f, -.30f}, OutR); Fingers(1, 34.f, 26.f); Give(EHeld::Envelope, En); }
		else if (Act == 6) { const float W = Swing(T * .8f); const Spot Ex{ShR + V{-.07f + .05f * W, -.16f, .44f + .02f * Swing(T * 1.6f)}, Rz(.10f + .22f * W) * Rx(-.05f)}; G[1] = HandAt(1, Ex * V{-.045f, .020f, .035f}, {.10f, -.05f, 1.f}, Ex.Turn * V{0.f, -1.f, 0.f}, {-1.f, .2f, -.25f}); Fingers(1, 24.f, 30.f); Give(EHeld::Extra, Ex);
			const Spot Bu{B.On(Spine2, {.245f, -.045f, 1.175f}), Rz(.06f) * Rx(.30f)}; G[0] = HandAt(0, Bu * V{.046f, -.085f, -.175f}, {-.35f, -.62f, .42f}, {-.95f, 0.f, .2f}, {.85f, .55f, -.2f}); Fingers(0, 40.f, 10.f); Give(EHeld::Bundle, Bu); }
		else for (int S = 0; S < 2; ++S) { const float K = S ? -1.f : 1.f; G[S] = HandAt(S, {K * .215f, -.86f, 1.000f}, {K * .12f, -.30f, 1.f}, {0.f, -1.f, -.25f}, {K * .9f, .2f, -.5f}); Fingers(S, 6.f, 2.f); } // both hands on the lid of the trunk
	}

	// ---- the three buyers of phase 4, step 3: Mrs. Pell on her bench, Captain Rourke at the harbour, Otto at the stage door ----
	float DealT = 0.f; int DealAct = -1;
	static int DoubtOf(const nrg::Person& P) { return (P.Flags / Doubts) & 3; }
	static int DealOf(const nrg::Person& P) { return (P.Flags / Deals) & 7; }
	void DealHead(const nrg::Person& P, Pose& C, float Dt) { // what the head does, also of one who sits
		const int Act = DealOf(P); if (!Act) { DealAct = -1; return; } if (Act != DealAct) { DealAct = Act; DealT = 0.f; } DealT += Dt; const float In = Smooth(0.f, .45f, DealT);
		if (Act == 2) { C.HeadPitch += (19.f + 2.f * Swing(Clock * .31f)) * In; C.HeadRoll += 6.f * Swing(Clock * .23f) * In; C.ChestPitch += 4.f * In; }
		else if (Act == 3) C.HeadPitch += 13.f * std::max(0.f, std::sin(DealT * 6.6f)) * (1.f - Smooth(1.5f, 2.3f, DealT)) + 2.f;
		else if (Act == 4) { C.HeadYaw += 21.f * std::sin(DealT * 6.2f) * Smooth(0.f, .2f, DealT) * (1.f - Smooth(1.7f, 2.6f, DealT)); C.HeadPitch += 3.f; }
		else if (Act == 5) { C.HeadPitch += 21.f * In; C.ChestPitch += 3.f * In; }
	}
	template <class Give_> void DealHands(const nrg::Person& P, Pose& C, Grip (&G)[2], Give_&& Give) {
		const int Who = std::clamp(P.Look, 0, 2), Act = DealOf(P); const V ShL = B.P[UpperArmL], ShR = B.P[UpperArmR], M = Mix(ShL, ShR, .5f), OutL{.75f, .35f, -.8f}, OutR{-.75f, .35f, -.8f}; const EHeld What = Who == 0 ? EHeld::Brooch : Who == 1 ? EHeld::Silver : EHeld::Fur; const float In = Smooth(0.f, .5f, DealT);
		const auto Left = [&](V Palm, V Fingers) { G[0] = HandAt(0, Palm, Fingers, {0.f, .1f, -1.f}, OutL); C.A[0].Curl = Who == 1 ? 34.f : 16.f; C.A[0].Thumb = 8.f; }; // the palm is up
		const auto Smokes = [&](bool bHand) { const Spot Pi_{B.On(Head, {-.018f, -.118f, 1.598f}), B.D[Head] * Rz(-.25f)}; Give(EHeld::Pipe, Pi_); if (bHand) { G[1] = HandAt(1, Pi_ * V{-.030f, -.095f, -.075f}, {.55f, .15f, .85f}, {-.55f, -.75f, .25f}, {-.8f, -.1f, -.8f}); C.A[1].Curl = 52.f; C.A[1].Thumb = 28.f; } };
		if (Act == 5) { // the notes lie in the left hand, the right one takes them off one by one
			const V At = M + V{.045f, -.335f, -.165f}; Left(At, {-.45f, -.85f, .15f}); Give(EHeld::Notes, {At + V{-.055f, -.085f, .030f}, Rz(.35f) * Rx(.18f)}); const float T = std::fmod(DealT, .62f) / .62f, K = Smooth(0.f, .35f, T) - Smooth(.55f, .95f, T);
			G[1] = HandAt(1, At + V{-.150f - .085f * K, -.060f - .015f * K, .070f + .030f * K}, {.55f, -.75f, -.35f}, {-.45f, -.1f, .88f}, OutR); C.A[1].Curl = 30.f + 12.f * K; C.A[1].Thumb = 24.f - 10.f * K; if (Who == 1) Smokes(false); return;
		}
		if (Act >= 2) { // the piece in the left hand
			const float Back = Act == 4 ? Smooth(.9f, 1.6f, DealT) : 0.f; const V Palm = M + Mix(V{.035f, -.330f, -.120f}, V{.060f, -.500f, -.140f}, Back) + V{0.f, 0.f, (Act == 2 ? .035f : 0.f) * In}; Left(Palm, {-.42f, -.90f, .10f});
			const float Turns = Act == 2 ? .6f * Swing(Clock * .21f) : 0.f; Give(What, Who == 2 ? Spot{Palm + V{-.045f, -.080f, .020f}, Rz(1.45f)} : Spot{Palm + V{-.040f, -.085f, Who == 1 ? .030f : .032f}, Rz(.3f + Turns) * Rx(Who == 0 ? .25f : 0.f)}); if (Who == 1) Smokes(false);
			if (Act == 2 && Who == 0) { const Spot Gl{Mix(Palm, B.On(Head, {-.03f, -.10f, 1.66f}), .36f + .05f * Swing(Clock * .33f)) + V{-.045f, -.020f, -.085f}, Upright({.35f, .12f, .92f}, {.93f, .10f, -.35f})}; G[1] = GripOn(1, Gl, {-.8f, .2f, -.7f}); Give(EHeld::Glass, Gl); C.A[1].Curl = 64.f; C.A[1].Thumb = 34.f; }
			else if (Act == 2) { const float K = Swing(Clock * .55f); G[1] = HandAt(1, Palm + (Who == 1 ? V{-.135f, -.085f, .105f + .012f * K} : V{-.150f, -.085f + .050f * K, .075f}), {.72f, -.45f, Who == 1 ? .15f : -.35f}, Who == 1 ? V{-.55f, -.65f, .45f} : V{-.25f, -.2f, .94f}, OutR); C.A[1].Curl = Who == 1 ? 30.f : 14.f; C.A[1].Thumb = 12.f; }
			else if (Who == 0) { const Spot Gl{M + V{-.115f, -.300f, -.190f}, Upright({.25f, -.55f, .8f}, {.9f, .2f, -.2f})}; G[1] = GripOn(1, Gl, {-.8f, .2f, -.7f}); Give(EHeld::Glass, Gl); C.A[1].Curl = 64.f; C.A[1].Thumb = 34.f; }
			return;
		}
		if (Who == 1) { Smokes(true); G[0] = HandAt(0, B.On(Pelvis, {.205f, -.050f, .985f}), {-.25f, -.50f, -.82f}, {.95f, -.25f, .1f}, {.75f, .8f, -.2f}); C.A[0].Curl = 30.f; } // one hand in the pocket of his jacket
		else if (Who == 2) for (int S = 0; S < 2; ++S) { const float K = S ? -1.f : 1.f; G[S] = HandAt(S, B.On(Spine2, {K * .088f, -.205f, 1.235f + K * .012f * Swing(Clock * .24f)}), {-K * .45f, -.10f, .88f}, {K * .45f, -.85f, .15f}, S ? OutR : OutL); C.A[S].Curl = 58.f; C.A[S].Thumb = 30.f; } // he holds both ends of the tape
	}
	Grip GripAtGun(float U) const { const GunShape& Sh = ShapeOf(GunKind); Grip G; const Grab& A = Sh.bLong ? Sh.L : Sh.R; G.At = Gun.At + Gun.Turn * (A.At * U); G.Turn = Gun.Turn * A.Turn; G.K = 1.f; G.Elbow = {.5f, .3f, -1.f}; return G; }
	static Grip MixGrip(const Grip& A, const Grip& B_, float K) { if (A.K <= .001f) { Grip R = B_; R.K *= K; return R; } if (B_.K <= .001f) { Grip R = A; R.K *= 1.f - K; return R; } Grip R; R.K = nrp::Mix(A.K, B_.K, K); R.At = Mix(A.At, B_.At, K); R.Turn = Slerp(A.Turn, B_.Turn, K); R.Elbow = Mix(A.Elbow, B_.Elbow, K); R.Turned = nrp::Mix(A.Turned, B_.Turned, K); return R; }
};

} // namespace nrp
