// People in Unreal, the part without Unreal in it: whom the picture shows, how finely, how often he moves, who sits in which car, and what falls off somebody.
#pragma once
#include "Game/NRGameFlow.h"
#include "Game/NRPeopleAct.h"
#include "Game/NRPeopleCity.h"
#include "Game/NRPeopleRooms.h"
#include "Game/NRPeopleRun.h"
#include "Game/NRTownStores.h"
#include "Game/NRPeopleLook.h"
#include "Game/NRScreenFilm.h"
#include <algorithm>
#include <map>
#include <vector>

namespace nrp {

constexpr int MostBodies = 36, MostTorches = 3, MostFlying = 4; // while he walks without a mask; with one 24 at most, the budget of Docs/UNREAL_GAME.md
constexpr float FarOff = 85.f, TooClose = .4f, ArmsOnly = 1.05f, MaskOff = 45.f;

struct Wish { nrg::Person P; float D = 0.f; bool bSeat = false, bDrives = false, bDucks = false; V Eye; float CarYaw = 0.f, Steer = 0.f; SitAt At; int Key() const { return bSeat ? 30000 + P.Id : P.Key(); } }; // somebody who should be seen. D: metres from the eye, less through a scope and more behind the back

class Bodies { // each body keeps its person as long as he is seen
public:
	struct One { int Key = -1; Mover Move; Clothes Dress; int Detail = 2; float Rest = 0.f, D = 0.f, ShownX = 0.f, ShownY = 0.f, ShownZ = 0.f; bool bUsed = false, bNew = false, bMoved = false, bDressed = false, bSeat = false, bTooClose = false, bNoTank = false; nrg::Person P; int Look = 0; };
	struct Loose { EPiece What = EPiece::Helmet; V At, Speed, Spin; Q Turn; float Age = 9.f, Floor = 0.f; }; // a helmet or a steel plate that has come off
	One All[MostBodies]; Loose Flying[MostFlying]; int Torch[MostTorches] = {-1, -1, -1};
	std::vector<Wish> Wishes;

	void Clear() { for (One& O : All) O = One(); for (Loose& L : Flying) L = Loose(); for (int& T : Torch) T = -1; TankGone.clear(); LastMine = 0; GuestHour = -1.f; Away.Clear(); }
	Runaways Away; // his partners, when the car is lost
	One* Find(int Key) { for (One& O : All) if (O.bUsed && O.Key == Key) return &O; return nullptr; }
	const One* Find(int Key) const { return const_cast<Bodies*>(this)->Find(Key); }

