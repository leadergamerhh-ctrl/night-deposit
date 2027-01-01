// Night Deposit core: how Dot, Sal and Augie think, move, shoot, carry and talk. Part of NRJob.h.
#pragma once

namespace nr {

inline void Job::Line(int I, ELine L, float Gap) { // one voice at a time; if the right person cannot speak, somebody else does
	if (SayIn > 0.f && Gap > 0.f) return; if (!Crew[I].Up()) { for (int K = 0; K < 3; ++K) if (Crew[K].Up()) { I = K; break; } if (!Crew[I].Up()) return; }
	SayIn = std::max(1.6f, Gap); Crew[I].NextSay = 1.6f; Say(EJobCue::CrewSays, Crew[I].Id, Crew[I].At, 1.6f, float(int(L)));
}
inline bool Job::LastOne(float Dt) { // true while it is not over yet
	if (bLastOne || T.LastWait <= 0.f || Bit.State == EDrill::None || !Loud() || !Me.bDown || Me.DownLeft <= 0.f) return false; int Who = -1; for (int I = 0; I < 3; ++I) if (Crew[I].Down() && Crew[I].DownLeft > 0.f && (Who < 0 || Crew[I].DownLeft > Crew[Who].DownLeft)) Who = I; if (Who < 0) return false;
	if ((LastFor += Dt) < T.LastWait) return true; bLastOne = true; Mate& M = Crew[Who]; M.Health = T.MateHealth * 0.5f; M.Armour = T.MateArmour; M.HurtAgo = 0.f; M.Task = EMate::Follow; M.NextThink = 0.f;
	for (Cop& C : Cops) if (Fights(C) && C.At.Dist(M.At) < 12.f) { C.Tell = 0.f; C.Shots = 0; C.FireIn = std::max(C.FireIn, T.LastBreath * Rng.In(0.7f, 1.3f)); } Say(EJobCue::MateUp, M.Id, M.At); Line(Who, ELine::BackAgain, 0.f); return true;
}
inline bool Job::Standing() const { // is anybody left who can go on, or will the police trade?
	if (!Me.bDown && !Me.bTaken) return true; for (int I = 0; I < 3; ++I) if (Crew[I].Up() && (!Me.bTaken || HomeIn > 0.f || (!bTradedMe && (TakenFor < T.TakenAlone || (Hostages() > 0 && !bCivHurt))))) return true;
	return (Me.bDown && Setup.Tricks & SecondWind && !bWind) || (Me.bTaken && HomeIn > 0.f);
}
inline bool Job::Doorway(Pt P) const {
	for (const Door& D : H.Map.Doors) if (D.At.Dist(P) < 0.95f) return true; return jobmap::FrontDoor.Dist(P) < 1.1f || jobmap::BackDoor.Dist(P) < 1.1f;
}
inline void Job::Order(EOrder O, Pt At) {
	if (Me.bTaken || Over() || Stage == EJobStage::Look) return;
	if (Stage == EJobStage::Quiet && !bCrewIn) { if (WatchmanUp()) { Line(1, ELine::StayBack, 0.f); return; } bCrewIn = true; for (Mate& M : Crew) M.Flags |= FlagMasked; Line(1, ELine::MasksOn, 0.f); }
	if (O == EOrder::TakeBag) { // one order, one pair of hands
		const LootBag* B = nullptr; for (const LootBag& Q : Bags) if (Q.By == -2 && !Q.bLoaded && Q.Fly <= 0.f) { bool bSent = false; for (const Mate& M : Crew) bSent |= M.Order == EOrder::TakeBag && M.Target == Q.Id && M.Up(); if (!bSent && (!B || Q.At.Dist(At) < B->At.Dist(At))) B = &Q; }
		if (!B) { Line(1, ELine::Behind, 0.f); return; } int Best = -1; float Low = 1e9f; for (int I = 0; I < 3; ++I) { const Mate& M = Crew[I]; if (!M.Up() || M.Bag || M.Order == EOrder::TakeBag || M.Task == EMate::Revive) continue; const float V = M.At.Dist(B->At) - (I == 1 ? 4.f : 0.f) + (I == 2 && Bit.State == EDrill::Jammed ? 8.f : 0.f); if (V < Low) { Low = V; Best = I; } }
		if (Best >= 0) { Mate& M = Crew[Best]; M.Order = O; M.Target = B->Id; M.NextThink = 0.f; Line(Best, ELine::GotBag, 0.f); } return;
	}
	if (O == EOrder::Car && Loud() && Car != ECarState::Here) CallCar();
	if (O == EOrder::Revive) { for (Mate& M : Crew) M.NextThink = 0.f; return; }
	int Nearest = -1; for (int I = 0; I < 3; ++I) if (Crew[I].Up() && (Nearest < 0 || Crew[I].At.Dist(At) < Crew[Nearest].At.Dist(At))) Nearest = I;
	for (int I = 0; I < 3; ++I) { Mate& M = Crew[I]; if (!M.Up() || (M.Order == EOrder::TakeBag && O != EOrder::Car)) continue; M.Order = O; M.NextThink = 0.f; M.NextPath = 0.f; if (O == EOrder::Hold) M.OrderAt = W.Nearest(At + Pt{0.9f * float(I == 1) - 0.9f * float(I == 2), 0.7f * float(I > 0)}); }
	if (Nearest >= 0) Line(Nearest, O == EOrder::Follow ? ELine::Following : O == EOrder::Hold ? ELine::Holding : ELine::LetsGo, 0.f);
}
inline Pt Job::FollowSpot(int I) const { // near the player, out of his line of fire, out of doorways, not in each other's pockets
	const Mate& M = Crew[I]; const Pt F = Heading(Me.Yaw); Pt Best = M.At; float Low = 1e9f;
	const auto Try = [&](Pt P, float Extra) {
		const float D = P.Dist(Me.At); if (D < 1.2f || !W.Free(P)) return; const Pt N = Norm(P - Me.At); const float Ahead = N.X * F.X + N.Y * F.Y;
		float V = std::fabs(D - 2.4f) + 0.25f * P.Dist(M.At) + Extra + (Ahead > 0.75f ? 5.f : 0.f) + (Doorway(P) ? 6.f : 0.f); if (V >= Low) return;
		for (int K = 0; K < 3; ++K) if (K != I && Crew[K].Up() && Crew[K].Slot.Dist(P) < 1.3f) V += 4.f; for (const Puff& G : Gas) if (G.At.Dist(P) < G.Radius + 0.7f) V += 10.f; if (V >= Low) return;
		if (W.Reach(Me.At, 1.5f, P, 1.4f) < 0.99f) V += 4.f; if (V < Low) { Low = V; Best = P; } };
	for (int K = 0; K < 14; ++K) { const float A = 0.4488f * float(K) + float(I); Try(Me.At + Pt{std::cos(A), std::sin(A)} * (K % 2 ? 1.7f : 2.7f), 0.f); }
	int N = 0; for (const Spot& S : W.Cover()) if (S.At.Dist(Me.At) < 6.5f && N++ < 14) Try(S.At, -1.2f);
	return Best;
}
inline void Job::ThinkMate(int I) {
	Mate& M = Crew[I]; const GunDef& G = Guns[M.Gun]; const bool bLoud_ = Loud();
	// eyes
	int Best = -1; float Low = 1e9f; if (bLoud_) for (Cop& C : Cops) if (Fights(C) && !Siege.Truce(*this, C, I + 1)) { const float D = C.At.Dist(M.At); if (D > (I == 0 ? 60.f : G.Far)) continue;
		float V = D - (C.Id == M.Helps ? 3.f : 0.f) - 2.f * float(CopDefs[int(C.Kind)].Threat) + (C.Kind == EKind::Marksman ? (I == 0 ? -40.f : 20.f) : Special(C.Kind) && D < 25.f ? -20.f : 0.f) - (C.Tell > 0.f && C.Target == 0 ? 3.f : 0.f); if (V >= Low || !W.Sees(M.At, 1.6f, C.At, C.Z + C.Tall() - 0.2f)) continue; Low = V; Best = C.Id; C.Flags |= FlagSeen; }
	if (Best != M.Helps) { if (M.Helps < 0 || M.React > 0.3f) M.React = T.MateReact * Rng.In(0.7f, 1.4f) * (Twist.Ready(*this) ? 0.6f : 1.f); else M.React = 0.25f; M.Helps = Best; if (Best >= 0) for (const Cop& C : Cops) if (C.Id == Best) { const ELine L = C.Kind == EKind::Riot ? ELine::SeeRiot : C.Kind == EKind::Bulldog ? ELine::SeeBulldog : C.Kind == EKind::Gasser ? ELine::SeeGasser : C.Kind == EKind::Lineman ? ELine::SeeLineman : C.Kind == EKind::Marksman ? ELine::SeeMarksman : ELine::Count; if (L != ELine::Count) Line(I, L, 5.f); } }
	// hands
	const auto Free_ = [&](int K) { const Mate& Q = Crew[K]; return Q.Up() && Q.Task != EMate::InCar && !(Q.Task == EMate::Revive && Q.Stuck > 3.f); };
	const auto Mine = [&](Pt At, int Not) { for (int K = 0; K < 3; ++K) if (K != I && K != Not && Free_(K) && Crew[K].At.Dist(At) + (Crew[K].Bag ? 3.f : 0.f) + 0.01f * float(K) < M.At.Dist(At) + (M.Bag ? 3.f : 0.f) + 0.01f * float(I)) return false; return true; };
	const auto Go = [&](EMate Task, Pt At) { M.Task = Task; if (M.Goal.Dist(At) > 0.6f || M.NextPath <= -4.f) { M.Goal = At; M.NextPath = 0.f; M.Path.clear(); } };
	const auto Hands = [&] { if (LootBag* B = M.Bag ? FindBag(M.Bag) : nullptr) { B->By = -2; B->At = M.At; Say(EJobCue::BagLands, B->Id, B->At, 0.1f, float(int(B->Kind))); } M.Bag = 0; };
	if (Me.bDown && !Me.bTaken && Mine(Me.At, -1)) { Hands(); if (M.Task != EMate::Revive) Line(I, ELine::ComingForYou, 0.f); M.Target = -1; Go(EMate::Revive, Me.At); return; }
	for (int K = 0; K < 3; ++K) if (K != I && Crew[K].Down() && Mine(Crew[K].At, K)) { Hands(); M.Target = 100 + K; Go(EMate::Revive, Crew[K].At); return; }
	if (M.Task == EMate::Revive) { M.Task = EMate::Follow; M.ReviveFor = 0.f; M.NextPath = 0.f; }
	if (Car == ECarState::Here && (Me.bInCar || M.Order == EOrder::Car)) { Go(EMate::ToCar, CarAt + Norm(M.At - CarAt) * 1.9f); return; }
	if (I == 2 && Bit.State == EDrill::Jammed) { Go(EMate::Fix, ToPt(pawnshop::SafeStand)); return; }
	if (I == 2 && !H.Map.Power[2] && bLoud_ && !H.bSafeOpened && Bit.State == EDrill::NoPower && Bit.Fixed < -7.f) { Go(EMate::Fix, H.Map.Fuse()); return; }
	if (Twist.Helper == I) { Go(EMate::Fix, W.Nearest(Twist.Hand(M.At) + Norm(M.At - Twist.Hand(M.At)) * 0.5f)); return; }
	if (M.Bag) { if (Car == ECarState::Here) { Go(EMate::Load, CarAt + Norm(M.At - CarAt) * 1.8f); return; } if (Loud()) { Go(EMate::Load, W.Nearest(Pile() + Pt{0.5f * float(I - 1), 0.f})); return; } }
	else if (M.Order == EOrder::TakeBag) { const LootBag* B = FindBag(M.Target); if (B && B->By == -2 && !B->bLoaded) { Go(EMate::Fetch, B->At); return; } M.Order = EOrder::Follow; }
	else if (Loud() && I > 0 && M.Order == EOrder::Follow && M.Helps < 0 && !Me.bInCar) { bool bNear_ = false; for (const Cop& C : Cops) bNear_ |= Fights(C) && C.Z < 1.f && C.At.Dist(M.At) < 15.f && (C.Flags & FlagSeen || C.At.Dist(M.At) < 6.f); // a quiet moment: move the bags without being told
		if (!bNear_) { const LootBag* Best_ = nullptr; float Far = 1e9f; for (const LootBag& B : Bags) if (B.By == -2 && !B.bLoaded && B.Fly <= 0.f && B.At.Dist(Me.At) < 16.f && (Car == ECarState::Here || B.At.Dist(Pile()) > 2.6f)) { bool bT = false; for (int K = 0; K < 3; ++K) bT |= K != I && Crew[K].Up() && Crew[K].Target == B.Id && Crew[K].Task == EMate::Fetch; if (!bT && B.At.Dist(M.At) < Far) { Far = B.At.Dist(M.At); Best_ = &B; } } if (Best_) { M.Target = Best_->Id; Go(EMate::Fetch, Best_->At); return; } } }
	else if (Stage == EJobStage::Quiet && CarHere()) for (const LootBag& B : Bags) if (B.By == -2 && !B.bLoaded && B.Fly <= 0.f && !W.Inside(B.At) && Mine(B.At, -1)) { M.Order = EOrder::TakeBag; M.Target = B.Id; Go(EMate::Fetch, B.At); return; } // whatever you leave outside the back door gets loaded
	if (Stage == EJobStage::Quiet && !bCrewIn) { M.Task = EMate::Outside; if (M.At.Dist(M.Slot) > 1.f) Go(EMate::Outside, M.Slot); return; }
	if (M.Order == EOrder::Hold) { bool bGas = false; for (const Puff& P : Gas) bGas |= P.At.Dist(M.OrderAt) < P.Radius + 0.4f; if (!bGas) { Go(EMate::Hold, M.OrderAt); return; } }
	bool bMoved = M.Slot.Dist(Me.At) > 4.6f || M.Slot.Dist(Me.At) < 1.f || Doorway(M.Slot) || (M.Task != EMate::Follow && M.Task != EMate::Hold); for (const Puff& P : Gas) bMoved |= P.At.Dist(M.Slot) < P.Radius + 0.3f;
	const Pt F = Heading(Me.Yaw), N = Norm(M.At - Me.At); if (Me.bAiming && M.At.Dist(Me.At) < 7.f && N.X * F.X + N.Y * F.Y > 0.97f) bMoved = true;
	if (bMoved) M.Slot = FollowSpot(I); Go(EMate::Follow, M.Slot);
}
inline void Job::MateFire(int I, float Dt) {
	Mate& M = Crew[I]; const GunDef& G = Guns[M.Gun]; M.FireIn -= Dt; M.React -= Dt; M.AimPitch = 0.f;
	if (M.Reload > 0.f) { if ((M.Reload -= Dt) <= 0.f) M.Mag = G.Magazine; return; }
	if (M.Mag <= 0) { M.Reload = 2.4f; SetPose(M, EPose::Reload); return; }
	if (M.Helps < 0 || M.Task == EMate::Revive || M.Task == EMate::Fix || M.Task == EMate::ToCar) { if (M.Helps < 0 && M.Mag < (M.FireIn < -0.4f ? G.Magazine : G.Magazine / 2)) M.Reload = 2.4f; return; } // a moment of quiet is enough to fill the gun
	Cop* C = nullptr; for (Cop& Q : Cops) if (Q.Id == M.Helps && Fights(Q)) C = &Q; if (!C) { M.Helps = -1; return; }
	const Pt To = C->At - M.At; const float L = std::max(0.6f, Len(To)); const Pt N = To * (1.f / L); TurnTo(M, To, Dt * 7.f); M.AimPitch = std::atan2(C->Z - 0.3f, L); if (M.React > 0.f || M.FireIn > 0.f || N.X * M.Face.X + N.Y * M.Face.Y < 0.97f) return;
	if (SegmentDistance(Me.At, M.At, C->At) < 0.5f && !Me.bCrouched && Me.At.Dist(M.At) < L) { M.FireIn = 0.2f; if (!Me.bInCar) { M.Aside = 0.4f; M.AsideTo = M.At + Pt{N.Y, -N.X} * (I % 2 ? 1.f : -1.f); } return; } // never through the player
	const float E = T.MateError * (I == 0 ? 0.45f : 1.f) * (M.Speed > 1.f ? 1.6f : 1.f), Eye = 1.45f, Aim = C->Z + C->Tall() * 0.62f; const float Yaw = YawOf(N), Rise = (Aim - Eye) / L; const float A = Rng.In(0.f, 6.2832f), R = E * std::sqrt(-2.f * std::log(std::max(1e-4f, Rng.Unit()))) * 0.8f;
	for (int K = 0; K < G.Pellets; ++K) FireRay(Ray{M.At, Eye, Heading(Yaw + R * std::cos(A) + (G.Pellets > 1 ? Rng.In(-G.Spread, G.Spread) : 0.f)), Rise + R * std::sin(A) + (G.Pellets > 1 ? Rng.In(-G.Spread, G.Spread) : 0.f)}, M.Id, G.Body * T.MateDamage, G.Body * T.MateDamage * 1.6f, G, EGun(M.Gun));
	--M.Mag; SetPose(M, EPose::Fire); M.PoseTime = 0.f; Ears(M.At, G.Loud, I + 1); if (G.bAuto) { if (++M.Shots >= 5) { M.Shots = 0; M.FireIn = T.MateBurst * Rng.In(0.8f, 1.4f); } else M.FireIn = 0.1f; } else M.FireIn = (1.f / G.Rate + 0.35f + T.MateBurst * 0.5f) * Rng.In(0.8f, 1.3f);
}
inline void Job::StepMate(int I, float Dt) {
	Mate& M = Crew[I]; M.PoseTime += Dt; M.Last = M.At; M.Speed = 0.f; M.HurtAgo += Dt; M.NextPath -= Dt; M.NextSay -= Dt; M.Flags = (M.Flags & FlagMasked) | (M.Bag ? FlagBag : 0) | (M.NextSay > 0.f ? FlagSpeaking : 0);
	if (M.Task == EMate::Arrested || M.Task == EMate::InCar) { if (M.Task == EMate::InCar) SetPose(M, EPose::Drive); return; }
	if (M.Down()) { SetPose(M, EPose::Downed); if ((M.DownLeft -= Dt) <= 0.f) { M.Task = EMate::Arrested; Say(EJobCue::MateTaken, M.Id, M.At); for (int K = 0; K < 3; ++K) if (Crew[K].Up()) { Line(K, ELine::OneTaken, 0.f); break; } } return; }
	if (M.HurtAgo > 4.f) { M.Armour = std::min(T.MateArmour, M.Armour + 18.f * Dt); M.Health = std::min(T.MateHealth * 0.8f, std::max(M.Health, M.Health + 4.f * Dt)); }
	if (Stage == EJobStage::Look) { SetPose(M, EPose::Stand); return; }
	if ((M.NextThink -= Dt) <= 0.f) { M.NextThink = Rng.In(0.18f, 0.28f); ThinkMate(I); }
	if (Stage == EJobStage::Quiet && W.Inside(M.At)) for (const Guard& G : H.Guards) if (G.Up() && G.Task != ETask::Chase && G.At.Dist(M.At) < 8.f) { const Pt N = Norm(M.At - G.At); if (N.X * G.Face.X + N.Y * G.Face.Y > 0.4f && W.Sees(G.At, 1.62f, M.At, 1.5f)) { H.Raise(G.Id); break; } }
	if (Loud()) MateFire(I, Dt);
	const bool bBusy = M.Task == EMate::Revive || M.Task == EMate::Fix || M.Task == EMate::ToCar || M.Task == EMate::Load || M.Task == EMate::Fetch; const float Away = M.At.Dist(M.Goal);
	// work at arm's length
	if (M.Task == EMate::Revive) {
		const bool bMe = M.Target < 0; const Pt At = bMe ? Me.At : Crew[M.Target - 100].At; if (M.At.Dist(At) < 1.35f && (bMe ? Me.bDown : Crew[M.Target - 100].Down())) {
			M.Path.clear(); M.Goal = M.At; TurnTo(M, At - M.At, Dt * 8.f); SetPose(M, EPose::Revive); if (M.ReviveFor <= 0.f) Say(EJobCue::Reviving, M.Id, M.At, 0.6f, float(bMe ? 0 : M.Target)); M.ReviveFor += Dt; if (bMe) Me.ReviveFor = M.ReviveFor; else Crew[M.Target - 100].DownLeft += Dt;
			if (M.ReviveFor >= T.ReviveTime) { M.ReviveFor = 0.f; M.Task = EMate::Follow; M.NextThink = 0.f; if (bMe) { RaiseMe(T.ReviveHealth); Line(I, ELine::YouAreUp, 0.f); } else { Mate& Q = Crew[M.Target - 100]; Q.Health = T.MateHealth * 0.6f; Q.HurtAgo = 0.f; Q.Task = EMate::Follow; Q.NextThink = 0.f; Say(EJobCue::MateUp, Q.Id, Q.At); } } return; }
		if (bMe && M.ReviveFor > 0.f) Me.ReviveFor = 0.f; M.ReviveFor = 0.f; if (M.Goal.Dist(At) > 0.8f) { M.Goal = At; M.NextPath = 0.f; M.Path.clear(); }
	} else if (M.Task == EMate::Fix && Twist.Helper == I && M.At.Dist(Twist.Hand(M.At)) < 1.4f) {
		SetPose(M, EPose::Use); M.Path.clear(); TurnTo(M, Twist.Hand(M.At) - M.At, Dt * 8.f); if ((Twist.HelpFor += Dt) >= Twist.Work()) { Twist.Clear(*this, M.Id); M.Task = EMate::Follow; M.NextThink = 0.f; } return;
	} else if (M.Task == EMate::Fix && Away < 0.8f) {
		SetPose(M, EPose::Use); M.Path.clear(); M.UseFor += Dt; if (M.UseFor > (Bit.State == EDrill::Jammed ? T.FixTime : 0.8f)) { M.UseFor = 0.f; if (Bit.State == EDrill::Jammed && M.At.Dist(ToPt(pawnshop::SafeStand)) < 1.4f) { Bit.State = EDrill::Running; Say(EJobCue::DrillFixed, M.Id, M.At); Line(I, ELine::DrillFixed, 0.f); } else if (!H.Map.Power[2] && M.At.Dist(H.Map.Fuse()) < 1.4f) { H.Finish(EAct::Lever, 0); } M.Task = EMate::Follow; M.NextThink = 0.f; } return;
	} else if (M.Task == EMate::Fetch && !M.Bag) { if (LootBag* B = FindBag(M.Target)) if (B->By == -2 && !B->bLoaded && B->At.Dist(M.At) < 1.25f) { B->By = I; M.Bag = B->Id; M.NextThink = 0.f; Say(EJobCue::BagUp, M.Id, B->At, 0.4f, float(int(B->Kind))); }
	} else if (M.Task == EMate::Load && M.Bag) { if (Car != ECarState::Here && M.At.Dist(Pile()) < 1.4f) { if (LootBag* B = FindBag(M.Bag)) { B->By = -2; B->At = W.Nearest(Pile() + Pt{Rng.In(-0.7f, 0.7f), Rng.In(-0.5f, 0.5f)}); Say(EJobCue::BagLands, B->Id, B->At, 0.1f, float(int(B->Kind))); } M.Bag = 0; if (M.Order == EOrder::TakeBag) M.Order = EOrder::Follow; M.NextThink = 0.f; Line(I, ELine::PutItThere, 6.f); } else if (Car == ECarState::Here && M.At.Dist(CarAt) < T.LoadReach) if (LootBag* B = FindBag(M.Bag)) { B->By = -2; B->bLoaded = true; B->At = CarAt; M.Bag = 0; if (M.Order == EOrder::TakeBag) M.Order = EOrder::Follow; M.NextThink = 0.f; Say(EJobCue::BagLoaded, M.Id, CarAt, 0.8f, float(BagsLoaded())); if (BagsLoaded() == T.BagsNeeded) Line(I, ELine::EnoughToGo, 0.f); else Line(I, ELine::BagIn, 3.f); }
	} else if (M.Task == EMate::ToCar && Me.bInCar && Car == ECarState::Here && M.At.Dist(CarAt) < 3.3f) { if (M.Bag) if (LootBag* B = FindBag(M.Bag)) { B->By = -2; B->bLoaded = true; B->At = CarAt; M.Bag = 0; Say(EJobCue::BagLoaded, M.Id, CarAt, 0.8f, float(BagsLoaded())); } M.Task = EMate::InCar; M.At = CarAt; return; }
	if (M.Task != EMate::Fix) M.UseFor = 0.f;
	// feet
	if (M.Aside > 0.f && M.Task != EMate::Revive) { M.Aside -= Dt; const Pt D = M.AsideTo - M.At; if (Len(D) > 0.1f) M.At = W.Slide(M.At, Norm(D) * (2.6f * Dt)); M.Speed = M.At.Dist(M.Last) / Dt; if (M.Aside <= 0.f && M.Task == EMate::Follow) M.Slot = M.At; }
	else {
		if (M.Path.empty() && Away > (bBusy ? 0.5f : 0.7f) && M.NextPath <= 0.f) if (GetPath(M.At, M.Goal, M.Path)) { M.NextPath = 1.2f; if (M.Path.empty()) { M.Goal = M.At; M.Slot = M.At; } }
		const bool bFight = M.Helps >= 0 && M.React < 0.2f && !bBusy && M.At.Dist(Me.At) < 9.f;
		if (!M.Path.empty() && !bFight) {
			const LootBag* B = M.Bag ? FindBag(M.Bag) : nullptr; const float V = (Stage == EJobStage::Quiet ? 2.6f : Away > 6.f || M.Task == EMate::Revive || M.Task == EMate::ToCar ? 5.2f : 3.6f) * (B ? (I == 1 ? 0.95f * SkillCarry[SkillOf(1)] : T.BagSpeed[int(B->Kind)]) : 1.f); const Pt F = M.Face;
			const bool bIn = W.Inside(M.At); for (int K = 0; K < 2; ++K) { bool& bDoor = K ? W.bBackOpen : W.bShutterOpen; if (!bDoor && M.At.Dist(K ? jobmap::BackDoor : jobmap::FrontDoor) < 1.3f && W.Inside(M.Path.front()) != bIn) { bDoor = true; Say(EJobCue::DoorOpen, M.Id, K ? jobmap::BackDoor : jobmap::FrontDoor); } }
			WalkOn(M, M.Path, V, Dt); if (M.Helps >= 0 && !bBusy) M.Face = F;
			if (M.At.Dist(M.Last) < V * Dt * 0.2f) { if ((M.Stuck += Dt) > 1.2f) { M.Stuck = 0.f; M.Path.clear(); M.NextPath = 0.f; M.At = W.Nearest(M.At + Pt{Rng.In(-0.35f, 0.35f), Rng.In(-0.35f, 0.35f)}); } } else M.Stuck = std::max(0.f, M.Stuck - Dt);
		} else if (M.Helps < 0 && M.Path.empty() && !bBusy) TurnTo(M, (M.At - Me.At) + Heading(Me.Yaw) * 1.5f, Dt * 2.f); // look where the others do not
	}
	if (M.Reload > 0.f && M.Speed < 1.f) SetPose(M, EPose::Reload); else SetPose(M, M.Pose == EPose::Fire && M.PoseTime < 0.12f ? EPose::Fire : M.Bag ? (M.Speed > 0.2f ? EPose::CarryWalk : EPose::Stand) : M.Speed > 2.8f ? EPose::Run : M.Speed > 0.2f ? EPose::Walk : M.Helps >= 0 ? EPose::Aim : Loud() && M.HurtAgo < 3.f ? EPose::Crouch : EPose::Stand);
}
inline void Job::HurtMate(int I, float D, int By) {
	Mate& M = Crew[I]; if (!M.Up() || M.Task == EMate::InCar) return; D *= T.MateTaken; M.HurtAgo = 0.f; Say(EJobCue::HitMate, M.Id, M.At, 1.2f, D); (void)By;
	if (M.Armour > 0.f) { const float A = std::min(M.Armour, D); M.Armour -= A; D -= A; } M.Health -= D; if (M.Health <= 0.f) DropMate(I);
}
inline void Job::DropMate(int I) {
	Mate& M = Crew[I]; M.Health = 0.f; ++M.Downs; ++Result.MateDowns; M.DownLeft = M.Downs > T.MateDowns ? 0.01f : T.MateDownTime; M.Path.clear(); M.Helps = -1; M.ReviveFor = 0.f; if (LootBag* B = M.Bag ? FindBag(M.Bag) : nullptr) { B->By = -2; B->At = M.At; } M.Bag = 0; if (M.Order == EOrder::TakeBag) M.Order = EOrder::Follow;
	if (T.DownBreath > 0.f) for (Cop& C : Cops) if (Fights(C) && C.At.Dist(M.At) < T.DownNear) { C.Tell = 0.f; C.Shots = 0; C.FireIn = std::max(C.FireIn, T.DownBreath * Rng.In(0.7f, 1.3f)); } // they look who is still standing: a moment to get him up or to get away
	Say(EJobCue::MateDown, M.Id, M.At); SayIn = 0.f; Say(EJobCue::CrewSays, M.Id, M.At, 0.5f, float(int(ELine::NeedHelp)));
}

} // namespace nr