	float LineUp = 0.f, LineWho = 0.f, LineX = 0.f, LineY = 0.f, LineYaw = 0.f, LineAge = 0.f;
	void Step(const nrg::Moment& M) {
		Away.Step(M); Gather(M); Choose(M); Hear(M); const float Dt = M.WorldDt; int Turn = 0;
		for (One& O : All) { O.bMoved = false; if (!O.bUsed) continue; ++Turn; const Wish* W = nullptr; for (const Wish& X : Wishes) if (X.Key() == O.Key) { W = &X; break; } if (!W) continue; O.P = W->P; O.D = W->D; O.Rest += Dt; const float Every = O.D < 14.f ? 0.f : O.D < 35.f ? 1.f / 30.f : 1.f / 12.f;
			if (O.bNew || (Dt > 0.f && O.Rest >= Every - .002f)) { O.Move.Rounds = O.Detail == 0 ? 3 : O.Detail == 1 ? 1 : 0; const float T = std::min(O.Rest, .12f); if (W->At.How != ESit::No) O.Move.Sits(W->P, W->At, O.bNew ? .5f : T); else if (W->bSeat) O.Move.Seat(O.Key, W->P.Kind, W->Eye, W->CarYaw, W->Steer, W->bDrives, W->bDucks, O.bNew ? .5f : T); else O.Move.Step(W->P, O.bNew ? 0.f : T, M.View.Eye.X, M.View.Eye.Y, O.Dress.bHat && !O.Dress.WornCount); O.Rest = O.bNew ? .012f * float(Turn % 7) : 0.f; O.bMoved = true; O.bNew = false; O.ShownX = O.Move.X; O.ShownY = O.Move.Y; O.ShownZ = O.Move.Z; }
			else if (!W->bSeat && Dt > 0.f) { O.ShownX = W->P.X; O.ShownY = W->P.Y; } // between two moves he still goes on
			const V H = O.Move.World(O.Move.B.P[Head]); const nrt::Sight& E = M.View.Eye; const float Gap = std::hypot(H.X - E.X, H.Y - E.Y, H.Z - E.Z); const nr::Pt Front = nr::Heading(E.Yaw); O.bTooClose = Gap < TooClose || (Gap < ArmsOnly && (H.X - E.X) * Front.X + (H.Y - E.Y) * Front.Y < .3f * Gap) /* he stands beside or behind: only his arms would hang in the picture */ || nrs::Cinema::InTheWay(M, H.X, H.Y, O.P.Id == Mover::Himself); }
		for (Loose& L : Flying) if (L.Age < 8.f && Dt > 0.f) Fall(L, Dt);
		for (int& T : Torch) T = -1; std::vector<std::pair<float, int>> Lit; for (int I = 0; I < MostBodies; ++I) if (All[I].bUsed && All[I].Move.bTorchLit && !All[I].bSeat && All[I].D < 60.f) Lit.push_back({All[I].D, I}); std::sort(Lit.begin(), Lit.end()); for (size_t I = 0; I < Lit.size() && I < size_t(MostTorches); ++I) Torch[I] = Lit[I].second;
	}

private:
	City City_; std::map<int, bool> TankGone; int LastMine = 0; nrt::CafeDoor Cafe; float GuestHour = -1.f, ClerkGone = 0.f;

	/** The newsman on the square has no rule yet: as long as somebody else stands at his boards he serves them. */
	static bool Serves(const nrg::Moment& M, const nrg::Person& P) { for (const nrg::Person& R : M.S.People) if (R.bWalker && std::hypot(R.X - P.X, R.Y - P.Y) < 1.9f) return true; return false; }
	static V Seat(const nrg::CarPic& C, float Ahead, float Left, float Up) { const nr::Pt F = nr::Heading(C.Yaw); return {C.X + F.X * Ahead - F.Y * Left, C.Y + F.Y * Ahead + F.X * Left, (C.Front + C.Back) * .5f + C.Heave + Up}; }
	static bool LooksAway(const nrg::ScoreShow& S) { return S.Eyes <= 0.f && (int(S.State) < int(nr::EScoreState::Done) || S.T < 9.f); } // once it is done the rules leave the eyes as they were for minutes: nine seconds later he is back
	void Sit(const nrg::Moment& M, const nrg::CarPic& C, nr::EKind K, int Id, int Flags, int Place, float D) { // Place: 0 the wheel, 1 beside it, 2 and 3 behind
		const bool bTruck = C.Model == nr::EAuto::Truck; if (bTruck && Place > 1) return; Wish W; W.P.Id = Id; W.P.Kind = K; W.P.Look = Id == Mover::Himself ? Borrowed : 0; W.P.Flags = Flags & nr::FlagMasked; W.P.X = C.X; W.P.Y = C.Y; W.P.Yaw = C.Yaw; W.P.Pose = nr::EPose::Drive; W.bSeat = true; W.bDrives = Place == 0; W.bDucks = C.Has(nrg::CarDucks); W.CarYaw = C.Yaw; W.Steer = C.Steer; W.D = D;
		W.Eye = Seat(C, (Place < 2 ? -.12f : -1.02f) + (bTruck ? .07f : 0.f), Place == 0 || Place == 2 ? (bTruck ? .42f : .36f) : bTruck ? -.38f : -.36f, (Place < 2 ? 1.30f : 1.28f) + (bTruck ? .262f : 0.f) - (K == nr::EKind::Dot || K == nr::EKind::Woman ? .04f : 0.f)); (void)M; Wishes.push_back(W);
	}
	void Gather(const nrg::Moment& M) {
		Vest = int(M.S.Vest + .5f); Wishes.clear(); const nrt::Sight& E = M.View.Eye; const nr::Pt Look = nr::Heading(E.Yaw); const float Zoom = Clamp(.61f / std::tan(std::max(4.f, E.Up) * .5f * Deg), .8f, 4.f);
		const auto Far = [&](float X, float Y) { const float D = std::hypot(X - E.X, Y - E.Y); return D < 3.f ? D : D / Zoom * ((X - E.X) * Look.X + (Y - E.Y) * Look.Y < -.2f * D ? 1.6f : 1.f); };
		const auto Add = [&](const nrg::Person& P) { if (P.Pose == nr::EPose::Drive) return; const float D = Far(P.X, P.Y); if (D < FarOff) { Wish W; W.P = P; W.D = D; Wishes.push_back(W); } };
		if (!M.Extras.empty() && int(M.Game.Scene.Id) != int(nr::EScene::LastDoor)) { /* when the last door shuts the seats matter, so that one goes the usual way */ for (const nrg::Person& P : M.Extras) Add(P); return; }
		if (LineUp > 0.f) { // -nrlineup=10: only to look at. Everybody of the police stands so many metres before him, side by side
			static constexpr nr::EKind Ks[] = {nr::EKind::Patrolman, nr::EKind::Riot, nr::EKind::Gasser, nr::EKind::Lineman, nr::EKind::Marksman, nr::EKind::Bulldog}, Us[] = {nr::EKind::Dot, nr::EKind::Sal, nr::EKind::Augie, nr::EKind::Woman, nr::EKind::Man, nr::EKind::Patrolman}; /* -nrlinewho=1: the crew and people of the city, from the front and after 6 seconds from behind */ LineX = M.S.X; LineY = M.S.Y; LineYaw = M.S.Yaw; const nr::Pt F = nr::Heading(LineYaw);
			if (LineWho > 1.5f) { for (int I = 0; I < 4; ++I) { /* 2: he and his three, close together, for the photograph in the Comet */ static constexpr float Off[] = {-.96f, -.30f, .36f, 1.02f}, In[] = {.10f, -.06f, .04f, .14f}; nrg::Person P; P.Id = I == 1 ? 990 : 970 + I; P.Kind = I == 1 ? nr::EKind::Dot : I == 0 ? nr::EKind::Sal : I == 2 ? nr::EKind::Dot : nr::EKind::Augie; const float A = LineUp + In[I]; P.X = LineX + F.X * A + F.Y * Off[I]; P.Y = LineY + F.Y * A - F.X * Off[I]; P.Z = M.World.Ground(P.X, P.Y); P.Yaw = LineYaw + 3.1416f + Off[I] * .16f; P.PoseTime = LineAge; Add(P); } LineAge += M.WorldDt; return; }
			for (int I = 0; I < 6; ++I) { nrg::Person P; P.Id = 970 + I; P.Kind = LineWho > 0.f ? Us[I] : Ks[I]; const float Off = (float(I) - 2.5f) * .95f; P.X = LineX + F.X * LineUp + F.Y * Off; P.Y = LineY + F.Y * LineUp - F.X * Off; P.Z = M.World.Ground(P.X, P.Y); P.Yaw = LineYaw + 3.1416f + (std::fmod(LineAge, 12.f) < 6.f ? .25f : LineWho > 0.f ? 2.9f : 1.5f); P.PoseTime = LineAge; Add(P); } LineAge += M.WorldDt; return; }
		if (ShowHim != 0.f) { const nrg::State& S = M.S; nrg::Person P; P.Id = 990; P.Kind = nr::EKind::Dot; P.Look = Borrowed; const float A = M.View.Eye.Yaw; const nr::Pt Ahead = nr::Heading(A); P.X = S.X + Ahead.X * std::fabs(ShowHim); P.Y = S.Y + Ahead.Y * std::fabs(ShowHim); P.Z = S.Floor; P.Yaw = A + (ShowHim > 0.f ? 3.14159f : 0.f); P.PoseTime = M.Game.Time; P.Flags = S.Masked > 0.f ? nr::FlagMasked : 0; if (S.Masked > 0.f) { P.Gun = int(S.Gun); P.Pose = nr::EPose::Aim; } Add(P); }
		for (const nrg::Person& P : M.S.People) {
			if (M.S.Plan.Staff > 0.f && P.Id == 400 && !P.bWalker && std::hypot(P.X - M.S.X, P.Y - M.S.Y) < 9.f) { nrg::Person Q = P; Q.Flags |= Mover::ShowsDoor; if (Q.Pose == nr::EPose::Stand) Q.Yaw = std::atan2(-(M.S.X - P.X), M.S.Y - P.Y); Add(Q); continue; } // "staff only": he looks at him and shows him the door
			if (int(M.Game.Scene.Id) == int(nr::EScene::LastDoor) && !P.bWalker && P.Kind >= nr::EKind::Dot && P.Kind <= nr::EKind::Augie) continue;
			Add(P);
		} // between two jobs the rules have the crew at home, Job::CrewHome()
		if (nrg::EScreen(M.Game.Screen) == nrg::EScreen::Roam) City_.Step(M, Add, [&](const nrg::Person& P, const SitAt& At) { Wish W; W.P = P; W.At = At; W.D = Far(P.X, P.Y); Wishes.push_back(W); });
		for (int K = 0; K < nrt::StoreCount; ++K) if (nrt::StoreOpen(K, M.Game.Day.Hour) && (K < nrt::KnownStores || (M.World.Rules() && M.World.Rules()->W.Free({26.4f, -23.f})))) { // the stores of step 3 stand there once the map has their rooms. The men behind the counters of the three shops; they look at whoever stands before them
			const nr::Job* Map_ = K == 0 ? M.World.Rules() : nullptr; const nrt::Store& Q = Map_ && Map_->W.Free({-70.14f, -24.65f}) ? nrt::HardwareRoom : nrt::Stores[K]; const float DX = M.S.X - Q.X, DY = M.S.Y - Q.Y; nrg::Person P; P.Id = nrt::FirstKeeper + K; P.X = Q.X; P.Y = Q.Y; P.Z = Q.Z; P.PoseTime = M.Game.Day.Hour; P.Yaw = Q.Yaw;
			if (std::hypot(DX, DY) < 7.f) { const float To = std::remainder(std::atan2(-DX, DY) - Q.Yaw, 6.28319f); P.Yaw += std::clamp(To, -.6f, .6f); }
			if (K == nrt::TicketBox) { // she sells, looks up when he stands before her, or counts at the shelf behind her
				const int Does = nrt::TryBox >= 0 ? nrt::TryBox : nrt::BoxDoes(M.Game.Day.Hour) == 2 ? 2 : std::hypot(DX, DY) < 2.6f ? 1 : 0, Wait = nrt::TryQueue >= 0 ? nrt::TryQueue : nrt::TryBox == 0 ? 3 : Does == 2 ? 0 : nrt::BoxWaits(M.Game.Day.Hour); const bool bFright = M.S.Masked > 0.f && M.S.Gun >= 0.f && std::hypot(DX, DY) < 8.f;
				P.Yaw = Does == 2 ? 0.f : Does == 1 ? P.Yaw : Q.Yaw - (Wait ? .3f : 0.f); if (Does == 2) P.Y += .08f; if (bFright) P.Pose = nr::EPose::HandsUp; else if (Does != 1) P.Pose = nr::EPose::Use;
				for (int I = 0; I < Wait; ++I) { nrg::Person R; R.Id = nrt::BoxQueue + I; R.Kind = I == 1 ? nr::EKind::Woman : nr::EKind::Man; R.Look = 3 + I * 2 + int(M.Game.Day.Days); R.X = 14.55f + float(I) * 1.0f; R.Y = -1.02f - .10f * float(I); R.Z = M.World.Ground(R.X, R.Y); R.PoseTime = M.Game.Day.Hour; R.Yaw = std::atan2(R.X - (I ? 14.55f + float(I - 1) : Q.X), (I ? -1.02f : Q.Y) - R.Y) + .12f * std::sin(M.Game.Time * .3f + float(I) * 2.f); if (bFright) R.Pose = nr::EPose::HandsUp; Add(R); } }
			Add(P);
			if (K == 4) { const nrt::Store& B = nrt::RadioBoy; P.Id = nrt::FirstKeeper + nrt::StoreCount; P.X = B.X; P.Y = B.Y; P.Yaw = B.Yaw - (std::hypot(DX, DY) < 4.f && std::fmod(M.Game.Time, 9.f) < 3.f ? .5f : 0.f); Add(P); } }
		if (const float Off = std::hypot(M.S.X - CafeX, M.S.Y - CafeY - 1.5f); nrg::EScreen(M.Game.Screen) == nrg::EScreen::Roam && Off < 42.f) { // the cafe. Who sits there is settled when he comes near, so that nobody appears or goes before his eyes
			const float Hour = M.Game.Day.Hour; if (GuestHour < 0.f || Off > 36.f || !Cafe.bOpen) GuestHour = Hour; const int N = Cafe.Ask(Hour, M.S.X, M.S.Y) ? CafeGuests(GuestHour) : 0, Who = int(M.Game.Day.Days) * 5 + int(GuestHour / 3.f); const float Fright = M.S.Masked > 0.f && M.S.Gun >= 0.f && Off < 10.f ? 1.f : 0.f;
			for (int K = 0; K < N; ++K) { const CafeSeat& Q = CafeSeats[K]; Wish W; W.P.Id = FirstGuest + K; W.P.Kind = CafeKind(K, Who); W.P.Look = Who; W.P.X = CafeX + Q.X; W.P.Y = CafeY + Q.Y; W.P.Z = CafeFloor; W.P.Yaw = Q.bBack ? Pi : 0.f; W.P.PoseTime = Hour; const float G = Q.bBack ? 1.f : -1.f; W.At = {Q.bStool ? ESit::Stool : ESit::Bench, Q.Top, Q.Board, (Q.CupX - Q.X) * G, (Q.CupY - Q.Y) * G, Fright, !Q.bStool}; W.D = Far(W.P.X, W.P.Y); Wishes.push_back(W); }
			if (Cafe.bOpen) { const bool bAway = LooksAway(M.S.Drive.Scores[0]) && Fright <= 0.f; nrg::Person P; P.Id = Waitress; P.Kind = nr::EKind::Woman; P.X = CafeX + (bAway ? .12f : .30f); P.Y = CafeY + (bAway ? 3.18f : 2.98f); P.Z = CafeFloor; P.PoseTime = Hour; P.Yaw = bAway ? 0.f : Pi; if (Fright > 0.f) P.Pose = nr::EPose::HandsUp; else if (bAway) P.Pose = nr::EPose::Use; else if (Off < 7.f) { const float To = std::remainder(std::atan2(-(M.S.X - P.X), M.S.Y - P.Y) - Pi, 6.28319f); P.Yaw += std::clamp(To, -.6f, .6f); } Add(P); } }
		if (nrg::EScreen(M.Game.Screen) == nrg::EScreen::Roam) { // the hotel and the newsstands
			const float Hour = M.Game.Day.Hour; const bool bThreat = M.S.Masked > 0.f && M.S.Gun >= 0.f; const auto Towards = [&](float X, float Y, float Yaw, float Most) { return Yaw + std::clamp(std::remainder(std::atan2(-(M.S.X - X), M.S.Y - Y) - Yaw, 6.28319f), -Most, Most); };
			if (const float Off = std::hypot(M.S.X - HotelX, M.S.Y - HotelY - 2.f); Off < 42.f) {
				const float Fright = bThreat && Off < 10.f ? 1.f : 0.f, Goal = LooksAway(M.S.Drive.Scores[1]) ? ClerkLong() : 0.f, Was = ClerkGone; const bool bOut = Goal > 0.f; if (Fright <= 0.f) ClerkGone += std::clamp(Goal - ClerkGone, -ClerkPace * M.WorldDt, ClerkPace * M.WorldDt); if (Off > 38.f) ClerkGone = Goal;
				if (ClerkGone < ClerkLong() - .01f) { const Walked Q = ClerkAfter(ClerkGone, !bOut); nrg::Person P; P.Id = HotelClerk; P.Kind = nr::EKind::Man; P.X = HotelX + Q.At.X; P.Y = HotelY + Q.At.Y; P.Z = HotelFloor; P.PoseTime = Hour; P.Yaw = Q.Yaw; if (Fright > 0.f) { P.Pose = nr::EPose::HandsUp; P.Yaw = Towards(P.X, P.Y, Pi, 1.2f); } else if (ClerkGone != Was) { P.Pose = nr::EPose::Walk; P.Speed = ClerkPace; } else P.Yaw = Off < 8.f ? Towards(P.X, P.Y, Pi, .9f) : Pi; Add(P); }
				for (int K = 0; K < HotelGuests(Hour); ++K) { Wish W; W.P.Id = FirstReader + K; W.P.Kind = nr::EKind::Man; W.P.Look = int(M.Game.Day.Days); W.P.X = HotelX + Chairs[K].X; W.P.Y = HotelY + Chairs[K].Y; W.P.Z = HotelFloor; W.P.Yaw = Chairs[K].Yaw; W.P.PoseTime = Hour; W.At = {ESit::Armchair, .40f, .60f, 0.f, 0.f, Fright, false}; W.D = Far(W.P.X, W.P.Y); Wishes.push_back(W); } }
			if (nrt::TryNews >= 0 ? nrt::TryNews == 0 : NewsOpen(Hour)) for (int K = 0; K < 2; ++K) { const Newsstand& Q = Stands[K]; const nr::Pt F = nr::Heading(Q.Yaw); nrg::Person P; P.Id = FirstNewsman + K; P.Kind = nr::EKind::Man; P.X = Q.X + F.X * .13f; P.Y = Q.Y + F.Y * .13f; P.Z = .10f; P.PoseTime = Hour; P.Yaw = Q.Yaw + Pi; const float Off = std::hypot(M.S.X - P.X, M.S.Y - P.Y); if (Off > 45.f) continue;
				if (bThreat && Off < 10.f) P.Pose = nr::EPose::HandsUp; else if (K == 0 ? LooksAway(M.S.Drive.Scores[2]) : Serves(M, P)) { const nrg::Person* C = nullptr; float Best = 2.6f; for (const nrg::Person& R : M.S.People) if (R.bWalker) if (const float D = std::hypot(R.X - P.X, R.Y - P.Y); D < Best) { Best = D; C = &R; } P.Yaw += C ? std::clamp(std::remainder(std::atan2(-(C->X - P.X), C->Y - P.Y) - P.Yaw, 6.28319f), -1.f, 1.f) : .7f; } else if (Off < 7.f) P.Yaw = Towards(P.X, P.Y, P.Yaw, .8f); Add(P); } }
		if (M.Game.Scene.Id > 0.f) { // in a cinematic sequence he sees himself
			const nr::EScene Q = nr::EScene(int(M.Game.Scene.Id)); const int Mask = M.S.Masked > 0.f || Q == nr::EScene::MasksOn ? nr::FlagMasked : 0; const nrg::CarPic* C = M.S.Car(); if (Q == nr::EScene::LastDoor && !C) for (const nrg::CarPic& A : M.S.Cars) if (A.Id == 10599) { C = &A; break; } /* still a thing of the job */ if (C) Sit(M, *C, nr::EKind::Dot, Mover::Himself, Mask, 0, std::max(Far(C->X, C->Y), .8f));
			else { nrg::Person P; P.Id = Mover::Himself; P.Kind = nr::EKind::Dot; P.Look = Borrowed; P.X = M.S.X; P.Y = M.S.Y; P.Z = M.S.Floor; P.Yaw = M.Game.View.Yaw; P.PoseTime = M.Game.Scene.Time; P.Flags = Mask | (Q == nr::EScene::MasksOn && M.Game.Scene.Shot <= 0.f && M.Game.Scene.Time < 1.4f ? Mover::PutsMaskOn : 0); Wish W; W.P = P; W.D = std::min(Far(P.X, P.Y), 1.f); Wishes.push_back(W); }
		}
		// in the cars: the crew with the player or before they leave, and a driver in the cars close by
		const nr::Job* J = M.World.Rules(); if (const nrg::CarPic* C = M.S.Car()) LastMine = C->Id; const nrg::CarPic* Ours = nullptr; for (const nrg::CarPic& C : M.S.Cars) if (C.Id == 10599 || C.Id == 10598 || (LastMine && C.Id == LastMine)) { Ours = &C; if (C.Id == LastMine) break; }
		for (const Runaways::One& O : Away.All) if (O.Wait <= 0.f) Add(O.P);
		if (J && Ours && Ours->Tip == 0.f && !Away.bGone) for (int I = 0; I < 3; ++I) if (J->Crew[size_t(I)].Task == nr::EMate::InCar || int(M.Game.Scene.Id) == int(nr::EScene::LastDoor)) { // when the last door shuts all of them are in
			const float D = Far(Ours->X, Ours->Y); if (D < 40.f) Sit(M, *Ours, nr::EKind(int(nr::EKind::Dot) + I), 100 + I, M.S.Masked > 0.f ? nr::FlagMasked : 0, 1 + I, std::max(D, .8f)); }
		std::vector<std::pair<float, const nrg::CarPic*>> Near; for (const nrg::CarPic& C : M.S.Cars) if (C.By != nr::EDriver::None && C.By != nr::EDriver::Player && !C.Has(nrg::CarMine) && !C.Has(nrg::CarDead) && C.Tip == 0.f) { const float D = Far(C.X, C.Y); if (D < 26.f) Near.push_back({D, &C}); }
		std::sort(Near.begin(), Near.end(), [](const auto& A, const auto& B) { return A.first < B.first; }); for (size_t I = 0; I < Near.size() && I < 4; ++I) { const nrg::CarPic& C = *Near[I].second; const bool bLaw = C.By == nr::EDriver::Police; Sit(M, C, bLaw ? nr::EKind::Patrolman : (C.Id * 7) % 5 < 2 ? nr::EKind::Woman : nr::EKind::Man, 1000 + C.Id % 9000 * 2, 0, 0, Near[I].first + 6.f); if (bLaw && I < 2) Sit(M, C, nr::EKind::Patrolman, 1001 + C.Id % 9000 * 2, 0, 1, Near[I].first + 6.f); }
	}
	void Choose(const nrg::Moment& M) {
		const int Q_ = std::clamp(M.Opt.Quality, 0, 2); const bool bWalks = nrg::EScreen(M.Game.Screen) == nrg::EScreen::Roam && M.S.Masked <= 0.f; /* without a job there is room for more, measured with nr.Crowd on 2027-01-01 */ const size_t Most = nrt::TryCrowd >= 0 ? size_t(std::clamp(nrt::TryCrowd, 14, MostBodies)) : Q_ == 0 || M.Game.bRelief ? 14 : Q_ == 1 ? bWalks ? 30 : 20 : bWalks ? MostBodies : 24; const int Full = Q_ == 0 || M.Game.bRelief ? 4 : Q_ == 1 ? 6 : 8; const float One_ = Q_ == 0 ? 5.f : 7.f, Two = Q_ == 0 ? 14.f : 22.f;
		std::stable_sort(Wishes.begin(), Wishes.end(), [&](const Wish& A, const Wish& B) { return A.D * (Find(A.Key()) ? .92f : 1.f) < B.D * (Find(B.Key()) ? .92f : 1.f); }); if (Wishes.size() > Most) Wishes.resize(Most);
		for (One& O : All) if (O.bUsed) { bool bStays = false; for (const Wish& W : Wishes) bStays |= W.Key() == O.Key; if (!bStays) { O.bUsed = false; O.Key = -1; } }
		int Rank = 0; for (const Wish& W : Wishes) { One* O = Find(W.Key()); const int Look = (W.P.Flags & (nr::FlagMasked | nr::FlagBroken)) | int(W.P.Kind) << 8 | W.P.Look << 16 | (W.P.Id == Mover::Himself && !W.P.bWalker ? VestOn() << 24 : 0); const bool bTank = !W.bSeat && TankGone.count(W.Key());
			if (!O) { for (One& X : All) if (!X.bUsed) { O = &X; break; } if (!O) continue; const Clothes Now_ = DressOf(W.P, bTank); for (One& X : All) if (!X.bUsed && X.Dress.Figure == Now_.Figure && X.bDressed) { O = &X; break; } const Clothes Had = O->Dress; const int HadDetail = O->Detail; const bool bHad = O->bDressed; *O = One(); O->Dress = Had; O->Detail = bHad ? HadDetail : 2; O->bUsed = O->bNew = true; O->Key = W.Key(); O->Look = ~Look; }
			if (O->Look != Look || bTank != O->bNoTank) { O->Dress = DressOf(W.P, bTank); O->Move.Scale = O->Dress.Scale; O->Look = Look; O->bNoTank = bTank; O->bDressed = true; } O->bSeat = W.bSeat;
			const float Slack = 1.1f; const bool bFirst = O->bNew; int Want = W.D < One_ * (O->Detail == 0 && !bFirst ? Slack : 1.f) && Rank < Full ? 0 : W.D < Two * (O->Detail <= 1 && !bFirst ? Slack : 1.f) ? 1 : 2; if (W.bSeat) Want = std::max(Want, 1); O->Detail = Want; ++Rank; }
	}
	void Hear(const nrg::Moment& M) {
		using enum nr::EJobCue; for (const nrg::Event& E : M.Events) { if (E.From != nrg::EFrom::Job) continue; One* O = Find(E.Who); if (E.Is(TankBurst)) TankGone[E.Who] = true; if (!O || O->bSeat) continue; Mover& B = O->Move;
			if (E.Is(Shot)) { if (E.bFirst) B.Shot(); } else if (E.Is(CopTell) || E.Is(Glint)) B.Tell(); else if (E.Is(HitBody) || E.Is(HitHead) || E.Is(HitPlate) || E.Is(HitMate)) { float Dx = std::sin(O->P.Yaw), Dy = -std::cos(O->P.Yaw); if (E.bMine) { Dx = O->P.X - M.S.X; Dy = O->P.Y - M.S.Y; } const float L = std::max(.01f, std::hypot(Dx, Dy)); B.Hit(Dx / L, Dy / L, E.Is(HitHead) ? 1.2f : E.Is(HitPlate) ? .45f : .8f); }
			else if (E.Is(HelmetOff) || E.Is(PlateGone)) { Loose* L = &Flying[0]; for (Loose& X : Flying) if (X.Age > L->Age) L = &X; const bool bHat = E.Is(HelmetOff); const Spot S = B.B.Worn(bHat ? Head : Spine2); const float Dx = O->P.X - M.S.X, Dy = O->P.Y - M.S.Y, D = std::max(.1f, std::hypot(Dx, Dy)), T = std::fmod(float(E.Who) * .618f + float(E.Step) * .37f, 1.f) - .5f;
				L->What = bHat ? EPiece::Helmet : EPiece::Plate; const V Mid = bHat ? V{0.f, .012f, 1.76f} : V{0.f, -.13f, 1.22f}; L->Turn = Rz(B.Face) * S.Turn; L->At = B.World(S * Mid); L->Floor = B.Z; L->Speed = {Dx / D * 1.6f + Dy / D * T, Dy / D * 1.6f - Dx / D * T, bHat ? 3.1f : 1.0f}; L->Spin = {5.f + 5.f * T, 7.f * T, 3.f}; L->Age = 0.f; } }
	}
	static void Fall(Loose& L, float Dt) {
		L.Age += Dt; L.Speed.Z -= 9.8f * Dt; L.At += L.Speed * Dt; const float W = Len(L.Spin); if (W > .01f) L.Turn = About(L.Spin * (1.f / W), W * Dt) * L.Turn; const float Low = L.Floor + (L.What == EPiece::Helmet ? .085f : .06f);
		if (L.At.Z < Low) { L.At.Z = Low; const bool bRest = std::fabs(L.Speed.Z) < .8f; L.Speed = {L.Speed.X * .5f, L.Speed.Y * .5f, bRest ? 0.f : -L.Speed.Z * .34f}; L.Spin = L.Spin * (bRest ? 0.f : .45f); if (bRest) L.Speed = V(); }
	}
};

// where the origin of a loose piece lies when its middle is at L.At
inline V OriginOf(const Bodies::Loose& L) { return L.At - L.Turn * (L.What == EPiece::Helmet ? V{0.f, .012f, 1.76f} : V{0.f, -.13f, 1.22f}); }

} // namespace nrp
