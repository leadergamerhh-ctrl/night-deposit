// Night Deposit core: everything the player does in a job. Part of NRJob.h.
#pragma once

namespace nr {

// ---- legs ----
struct WalkWish { float X = 0.f, Y = 0.f, Yaw = 0.f; bool bRun = false, bRunNew = false, bLow = false, bLowNew = false, bAim = false, bHold = false; float Load = 1.f, Slow = 1.f; }; // Load: how much of his speed the bag leaves him, 1 without one. bHold: his hands are busy, he stands

inline Pt EyeOf(const Hero& M) { const Pt F = Heading(M.Yaw); return M.At + Pt{F.Y, -F.X} * M.Lean; } // where his eye is on the plan, leaning included
inline Pt Along(Pt V, Pt N, float Most) { const float D = V.X * N.X + V.Y * N.Y; return D > 0.f ? V - N * std::min(D, Most) : V; } // V without what it has along N
inline void StepLegs(Hero& M, const World& W, const MoveTune& T, const WalkWish& I) {
	Motion& G = M.Go; constexpr float H = Motion::Step; const bool bSense = ++G.Ticks % 4 == 0; // looking around costs more than walking: 60 times a second
	const auto Less = [](float& V) { V = std::max(0.f, V - Motion::Step); }; const auto Toward = [](float A, float B, float S) { return A < B ? std::min(B, A + S) : std::max(B, A - S); };
	Less(G.SlideWait); Less(G.NoRun); Less(G.Slow); G.Land = std::max(0.f, G.Land - H * 3.f); if (!M.bAir) G.RanAgo += H; G.Was = G.Pos; G.ZWas = G.Z; G.EyeWas = G.Eye; G.SideWas = G.Side;
	const Pt F = Heading(I.Yaw), R{F.Y, -F.X}; const float Stick = std::min(1.f, std::hypot(I.X, I.Y)); const bool bGo = Stick > 0.05f && !I.bHold, bBag = I.Load < 0.999f, bDown = M.bDown; const Pt Dir = bGo ? Norm(F * I.Y + R * I.X) : Pt{};
	const auto Eyes = [&](float To) { const float D = To - G.Eye, S = std::max(std::fabs(D) * (D < 0.f ? T.EyeFall : T.EyeRise), 0.5f) * H; G.Eye = Toward(G.Eye, To, S); };

	if (G.Climbing()) { // over it: hands on top, the body follows, down on the other side
		G.ClimbFor += H; const float K = std::min(1.f, G.ClimbFor / G.ClimbAll), S = K * K * (3.f - 2.f * K) + G.In * K * (1.f - K) * (1.f - K) - G.Out * K * K * (1.f - K); const auto Soft = [](float A) { A = std::clamp(A, 0.f, 1.f); return A * A * (3.f - 2.f * A); };
		G.Pos = G.From + (G.To - G.From) * std::clamp(S, 0.f, 1.f); G.Z = G.Z0 + (G.Top - G.Z0) * Soft(K / 0.45f) + (G.Z1 - G.Top) * Soft((K - 0.6f) / 0.4f); G.Real = G.Pos.Dist(G.Was) / H; G.Side = Toward(G.Side, 0.f, T.Lean / T.LeanTime * H); M.V = (G.Pos - G.Was) * (1.f / H);
		const float Mid = std::max(G.Z0 + 1.5f, G.Top + T.EyeClimb), Look = G.Eye0 + (Mid - G.Eye0) * Soft(K / 0.55f) + (G.Z1 + T.EyeLand - Mid) * Soft((K - 0.5f) / 0.5f); G.Eye = std::max(0.6f, Look - G.Z); // the head goes level, it does not follow the feet
		if (K >= 1.f) { G.ClimbFor = 0.f; const Pt D = Norm(G.To - G.From); if (W.Fits(G.To, G.Z1, T.EyeLow + T.Crown)) { G.Pos = G.To; G.Z = G.Z1; M.V = D * (G.Out * G.To.Dist(G.From) / G.ClimbAll); G.RanAgo = 0.f; } else { G.Pos = G.From; G.Z = G.Z0; M.V = {}; } G.Land = std::max(G.Land, 0.25f); }
		return;
	}

	// feet
	const float Ground = W.Floor(G.Pos, G.Z);
	if (!M.bAir) { if (Ground < G.Z - T.StepDown) { M.bAir = true; M.Up = 0.f; G.AirFor = 0.f; G.Peak = G.Z; } else G.Z = Ground; }
	if (M.bAir) {
		G.AirFor += H; M.Up = std::max(-T.FallMost, M.Up - T.Gravity * H); G.Z += M.Up * H;
		if (G.Z <= Ground) { G.Z = Ground; M.bAir = false; M.Up = 0.f; if (const float Fall = G.Peak - Ground; Fall > 0.25f) { const float K = std::clamp((Fall - T.LandSoft) / (T.LandHard - T.LandSoft), 0.f, 1.f); G.Did |= Motion::Landed; G.Fell = Fall; G.Land = std::clamp(Fall / T.LandHard, 0.2f, 1.f); M.V = M.V * (1.f - 0.8f * K); G.Slow = 0.45f * K; } }
	}
	const bool bFeet = !M.bAir || G.AirFor < T.Coyote; const float Speed = Len(M.V);

	// what he wants: the key pressed last wins between crouching and running. Crouch pressed in the air is kept until he lands
	if (G.CrouchSoon > 0.f && !M.bAir) { G.CrouchSoon -= H; if (G.CrouchSoon <= 0.f && I.bLow) G.bLowWins = true; } if (!I.bLow) G.bLowWins = false;
	const bool bUp = !G.bLow || W.Fits(G.Pos, G.Z, T.Eye + T.Crown);
	G.bRun = I.bRun && bGo && I.Y > 0.3f && Stick > 0.6f && !bBag && !I.bAim && !bDown && !G.bWinded && !G.bLowWins && G.NoRun <= 0.f && bUp && !G.Sliding();
	if (G.bRun && Speed >= T.SlideMin) G.RanAgo = 0.f;
	if (G.CrouchSoon > 0.f && !M.bAir && G.RanAgo < T.Coyote && Speed >= T.SlideMin * 0.9f && G.SlideWait <= 0.f && !bBag && !bDown) {
		G.CrouchSoon = 0.f; G.Did |= Motion::Slid; G.SlideDir = Norm(M.V); G.SlideV = std::max(T.SlideFrom, Speed); G.SlideLeft = G.SlideAll = T.SlideTime * (W.Wet(G.Pos) ? T.SlideWet : 1.f); G.bRun = false; if (I.bLow) G.bLowWins = true;
	}
	// posture
	const bool bLow = bDown || G.Sliding() || G.CrouchSoon > 0.f || (I.bLow && !G.bRun); if (bLow) { G.bLow = true; G.bWaits = false; } else if (G.bLow) { if (bUp) { G.bLow = false; if (G.bWaits) G.Did |= Motion::StoodUp; G.bWaits = false; } else G.bWaits = true; }
	Eyes(bDown ? T.EyeDown : G.Sliding() ? T.EyeSlide : !G.bLow ? T.Eye : G.bPop ? T.EyePop : T.EyeLow);
	const float Low = G.Posture(T.Eye, T.EyeLow), Tall = (G.Sliding() ? T.EyeSlide : G.bLow ? std::min(G.Eye, T.Eye) : T.Eye) + T.Crown;
	if (G.Sliding() && G.Eye > T.EyeSlide + 0.02f && !W.Fits(G.Pos + G.SlideDir * 0.25f, G.Z, G.Eye + T.Crown) && W.Fits(G.Pos + G.SlideDir * 0.25f, G.Z, T.EyeSlide + T.Crown)) Eyes(T.EyeSlide), Eyes(T.EyeSlide), Eyes(T.EyeSlide); // the head goes down in time for a low roof

	// speed
	if (G.Sliding()) {
		G.SlideLeft -= H * std::clamp(1.f + 2.f * G.Grade + (I.Y < -0.3f ? 2.f : 0.f), 0.4f, 4.f); const float K = std::max(0.f, G.SlideLeft / G.SlideAll), A = std::clamp(WrapAngle(YawOf(bGo ? Dir : G.SlideDir) - YawOf(G.SlideDir)), -T.SlideTurn * H, T.SlideTurn * H);
		G.SlideDir = Heading(YawOf(G.SlideDir) + (I.Y > 0.f ? A : 0.f)); M.V = G.SlideDir * (T.SlideTo + (G.SlideV - T.SlideTo) * K); if (G.SlideLeft <= 0.f || M.bAir) { G.SlideLeft = 0.f; G.SlideWait = T.SlideWait; }
	} else {
		const float Y = Stick > 0.f ? I.Y / std::hypot(I.X, I.Y) : 0.f, Way = Y > 0.f ? T.Side + (1.f - T.Side) * Y * Y : T.Side + (T.Back - T.Side) * Y * Y, Stand = G.bRun ? T.Sprint : (T.Walk + (T.AimWalk - T.Walk) * G.Aim), Down = G.bRun ? T.Sprint : T.Sneak + (T.AimSneak - T.Sneak) * G.Aim;
		const float Top = (bDown ? T.Crawl : Stand + (Down - Stand) * Low) * (G.bRun ? 1.f : Way) * I.Load * I.Slow * (G.Slow > 0.f ? 0.5f : 1.f) * (1.f - std::clamp(G.Grade * 0.4f, -0.08f, 0.35f)), Want = bGo ? Top * Stick : 0.f, Heft = 0.4f + 0.6f * I.Load;
		if (M.bAir) { if (bGo) { const float A = M.V.X * Dir.X + M.V.Y * Dir.Y, S = std::min(T.Air * H, std::max(0.f, std::max(Want, 1.f) - A)); const float Was = Len(M.V); M.V = M.V + Dir * S; if (const float L = Len(M.V); L > std::max(Was, Want)) M.V = M.V * (std::max(Was, Want) / L); } }
		else if (Want < 0.05f) { const float S = Toward(Speed, 0.f, (Speed > T.Walk ? T.StopRun : T.Stop) * Heft * (I.bHold ? 1.6f : 1.f) * H); M.V = S < 0.02f ? Pt{} : M.V * (S / Speed); }
		else {
			if (const float Kick = std::min(T.Kick * Heft, Want); Speed < Kick) M.V = Dir * Kick;
			float A = M.V.X * Dir.X + M.V.Y * Dir.Y; Pt P = M.V - Dir * A; const float L = Len(P), Q = A / std::max(Want, 0.1f);
			A = Toward(A, Want, H * Heft * (A < 0.f ? T.Stop : A > Want ? (A > T.Walk ? T.StopRun : T.Stop) : (A > T.Walk ? T.PushRun : T.Push) * (1.f - T.Ease * Q * Q)));
			if (L > 1e-4f) { const float Q2 = std::max(0.f, L - (Speed > T.Walk * 1.05f ? T.TurnRun : T.Turn) * Heft * H); if (A > 0.4f * Speed) A = std::max(A, std::min(Want, std::sqrt(std::max(0.f, Speed * Speed - Q2 * Q2)))); P = P * (Q2 / L); } // a bend costs grip, not speed
			M.V = Dir * A + P;
		}
	}

	// the step itself
	const Pt By = M.V * H + Pt{Dir.Y, -Dir.X} * (G.Nudge * H); const float B = Len(By); Pt Q = W.Past(G.Pos, B > 1e-7f ? W.Walk(G.Pos, By, G.Z, Tall) : G.Pos, G.Z, Tall, H, G.Thin > 0.f ? 0.12f : World::Body);
	if (G.bLow && !G.Sliding() && !M.bAir && W.Floor(Q, G.Z) < G.Z - T.EdgeSafe) { const Pt X = G.Pos + Pt{By.X, 0.f}, Y = G.Pos + Pt{0.f, By.Y}; const auto Safe = [&](Pt P) { return W.Floor(P, G.Z) >= G.Z - T.EdgeSafe && W.Fits(P, G.Z, Tall); }; Q = Safe(X) ? X : Safe(Y) ? Y : G.Pos; }
	const Pt Got = Q - G.Pos, Lost = By - Got; G.Pos = Q; G.Real = std::min(Len(Got) / H, std::max(Speed, B / H)); if (G.Nudge == 0.f) if (const float L = Len(Lost); L > 0.02f * B && L > 1e-6f) M.V = Along(M.V, Lost * (1.f / L), L / H);
	G.Held = bGo && G.Real < 0.35f * T.Walk * Stick ? G.Held + H : 0.f; if (G.Thin > 0.f ? !W.Rolled(G.Pos, G.Z, Tall, World::Body + 0.02f) : G.Held > 1.f && std::fmod(G.Held, 0.5f) < H && W.Rolled(G.Pos, G.Z, Tall, World::Body + 0.08f) && W.Penned(G.Pos, G.Z, Tall)) G.Thin = G.Thin > 0.f ? 0.f : 1.f; if (G.Sliding() && G.Real < 1.5f) { G.SlideLeft = 0.f; G.SlideWait = T.SlideWait; } // Thin: shut in by cars in the road he turns sideways and squeezes out
	const bool bTires = G.bRun && G.Real > T.Walk; M.Stamina = std::clamp(M.Stamina + H * (bTires ? -T.Tire : T.Rest), 0.f, 1.f); if (M.Stamina <= 0.f) G.bWinded = true; else if (M.Stamina > T.Winded) G.bWinded = false;
	if (!M.bAir && !G.Sliding()) G.Stride = std::fmod(G.Stride + G.Real * H / (0.9f + 0.4f * G.Real), 1.f); if (!std::isfinite(G.Stride)) G.Stride = 0.f;

	if (bSense) {
		constexpr float S = H * 4.f; G.Nudge = 0.f;
		// a shoulder that would catch on a door frame or a corner is steered past it
		if (bGo && !M.bAir && !G.Sliding() && !I.bAim) { const float Far = 0.06f + 0.11f * Speed, Most = G.bRun ? T.CornerRun : T.Corner; if (const Pt A{Dir.Y, -Dir.X}; !W.Fits(G.Pos + Dir * Far, G.Z, Tall)) for (float D = 0.03f; D <= Most && G.Nudge == 0.f; D += 0.03f) for (float E : {D, -D}) if (W.Fits(G.Pos + A * E, G.Z, Tall) && W.Fits(G.Pos + A * E + Dir * Far, G.Z, Tall) && W.Fits(G.Pos + A * E + Dir * (Far + 0.3f), G.Z, Tall)) { G.Nudge = E > 0.f ? T.CornerPush : -T.CornerPush; break; } }
		if (const float U = 0.2f; G.Real > 0.3f && !M.bAir) { const Pt N = Norm(M.V); const float A = W.Floor(G.Pos + N * U, G.Z), C = W.Floor(G.Pos - N * U, G.Z), D = (A - C) / (2.f * U); G.Grade += ((std::fabs(D) < 1.f ? D : 0.f) - G.Grade) * 0.2f; } else G.Grade *= 0.8f;
		// climbing: hold sprint and push against something low. The time counts from just before he touches it, so a runner goes over without stopping
		if (I.bRun && bGo && I.Y > 0.5f && !G.bLowWins && !bDown && bFeet && !G.Sliding() && !I.bAim) {
			const float Reach = T.ClimbReach + Speed * T.ClimbHold; World::Vault O = W.Over(G.Pos, Dir, G.Z, Reach, T.ClimbMost); const Pt Aside{Dir.Y, -Dir.X};
			for (float D : {0.16f, -0.16f}) if (!O.bOk && G.Held > 0.f && W.Fits(G.Pos + Aside * D, G.Z, Tall)) O = W.Over(G.Pos + Aside * D, Dir, G.Z, Reach, T.ClimbMost); // half beside it: he helps himself
			G.PushFor = O.bOk ? G.PushFor + S : 0.f;
			if (O.bOk && G.PushFor >= T.ClimbHold) {
				if (!O.bOnto && Speed > T.SlideMin) for (int K = 0; K < 12 && O.To.Dist(G.Pos) < T.ClimbFar; ++K) { const Pt P = O.To + Dir * 0.05f; if (!W.Fits(P, O.Floor, T.EyeLow + T.Crown) || std::fabs(W.Floor(P, O.Floor) - O.Floor) > 0.01f) break; O.To = P; } // a runner lands further out and keeps his speed
				const float D = G.Pos.Dist(O.To); G.PushFor = 0.f; G.Eye0 = G.Z + G.Eye; G.ClimbFor = H * 0.01f; G.ClimbAll = (T.ClimbTime + 0.12f * std::max(0.f, D - 1.6f)) * (bBag ? T.ClimbBag : 1.f); G.From = G.Pos; G.To = O.To; G.Z0 = G.Z; G.Z1 = O.Floor; G.Top = std::max(O.Top, G.Z); G.Did |= Motion::Climbed; M.bAir = false; M.Up = 0.f;
				const float K = G.ClimbAll / std::max(D, 0.3f); G.In = std::clamp((M.V.X * Dir.X + M.V.Y * Dir.Y) * K, 0.f, 2.f); G.Out = std::clamp((O.bOnto ? 1.f : bBag ? 1.5f : std::max(T.ClimbOut, 0.7f * Speed)) * K, 0.f, 1.6f); return;
			}
		} else G.PushFor = 0.f;
		// leaning: no key of its own, aiming beside a corner or behind a low wall is enough
		if (I.bAim && !bDown && !M.bAir && !G.Sliding()) {
			const int C = W.Corner(G.Pos, F, G.Z); if (C) { const float D = float(C) * W.EyeRoom(G.Pos, R * float(C), G.Z + G.Eye, T.Lean); G.LeanTo = D; G.LeanKeep = 0.12f; } else if ((G.LeanKeep -= S) <= 0.f) G.LeanTo = 0.f;
			G.bPop = G.bLow && W.Low(G.Pos, F, G.Z);
		} else { G.LeanTo = 0.f; G.bPop = false; }
	}
	G.Side = Toward(G.Side, G.LeanTo, T.Lean / T.LeanTime * H);
}
// One picture of walking. Reads the wish, moves Hero::At, Z, V, EyeH, Lean, Slide, Climb, Speed; Go.Did says what happened.
inline void WalkHero(Hero& M, const World& W, const MoveTune& T, const WalkWish& I, float Dt) {
	Motion& G = M.Go; G.Did = 0;
	if (!G.bSeated || G.Shown.X != M.At.X || G.Shown.Y != M.At.Y) { // somebody put him here
		G.bSeated = true; G.Pos = G.Was = G.Shown = M.At; G.Z = G.ZWas = W.Floor(M.At, M.Z); M.V = {}; M.Up = 0.f; M.bAir = false; G.SlideLeft = G.ClimbFor = G.Side = G.SideWas = G.LeanTo = G.Rest = G.Held = G.Thin = G.PushFor = 0.f; }
	if (I.bLowNew) G.CrouchSoon = T.Buffer; if (I.bRunNew) { G.bLowWins = false; if (G.Real < T.SlideMin) G.CrouchSoon = 0.f; }
	for (G.Rest += Dt; G.Rest >= Motion::Step; G.Rest -= Motion::Step) StepLegs(M, W, T, I);
	const float K = G.Rest / Motion::Step; const Pt Old = G.Shown; const auto Mix = [K](float A, float B) { return A + (B - A) * K; };
	M.At = G.Shown = Pt{Mix(G.Was.X, G.Pos.X), Mix(G.Was.Y, G.Pos.Y)}; M.Z = Mix(G.ZWas, G.Z); M.EyeH = Mix(G.EyeWas, G.Eye); M.Lean = Mix(G.SideWas, G.Side); M.Speed = Dt > 1e-6f ? M.At.Dist(Old) / Dt : 0.f;
	M.Slide = G.Sliding() ? std::clamp(1.f - G.SlideLeft / G.SlideAll, 0.001f, 1.f) : 0.f; M.Climb = G.Climbing() ? std::clamp(G.ClimbFor / G.ClimbAll, 0.001f, 1.f) : 0.f; M.ClimbH = G.Climbing() ? G.Top - G.Z0 : 0.f; M.bCrouched = G.bLow && !M.bDown; M.bSprinting = G.bRun && G.Held < 0.25f;
}

inline Job::Job(const JobSetup& S) : Setup(S), T(JobTune::ForSetup(S)), H(S.Seed, S.Level, S.Bag, S.Counters), W(H.Map, S.bGray), Rng(S.Seed + 5u) {
	H.bJob = true; Cues.reserve(400); Cops.reserve(48); Civs.reserve(16); Queue.reserve(48); Words.reserve(32); Bags.reserve(12); Drops.reserve(24); Gas.reserve(16);
	Dress();
	if (S.Bribe == EBribe::Sergeant) { T.SquadCars += SergeantLate; T.FirstWave += SergeantLate; } // the wave waits for them: no car comes once it is called
	if (S.Bribe == EBribe::Watchman && !S.bVisit) for (size_t K = 0; K < H.Guards.size(); ++K) { Guard& G = H.Guards[K]; if (K == 0) { G.Leg = 0; G.At = ToPt(pawnshop::Patrol[0].At); G.Face = Pt{0.f, -1.f}; G.Path.clear(); } G.Wait += WatchmanLate + (S.bLoudStart ? 0.f : S.OpenFor); } // he stays at the street door and looks at the rain; it counts from closing time
	if (S.Tricks & OldFriend) T.CarAfter -= 25.f;
	if (S.Tricks & MuleStraps) for (float& B : T.BagSpeed) B = 1.f - (1.f - B) * 0.5f;
	Arm(); const DrillGear Gear = DrillWith(S.DrillParts, (S.Tricks & OiledBit) != 0); KitMost = BagUses[S.bBigBag && S.Deploy == EDeploy::DoctorsBag]; T.FixTime += Gear.Mend;
	Me.Health = T.Health; Me.Armour = T.Armour; Me.Ropes = T.Ropes; Me.Kits = S.Deploy == EDeploy::None ? 0 : 1; Me.At = Me.Last = W.Nearest(Pt{7.6f, -2.2f}); Me.Yaw = 1.2f; Me.EyeH = T.Move.Eye;
	Bit.Seconds = T.DrillTime * Gear.Time * (S.Counters.count(ECounter::ReinforcedSafe) ? T.SafePlate : 1.f);
	const int Jams = std::min(4, DrillJams(T.Jams, Gear)); for (int K = 0; K < Jams; ++K) Bit.JamAt[K] = (float(K) + Rng.In(0.35f, 0.85f)) / float(Jams);
	for (const auto& G : jobmap::Shelf) Counters.push_back(Counter{G.At, G.Stand, G.Kind, G.Kind == EBag::Furs ? 1 : 0});
	for (int K = 0; K < 2; ++K) for (const Spot& P : W.Spawns()) { float L = 0.f; Pt Q = W.Nearest(P.At); for (const Pt& N : W.Path(Q, W.Nearest(K ? jobmap::BackOut : jobmap::FrontOut))) { L += Q.Dist(N); Q = N; } WayIn[K].push_back(L > 0.f ? L : 200.f); }
	bRoadblock = S.Counters.count(ECounter::Roadblock) > 0; bOpen = S.OpenFor > 0.f && !S.bLoudStart; W.bShutterOpen = bOpen; W.Settle(); ClockDue = T.ClockEvery + (bOpen ? S.OpenFor : 0.f); PunchesLeft = T.CrewPunches;
	bCarInAlley = true; CarAt = jobmap::CarAlley; CarYaw = 1.5708f; Car = ECarState::Here; CarSlot = W.Park(CarAt, Pt{-1.f, 0.f}, 0, 0);
	const EKind K[] = {EKind::Dot, EKind::Sal, EKind::Augie}; const int G[] = {3, 1, 2}; const Pt P[] = {{7.6f, 13.2f}, {1.6f, 13.4f}, {3.4f, 13.2f}};
	for (int I = 0; I < 3; ++I) { Mate& M = Crew[I]; M.Id = 100 + I; M.Kind = K[I]; M.Gun = G[I]; M.At = M.Last = M.Goal = M.Slot = W.Nearest(P[I]); M.Face = Pt{0.f, -1.f}; M.Health = T.MateHealth; M.Armour = T.MateArmour; M.Mag = Guns[G[I]].Magazine; M.NextThink = 0.1f * float(I); }
	const Pt Places_[] = {jobmap::ClerkAt, {2.9f, 2.1f}, {0.2f, 2.6f}, {0.9f, 1.2f}, {2.6f, 5.7f}}; // clerk and customers
	const auto Person = [&](Pt At, bool bIn) { Civ C; C.Id = 400 + int(Civs.size()); C.Kind = Rng.Below(2) ? EKind::Woman : EKind::Man; C.At = C.Last = C.Goal = W.Nearest(At); C.bInside = bIn; C.Task = bIn ? ECiv::Browse : ECiv::Stroll; C.NextThink = Rng.In(0.f, 4.f); C.Face = Heading(Rng.In(-3.f, 3.f)); Civs.push_back(C); };
	if (S.bLoudStart) { Me.At = Me.Last = W.Nearest(jobmap::LoudFrom); Me.Yaw = 0.f; }
	if (!S.bVisit && !S.bGray && S.From != EBeginAt::Usual && (S.Rank <= 0 || RankOpen(EOpen::StartPlaces, S.Rank))) { const bool bSky = S.From == EBeginAt::Skylight; Me.At = Me.Last = W.Nearest(bSky ? jobmap::SkyOut : jobmap::AlleyFrom); Me.Yaw = bSky ? 1.5708f : 3.1416f; }
	if (bOpen || S.bLoudStart) for (int I = 0; I < std::max(S.bLoudStart ? 3 : 0, T.CivInside) && I < 5; ++I) { Person(Places_[I], true); Civs.back().bClerk = I == 0; }
	if (!S.bKeepStreetEmpty) for (int I = 0; I < T.CivStreet; ++I) Person(Pt{Rng.In(-24.f, 30.f), I % 2 ? -17.6f : -2.4f}, false);
	if (S.Counters.count(ECounter::Sergeant)) { Cop& C = AddCop(EKind::Sergeant, W.Nearest(Pt{S.bLoudStart ? -19.f : -6.5f, -2.2f}), 0); C.Task = ECop::Search; C.Goal = C.At; }
	Twist.Begin(*this);
}

// ---- what he carries ----
inline void Job::Dress() {
	const VestGear V = VestWith(Setup.Vest, (Setup.Tricks & SteelLining) != 0); T.Armour += V.Armour; if (V.Wait > 0.f) T.ArmourWait = std::min(T.ArmourWait, V.Wait);
	for (float* P : {&T.Move.Walk, &T.Move.Sneak, &T.Move.AimWalk, &T.Move.AimSneak}) *P *= V.Walk; T.Move.Sprint *= V.Run;
	if (Setup.Tricks & SpareRope) { T.Ropes += 4; T.TieTime = 1.f; }
}
inline void Job::Arm() {
	Setup.Gun = GunFrom(int(Setup.Gun)); Setup.Gun2 = GunFrom(int(Setup.Gun2)); if (Setup.Gun2 != Setup.Gun && !TakesSecond(Setup.Gun2, Setup.Rank)) Setup.Gun2 = EGun::Alderman; // something that does not go into that hand
	Me.Gun[0] = Setup.Gun; Me.Gun[1] = Setup.Gun2; const float Spare = VestWith(Setup.Vest, false).Spare;
	for (int K = 0; K < 2; ++K) { const bool bHas = K == 0 || Setup.Gun2 != Setup.Gun; Arms[K] = Fitted(Me.Gun[K], Setup.Fits[bHas ? K : 0]); Arms[K].Reserve = int(std::lround(float(Arms[K].Reserve) * Spare)); Me.Mag[K] = bHas ? Arms[K].Magazine : 0; Me.Reserve[K] = bHas ? Arms[K].Reserve : 0; }
	if (Setup.Gun2 == Setup.Gun) Me.Slot = 0; Me.ReloadLeft = Me.Switch = 0.f; Me.Go.Aim = 0.f;
}
inline bool Job::Refit(const JobSetup& S) {
	if (!bFree || Stage == EJobStage::Getaway || Me.bDown || Me.bTaken) return false; ShutLane();
	Setup.Gun = S.Gun; Setup.Gun2 = S.Gun2; Setup.Fits[0] = S.Fits[0]; Setup.Fits[1] = S.Fits[1]; Setup.Vest = S.Vest; Setup.Tricks = S.Tricks; Setup.Rank = S.Rank; Setup.Deploy = S.Deploy; Setup.bBigBag = S.bBigBag;
	T = JobTune::ForSetup(Setup); Dress(); Arm(); Me.Armour = T.Armour; Me.Ropes = T.Ropes; return true;
}

// ---- the shooting lane ----
inline bool Job::OpenLane(EGun G, const Fit& F) {
	if (!bFree || W.bGray || Stage == EJobStage::Getaway || Me.bDown || Me.bTaken || Me.bInCar) return false; ShutLane();
	Lane = {}; for (int K = 0; K < 2; ++K) { Lane.Mag[K] = Me.Mag[K]; Lane.Reserve[K] = Me.Reserve[K]; } Lane.Gun = Me.Gun[0]; Lane.Second = Me.Gun[1]; Lane.Slot = Me.Slot; Lane.Slates[0].Gun = G; Lane.Slates[0].F = F; Lane.bOn = true;
	Me.At = Me.Last = W.Nearest(Range::From); Me.Yaw = Range::Yaw; Me.Pitch = 0.f; Me.V = {}; Me.Z = W.Floor(Me.At, 0.3f); LaneGun(G, F); Lane.Slates[0] = Lane.Slates[1]; return true;
}
inline void Job::LaneGun(EGun G, const Fit& F) {
	if (!Lane.bOn) return; G = GunFrom(int(G)); Slate& Now = Lane.Slates[1]; if (Now.Shots > 0) Lane.Slates[0] = Now; Now = Slate{}; Now.Gun = G; Now.F = F; Lane.Row = 0; Lane.Last = -9.f; Lane.Holes.clear();
	Me.Gun[0] = Me.Gun[1] = G; Me.Slot = 0; Arms[0] = Arms[1] = Fitted(G, F); Me.Mag[0] = Arms[0].Magazine; Me.Reserve[0] = Arms[0].Reserve; Me.Mag[1] = Me.Reserve[1] = 0; Me.ReloadLeft = Me.Go.FireSoon = Me.Go.ReloadSoon = 0.f; Me.Switch = 0.3f; Say(EJobCue::GunSwitch, 0, Me.At, 1.2f, float(int(G)));
}
inline void Job::ShutLane() {
	if (!Lane.bOn) return; Lane.bOn = false; Arm(); Me.Slot = Lane.Slot; for (int K = 0; K < 2; ++K) { Me.Mag[K] = Lane.Mag[K]; Me.Reserve[K] = Lane.Reserve[K]; } Me.Switch = 0.3f; Say(EJobCue::GunSwitch, 0, Me.At, 1.2f, float(int(Me.Gun[Me.Slot])));
}
inline void Job::StepLane(float Dt) {
	Me.Reserve[0] = Arms[0].Reserve; Lane.Age += Dt; if (const float L = Me.At.Dist(Range::From); L > Range::Step) { Me.At = Range::From + (Me.At - Range::From) * (Range::Step / L); if (!W.Free(Me.At, 0.15f)) Me.At = W.Nearest(Range::From); Me.V = {}; }
	for (int K = 0; K < 3; ++K) if (Lane.Down[K] > 0.f && (Lane.Down[K] -= Dt) <= 0.f) Lane.Left[K] = 0.f;
}
inline int Job::LaneHit(const Ray& R, float& Far, bool& bHead) const { // the boards stand across the lane, along y
	int Best = -1; if (R.Dir.X < 0.1f) return Best;
	for (int K = 0; K < 3; ++K) { const Pt B = Range::Boards[K]; const float Go = (B.X - R.From.X) / R.Dir.X; if (Go < 0.3f || (Best >= 0 && Go > Far)) continue; const float Y = R.From.Y + R.Dir.Y * Go - B.Y, Z = R.Z + R.Rise * Go; if (std::fabs(Y) > Range::Wide || Z < Range::Low || Z > Range::High) continue;
		const float Table = std::min(Go, 1.6f); if (W.Reach(R.From, R.Z, R.From + R.Dir * Table, R.Z + R.Rise * Table) < 0.999f) continue; Best = K; Far = Go; bHead = Z > Range::Neck && std::fabs(Y) < Range::Head; }
	return Best;
}

inline void Job::Tick(float Dt) {
	for (Dt = std::clamp(Dt, 0.f, 0.5f); Dt > 1e-6f && !Over(); Dt -= 0.05f) {
		const float D = std::min(Dt, 0.05f); Clock += D; PathsLeft = 2; ++Turn;
		if (Stage == EJobStage::Getaway) { Was = In.Buttons; continue; }
		if (!bBribed && Setup.Bribe != EBribe::None && !Setup.bVisit && (Setup.Bribe != EBribe::Sergeant || Loud())) { bBribed = true; Say(EJobCue::BribeWorks, 0, Me.At, 1.2f, float(int(Setup.Bribe))); } // the tip and the watchman at once, the desk sergeant when the police are called
		Around(D); StepMe(D); Breath = std::max(0.f, Breath - D);
		// the quiet half sees the player only where it can matter: masked, after closing time, or behind the counter
		const bool bIn = W.Inside(Me.At) && !Me.bDown; bStaff = bIn && Me.At.Y > 6.9f;
		Guest = Me.bMasked ? 0.f : std::max(0.f, Guest - D); H.Stage = bIn && !Setup.bVisit && (Me.bMasked || (!bOpen && (Guest <= 0.f || bStaff))) ? EStage::Inside : EStage::Outside; // while the shop is open the back rooms are the business of the staff, not of the watchman
		H.bLoud = Loud(); H.Wren.At = Me.At; H.Wren.Face = Heading(Me.Yaw); H.Wren.Speed = Me.Speed * (Setup.Tricks & SoftSoles ? 0.67f : 1.f); H.Wren.bCrouched = Me.bCrouched; H.Wren.bSprinting = Me.bSprinting; H.Wren.Health = 50; H.Wren.Stamina = std::max(0.3f, H.Wren.Stamina);
		H.Tick(D);
		for (const Cue& C : H.Cues) { if (C.What == ECue::Spotted) bSeenHim = true; if (C.What != ECue::Escaped && C.What != ECue::Caught) Say(EJobCue(int(C.What)), C.Who, C.At); }
		H.Cues.clear();
		if (H.Wren.Stun > Me.Stun) Me.Stun = H.Wren.Stun;
		if (const int Lost = 50 - H.Wren.Health; Lost > 0 && !Over()) { HurtMe(float(Lost) * (100.f / float(H.T.ThiefHealth)) + T.Armour * 0.25f, 1, Me.At + Heading(Me.Yaw)); }
		if (H.bPoliceCalled && Quietly()) GoLoud(H.bBell ? 0 : 1);
		if (H.bSafeOpened && Bit.State != EDrill::Done) OpenSafe();
		Hinged(D); StepPeople(D); StepClock(D); StepDrill(D); StepCar(D); StepBags(D);
		for (int I = 0; I < 3; ++I) StepMate(I, D);
		StepPolice(D); StepGas(D); { Pt At; const EGoal G = Goal(At); if (G != SignIs) { SignIs = G; SignFrom = Clock; } SignAt = At; } Twist.Step(*this, D); Siege.Step(*this, D); Apart(D); Rescue(D); for (size_t K = 0; K < 3; ++K) { const bool b = H.Map.Doors[K].bOpen; if (b && !WasOpen[K]) OpenedAt[K] = Clock; WasOpen[K] = b; }
		if (Stage != EJobStage::Paid && Stage != EJobStage::Lost && !Standing() && !LastOne(D)) Lose(Reason());
	}
}

// The nearest place to P that has a way to the shop; where the player last stood when there is none close by.
inline Pt Job::Way(Pt P) const {
	if (std::isfinite(P.X + P.Y)) { const Pt Q = W.Nearest(P); if (Reachable(Q)) return Q; for (float R = 0.6f; R < 7.f; R += 0.8f) for (int K = 0; K < 10; ++K) { const float A = 0.6283f * float(K); const Pt N{P.X + R * std::cos(A), P.Y + R * std::sin(A)}; if (Reachable(N)) return N; } }
	return Reachable(LastGood) ? LastGood : jobmap::FrontOut;
}
// Nobody and nothing is lost for good: who ends in a wall, outside the town or, bags and helpers, where no way leads comes back to the nearest good place. One look every tenth of a second, at one after the other.
inline void Job::Rescue(float D) {
	if (W.bGray || (LookIn -= D) > 0.f) return; LookIn = 0.1f;
	if (!Me.bInCar && !Me.bTaken && Me.Climb <= 0.f) { const bool bReal = std::isfinite(Me.At.X + Me.At.Y); if (bReal && W.Free(Me.At, 0.15f)) { LostFor = 0.f; LastGood = Me.At; } else if ((LostFor += 0.1f) > 0.45f || !bReal) { LostFor = 0.f; Me.At = Me.Last = Way(Me.At); Me.V = {}; Me.Z = W.Floor(Me.At, 0.3f); } }
	const auto Back = [&](Body& B, std::vector<Pt>& Path) { if (Reachable(B.At)) return; B.At = Way(B.At); B.Z = 0.f; Path.clear(); };
	const size_t N = Bags.size() + 3 + Cops.size() + Civs.size(); size_t K = Asked++ % N;
	if (K < Bags.size()) { LootBag& B = Bags[K]; if (B.By == -2 && !B.bLoaded && B.Fly <= 0.f && !Reachable(B.At)) { B.At = Way(B.At); B.Z = 0.f; Say(EJobCue::BagLands, B.Id, B.At, 0.1f, float(int(B.Kind))); } return; } K -= Bags.size();
	if (K < 3) { Mate& M = Crew[K]; if (M.Task != EMate::InCar && M.Task != EMate::Arrested) Back(M, M.Path); return; } K -= 3;
	if (K < Cops.size()) { Cop& C = Cops[K]; if (C.bUp && !C.bLeft && C.Kind != EKind::Marksman && C.Z < 1.f) Back(C, C.Path); return; } K -= Cops.size();
	if (Civ& C = Civs[K]; C.Task != ECiv::Gone && C.Health > 0.f) Back(C, C.Path);
}

// Who and what the player cannot walk through although it is not part of the map.
inline void Job::Around(float D) {
	std::vector<World::Car> Cars; std::vector<Pt> Up; const auto Near = [&](Pt P, float R) { return std::fabs(P.X - Me.At.X) < R && std::fabs(P.Y - Me.At.Y) < R; };
	for (const ParkedBox& B : Boxes) if (B.Coming > 0.f) Cars.push_back({B.Now(), Heading(B.Turn()), 3, true});
	if (Car == ECarState::Coming && CarIn < CarRoll) Cars.push_back({CarLane(CarAt, CarLeft()), Heading(LaneYaw(CarAt, CarLeft())), 0, true}); if (Pull.Out >= 0.f) Cars.push_back({CarLane(Pull.At, -Pull.Out), Heading(LaneYaw(Pull.At, -Pull.Out)), 0, true}); if (Twist.Bar == EBar::Van && Twist.BarSlot < 0) Cars.push_back({Twist.BarAt, Pt{-1.f, 0.f}, 4, true});
	const auto Put = [&](Pt P) { if (Near(P, 3.f)) Up.push_back(P); };
	for (const Guard& G : H.Guards) if (G.Up()) Put(G.At);
	for (const Cop& C : Cops) if (C.bUp && C.Z < 1.f && C.Task != ECop::Surrender) Put(C.At);
	const size_t Foes = Up.size(); for (const Mate& M : Crew) if (M.Up() && M.Task != EMate::InCar) Put(M.At);
	for (const Civ& C : Civs) if (C.Task != ECiv::Gone && C.Task != ECiv::Floor && C.Task != ECiv::Tied) Put(C.At);
	bool bBy = false; for (size_t K = Foes; K < Up.size(); ++K) bBy |= Up[K].Dist(Me.At) < 0.62f; const bool bPush = std::hypot(In.MoveX, In.MoveY) > 0.3f && Me.Speed < 0.6f;
	Press = !bBy ? 0.f : Press > 0.7f ? Press : bPush ? Press + D : std::max(0.f, Press - D); if (Press > 0.7f) Up.resize(Foes); // nobody friendly can shut him in: after a moment they squeeze past each other
	W.Rolls(0, Cars); W.Stands(0, std::move(Up));
}
inline bool Job::GetPath(Pt A, Pt B, std::vector<Pt>& Out) { if (PathsLeft <= 0) return false; --PathsLeft; Out = W.Path(A, B); return true; }
inline void Job::TurnTo(Body& B, Pt Dir, float Step) {
	if (Len(Dir) < 0.01f) return;
	const float A = std::atan2(B.Face.Y, B.Face.X), D = std::clamp(WrapAngle(std::atan2(Dir.Y, Dir.X) - A), -Step, Step); B.Face = Pt{std::cos(A + D), std::sin(A + D)};
}
// Nobody stands inside anybody else. Those who are standing still give way to those who walk.
inline void Job::Apart(float Dt) {
	Body* All[80]; int N = 0;
	for (Mate& M : Crew) if (M.Task != EMate::InCar && M.Task != EMate::Arrested) All[N++] = &M;
	for (Cop& C : Cops) if (C.bUp && C.Z < 1.f && N < 80) All[N++] = &C;
	for (Civ& C : Civs) if (C.Task != ECiv::Gone && N < 80) All[N++] = &C;
	const auto Push = [&](Body& B, Pt By) { const Pt Q = W.Slide(B.At, By); if (W.Free(Q)) B.At = Q; };
	for (int A = 0; A < N; ++A) {
		if (!Me.bInCar) if (const Pt D = All[A]->At - Me.At; std::fabs(D.X) < 0.6f && std::fabs(D.Y) < 0.6f && Len(D) < 0.6f) { // pushed by the player: step aside
			if (All[A]->Id >= 100 && All[A]->Id < 103 && Me.Speed < 0.3f && !Crew[All[A]->Id - 100].Path.empty()) { // he stands in the way of one of his own who has work to do: that one slips round him, along the wall if need be
				const Pt To = Crew[All[A]->Id - 100].Path.front() - All[A]->At, N0 = Len(D) > 0.02f ? Norm(D) : Pt{1.f, 0.f}, S = Pt{-N0.Y, N0.X} * (N0.X * To.Y - N0.Y * To.X >= 0.f ? 1.f : -1.f), Was_ = All[A]->At; Push(*All[A], S * (Dt * 2.2f)); if (Len(D) < 0.4f) Push(*All[A], N0 * (Dt * 1.6f)); if (All[A]->At.Dist(Was_) > 0.3f * Dt) continue; }
			const Pt N1 = Len(D) > 0.02f ? Norm(D) : Pt{1.f, 0.f}; const Pt Old = All[A]->At; const float Step = std::min(0.6f - Len(D), Dt * 3.2f); Push(*All[A], N1 * Step);
			if (All[A]->At.Dist(Old) < 0.3f * Step) { const Pt F = Heading(Me.Yaw), S = Pt{F.Y, -F.X} * (F.Y * D.X - F.X * D.Y >= 0.f ? 1.f : -1.f); Push(*All[A], S * (Dt * 2.4f)); if (All[A]->At.Dist(Old) < 0.3f * Step) Push(*All[A], S * (Dt * -2.4f)); } // his back is to a wall: he moves along it
			if (All[A]->Id >= 100 && All[A]->Id < 103 && Me.Speed > 0.5f) { Mate& M = Crew[All[A]->Id - 100]; const Pt F = Heading(Me.Yaw), S{F.Y, -F.X}; M.Aside = 0.9f; M.AsideTo = M.At + S * (S.X * D.X + S.Y * D.Y >= 0.f ? 1.1f : -1.1f); }
		}
		for (int B = A + 1; B < N; ++B) { const Pt D = All[B]->At - All[A]->At; if (std::fabs(D.X) > 0.55f || std::fabs(D.Y) > 0.55f) continue; const float L = Len(D); if (L > 0.55f) continue;
			const Pt N1 = L > 0.02f ? Norm(D) : Pt{std::cos(float(A)), std::sin(float(A))}; const float K = std::min(0.55f - L, Dt * 1.6f); Push(*All[B], N1 * (All[B]->Speed > All[A]->Speed + 0.5f ? 0.3f * K : K)); Push(*All[A], N1 * -(All[A]->Speed > All[B]->Speed + 0.5f ? 0.3f * K : K)); }
	}
}
// Follow a path; opens the doors inside the shop. True on arrival. The shop's outer doors stop everyone here.
inline bool Job::WalkOn(Body& B, std::vector<Pt>& Path, float Speed, float Dt) {
	B.Speed = 0.f; if (Path.empty()) return true;
	float Left = Speed * Dt; const Pt Start = B.At;
	while (Left > 1e-5f && !Path.empty()) {
		const Pt To = Path.front(); const float D = B.At.Dist(To); if (D < 0.05f) { Path.erase(Path.begin()); continue; }
		if (W.Inside(B.At)) for (Door& Dr : H.Map.Doors) if (!Dr.bOpen && Dr.At.Dist(B.At) < 0.9f && Room::Crosses(Dr, B.At, B.At + Norm(To - B.At) * 1.1f)) { Dr.bOpen = true; Say(EJobCue::DoorOpen, B.Id, Dr.At); }
		const Pt Was_ = B.At, Next = D <= Left ? To : B.At + Norm(To - B.At) * Left; B.At = W.Slide(B.At, Next - B.At);
		if (B.At.Dist(To) < 0.05f) Path.erase(Path.begin()); Left -= std::max(Was_.Dist(B.At), Left * 0.34f);
	}
	B.Speed = B.At.Dist(Start) / Dt; TurnTo(B, (Path.empty() ? B.At : Path.front()) - Start, Dt * 9.f); return Path.empty();
}

inline bool Job::SwitchGun(int Slot) {
	Slot = Slot < 0 ? 1 - Me.Slot : Slot & 1; if (Slot == Me.Slot || Me.bDown || !HasSecond()) return false;
	const float All = 0.55f * (Setup.Tricks & QuickHands ? 0.75f : 1.f); Me.Switch = Me.Switch > 0.69f * All ? 0.69f * All : All; Me.Slot = Slot; // in the middle of a change he turns round at once; the gun that has not left his hand yet is back sooner
	Me.ReloadLeft = Me.Go.FireSoon = Me.Go.ReloadSoon = 0.f; Say(EJobCue::GunSwitch, 0, Me.At, 1.2f, float(int(Me.Gun[Slot]))); return true;
}
inline SafeLock::EEvent Job::Dial(int Dir) { return bDialling && Me.Stun <= 0.f ? H.Turn(Dir) : SafeLock::EEvent::None; }
inline bool Job::Handle() { return bDialling && H.PullHandle(); }

inline void Job::StepMe(float Dt) {
	Hero& M = Me; const uint32_t B = In.Buttons, New = B & ~Was; Was = B;
	M.Last = M.At; M.Yaw = std::isfinite(In.Yaw) ? WrapAngle(In.Yaw) : M.Yaw; M.Pitch = std::isfinite(In.Pitch) ? std::clamp(In.Pitch, -1.4f, 1.4f) : M.Pitch;
	M.HurtAgo += Dt; M.FireIn = std::max(-Dt, M.FireIn - Dt); M.Switch = std::max(0.f, M.Switch - Dt); M.MeleeIn = std::max(0.f, M.MeleeIn - Dt); M.Stun = std::max(0.f, M.Stun - Dt); M.Tear = std::max(0.f, M.Tear - Dt * 0.5f);
	const float Back = std::exp(-T.RecoilFall * Dt); M.RecoilPitch *= Back; M.RecoilYaw *= Back; SayIn -= Dt; M.Go.ShotAgo += Dt;
	if (M.bTaken) { M.Speed = 0.f; return; }
	if (M.bInCar) { M.bCrouched = M.bSprinting = M.Go.bSeated = false; M.Speed = M.Slide = M.Climb = M.Lean = 0.f; M.V = {}; M.Go.Eye = M.Go.EyeWas = M.EyeH = T.Move.Eye; M.At = CarAt; if (New & BtnUse) { M.bInCar = false; M.At = M.Last = W.Nearest(CarAt + Heading(M.Yaw) * 1.8f); bOffered = true; CarIn = 0.f; for (Mate& C : Crew) if (C.Up()) { if (C.Task == EMate::InCar) C.At = C.Last = W.Nearest(CarAt + Pt{float(C.Id - 101) * 0.8f, -1.8f}); C.Task = EMate::Follow; C.Order = EOrder::Follow; C.NextThink = 0.f; } Say(EJobCue::OutOfCar, 0, M.At); return; }
		if (M.HurtAgo > T.ArmourWait) M.Armour = std::min(T.Armour, M.Armour + T.ArmourFill * Dt); M.bAiming = (B & BtnAim) && M.ReloadLeft <= 0.f; StepGuns(Dt, true); return; }
	if (M.HurtAgo > T.ArmourWait && M.Armour < T.Armour && !M.bDown) { if (M.Armour <= 0.f) Say(EJobCue::ArmourBack, 0, M.At); M.Armour = std::min(T.Armour, M.Armour + T.ArmourFill * Dt); }
	if (M.HurtAgo > T.HealWait && !M.bDown && M.Health < T.HealTo) M.Health = std::min(T.HealTo, M.Health + T.HealRate * Dt);
	float X = std::clamp(std::isfinite(In.MoveX) ? In.MoveX : 0.f, -1.f, 1.f), Y = std::clamp(std::isfinite(In.MoveY) ? In.MoveY : 0.f, -1.f, 1.f); if (const float L = std::hypot(X, Y); L > 1.f) { X /= L; Y /= L; }
	const LootBag* Bag = M.Bag ? FindBag(M.Bag) : nullptr; Motion& Go = M.Go; if ((B & BtnFire) || Go.FireSoon > 0.f) Go.NoRun = 0.25f; // the trigger ends a sprint
	const bool bGun = (M.bMasked || Lane.bOn) && !bDialling && M.Busy.Do == EDo::None && M.Stun <= 0.f && !Go.Climbing(); M.bAiming = bGun && (B & BtnAim) && M.ReloadLeft <= 0.f;
	if (bDialling && (std::hypot(X, Y) > 0.4f || M.bDown || !H.AtSafe() || M.Stun > 0.f)) bDialling = false;
	WalkHero(M, W, T.Move, WalkWish{X, Y, M.Yaw, (B & BtnSprint) != 0, (New & BtnSprint) != 0, (B & BtnCrouch) != 0, (New & BtnCrouch) != 0, M.bAiming, bDialling || M.Busy.Do != EDo::None || M.Stun > 0.f, Bag ? T.BagSpeed[int(Bag->Kind)] : 1.f, M.Tear > 0.3f ? 0.8f : 1.f}, Dt);
	if (Go.Did) { const auto Tell = [&](EJobCue C, float V, float Loud_) { Say(C, 0, M.At, M.Z, V); H.AddNoise(M.At, Loud_); if (Loud()) Ears(M.At, Loud_, 0); };
		if (Go.Did & Motion::Slid) Tell(EJobCue::Slide, Go.SlideV, 6.f); if (Go.Did & Motion::Climbed) Tell(EJobCue::Climb, Go.Top - Go.Z0, 4.f); if (Go.Did & Motion::Landed) Tell(EJobCue::Land, Go.Fell, 4.f + 4.f * std::min(2.f, Go.Fell)); if (Go.Did & Motion::StoodUp) Say(EJobCue::StoodUp, 0, M.At, M.Z); }
	if (Loud()) { if ((StepNoise -= Dt) <= 0.f && M.Speed > 1.8f) { StepNoise = 0.45f; Ears(M.At, M.bSprinting ? 14.f : 7.f, 0); } if (M.At.Dist(CampAt) > T.CampRadius) { CampAt = M.At; CampFor = 0.f; } else CampFor += Dt; }

	if (M.ReviveFor > 0.f) { bool bBy = false; for (const Mate& Q : Crew) bBy |= Q.Up() && Q.Task == EMate::Revive && Q.Target < 0 && Q.ReviveFor > 0.f; if (!bBy) M.ReviveFor = 0.f; } // whoever helped him has fallen or gone: his time runs on
	if (M.bDown) {
		M.DownLeft -= Dt * (M.ReviveFor > 0.f ? 0.f : 1.f); if (Setup.Tricks & SecondWind && !bWind && T.DownTime - M.DownLeft > 6.f) { bWind = true; RaiseMe(40.f); }
		else if (M.DownLeft <= 0.f) { M.bDown = false; M.bTaken = true; HomeIn = -1.f; TakenFor = 0.f; if (M.Bag) if (LootBag* L = FindBag(M.Bag)) { L->By = -2; L->At = M.At; M.Bag = 0; } Say(EJobCue::MateTaken, 0, M.At); }
	}
	// mask
	if (Twist.Refuses(*this, New, false)) M.Mask = 0.f;
	else if ((B & BtnMask) && !M.bDown && M.Busy.Do == EDo::None && (bFree || !(M.bMasked && Stage != EJobStage::Quiet))) {
		if (M.Mask >= 0.f && (M.Mask += Dt) >= T.MaskTime) { M.Mask = -1.f; if (bFree) { M.bMasked = !M.bMasked; Say(M.bMasked ? EJobCue::MaskOn : EJobCue::MaskOff, 0, M.At); } else if (!M.bMasked) { M.bMasked = true; Say(EJobCue::MaskOn, 0, M.At); if (Stage == EJobStage::Look) Stage = EJobStage::Quiet; } else Order(EOrder::Follow); }
	} else M.Mask = B & BtnMask ? M.Mask : 0.f;
	if (New & BtnShout) Shout();
	if (!M.bDown && M.bMasked) { if (New & BtnThrow) ThrowBag(); if (New & BtnMelee) Melee(); if (New & BtnGadget) UseGadget();
		if ((New & BtnDeploy) && M.Kits > 0 && M.Busy.Do == EDo::None && M.Bag == 0) { const JobOffer O{EDo::SetDown, 0, KitMost > BagUses[0] ? BagSlower : 0.f, M.At}; if (O.Seconds <= 0.f) Finish(O); else { M.Busy = O; M.BusyFor = 0.f; M.ReloadLeft = 0.f; } } } // the bigger bag is put down with both hands
	bool bChased = false; if (Stage == EJobStage::Quiet) for (const Guard& G : H.Guards) bChased |= G.Up() && G.Task == ETask::Chase && G.At.Dist(M.At) < 2.6f;
	H.SetBlock(bChased && (B & BtnAim)); if (bChased) M.bAiming = false;
	StepUse(Dt); StepGuns(Dt, bGun && !M.bInCar);
	for (Drop& D : Drops) if (D.Left > 0.f && !M.bDown && D.At.Dist(M.At) < T.AmmoReach) { // whatever you carry, some of it fits
		bool bUse = false; for (int K = 0; K <= int(HasSecond()); ++K) { const GunDef& G = Arms[K]; if (M.Reserve[K] < G.Reserve) { M.Reserve[K] = std::min(G.Reserve, M.Reserve[K] + int(std::ceil(float(G.Reserve) * T.AmmoShare * (HasSecond() ? 1.f : OneGun) * (float(M.Reserve[K]) < float(G.Reserve) * T.AmmoLow ? 2.f : 1.f) - 1e-3f))); bUse = true; } }
		if (bUse) { D.Left = 0.f; Say(EJobCue::AmmoTaken, 0, D.At, 0.1f); } }
	LendIn = Loud() && !M.bDown && M.Mag[0] + M.Mag[1] + M.Reserve[0] + M.Reserve[1] == 0 ? LendIn + Dt : std::min(0.f, LendIn + Dt); // nobody stands there with nothing for long: the nearest partner who sees him throws him a handful
	if (LendIn > LendWait) for (const Mate& Q : Crew) if (Q.Up() && Q.Task != EMate::InCar && Q.At.Dist(M.At) < 9.f && W.Walls(Q.At, M.At) == 0) { const int K = LowSlot(); M.Reserve[K] = std::min(Arms[K].Reserve, 2 * std::max(3, Arms[K].Magazine)); if (Arms[K].Magazine > 20) M.Reserve[K] /= 2; LendIn = -LendAgain; Say(EJobCue::AmmoTaken, Q.Id, Q.At, 1.2f); break; }
}

// ---- hands ----
inline JobOffer Job::Nearby() const {
	JobOffer Best; float Low = 0.6f; const Pt F = Heading(Me.Yaw); using namespace jobmap;
	if (Me.bDown || Me.bTaken || Me.bInCar || Over() || Stage == EJobStage::Getaway || bDialling || (bFree && !W.bGray)) return Best;
	const auto Try = [&](Pt At, float Reach, EDo Do, int With, float Seconds, float Extra = 0.f) {
		const float D = At.Dist(Me.At); if (D > Reach) return; const Pt To = Norm(At - Me.At); const float Look = D < 0.35f ? 0.7f : To.X * F.X + To.Y * F.Y; if (Look < 0.1f && D > 0.6f) return;
		if (const float S = D / Reach * 0.5f - 0.6f * Look - Extra; S < Low) { Low = S; Best = JobOffer{Do, With, Seconds, At}; } };
	const bool bIn = W.Inside(Me.At), bQuiet = Quietly();
	for (size_t K = 0; K < H.Map.Doors.size(); ++K) if (bIn) Try(H.Map.Doors[K].At, 1.15f, EDo::OpenDoor, int(K), 0.f, -0.2f);
	if (!Me.bMasked) { if (bIn && !bOpen) Try(FrontDoor, 1.45f, EDo::OpenDoor, 3, 0.f, -0.2f); return Best; } // locked in at closing time he can let himself out
	if (H.WayOpened[0] || W.bBackOpen || bIn) Try(BackDoor, 1.5f, EDo::OpenDoor, 4, 0.f, -0.2f); else Try(BackDoor, 1.5f, EDo::PryBack, 0, T.PryTime + (Setup.Counters.count(ECounter::GuardedDoors) ? T.CounterExtra : 0.f));
	if (W.bShutterOpen || bIn) Try(FrontDoor, 1.45f, EDo::OpenDoor, 3, 0.f, -0.2f); else if (Setup.Counters.count(ECounter::SteelShutter)) Try(FrontDoor, 1.5f, EDo::CrankShutter, 0, T.CrankTime); else Try(FrontDoor, 1.5f, EDo::SmashFront, 0, T.FrontTime);
	if (bQuiet && !bIn) { Try(SkyOut, 1.4f, EDo::Skylight, 0, T.SkylightTime + (Setup.Counters.count(ECounter::LockedSkylights) ? T.CounterExtra : 0.f)); Try(GrateOut, 1.3f, EDo::Grate, 0, T.GrateTime + (Setup.Counters.count(ECounter::WeldedGrates) ? T.CounterExtra : 0.f)); }
	if (bIn) {
		Try(H.Map.Fuse(), 1.2f, EDo::Lever, 0, 0.5f, H.Map.Power[2] ? -0.15f : 0.3f); if (!H.bLineCut && bQuiet) Try(H.LineBox(), 1.1f, EDo::CutLine, 0, 2.2f, -0.1f);
		if (Setup.Counters.count(ECounter::BatteryBell) && !bBattery && bQuiet) Try(Battery, 1.2f, EDo::CutBattery, 0, 2.5f);
		if (bQuiet && Me.bKey && PunchesLeft > 0 && ClockDue < 45.f) Try(ClockStand, 1.2f, EDo::PunchClock, 0, 0.8f, 0.2f);
		if (!H.bSafeOpened) { if (Bit.State == EDrill::None) { Try(ToPt(pawnshop::SafeStand), 1.1f, EDo::Dial, 0, 0.f, Me.bCrouched ? 0.2f : -0.2f); Try(ToPt(pawnshop::SafeStand), 1.1f, EDo::PlaceDrill, 0, T.DrillPlace); } else if (Bit.State == EDrill::Jammed) Try(ToPt(pawnshop::SafeStand), 1.4f, EDo::FixDrill, 0, T.FixTime, 0.3f); }
		else if (SafeTaken < 3 && !Me.Bag) Try(ToPt(pawnshop::SafeStand), 1.2f, EDo::TakeSafe, SafeTaken, 1.2f, 0.1f);
		for (size_t K = 0; K < Counters.size(); ++K) if (Counters[K].State < 2 && !Me.Bag) Try(Counters[K].Stand, 1.15f, Counters[K].State ? EDo::BagGoods : EDo::Smash, int(K), Counters[K].State ? T.BagTime : T.SmashTime, -0.05f);
	}
	if (bQuiet) for (const Guard& G : H.Guards) {
		if (G.Up()) { const Pt D = Norm(Me.At - G.At); if (G.Task != ETask::Chase && (D.X * G.Face.X + D.Y * G.Face.Y < 0.1f || G.Stagger > 0.f) && W.Inside(G.At) && W.Walls(G.At, Me.At) == 0) Try(G.At, 1.3f, EDo::Takedown, G.Id, G.bPolice ? 2.2f : 1.4f, 0.5f); }
		else if (G.DownFor > -100.f && Me.Ropes > 0) Try(G.At, 1.2f, EDo::Tie, G.Id, T.TieTime, 0.1f); }
	if (!Twist.bClear && !Twist.bFar && !bIn) Try(Twist.Hand(Me.At), 1.3f, Twist.Bar == EBar::Van ? EDo::RollVan : EDo::CutGate, 0, Twist.Work(), 0.3f);
	if (Me.Ropes > 0) { for (const Civ& C : Civs) if (C.Task == ECiv::Floor) Try(C.At, 1.3f, EDo::Tie, C.Id, T.TieTime); for (const Cop& C : Cops) if (CanTie(C)) Try(C.At, 1.4f, EDo::Tie, C.Id, T.TieTime, 0.2f); }
	if (bPhone && TradesLeft > 0 && HomeIn < 0.f && !bCivHurt && Hostages() > 0) { if (!H.bLineCut) Try(ToPt(pawnshop::ShopPhone), 1.6f, EDo::Trade, -1, T.TradeTime, 0.5f); else { for (const Civ& C : Civs) if (C.Task == ECiv::Tied) Try(C.At, 1.4f, EDo::Trade, C.Id, T.TradeTime * 3.f, 0.2f); for (const Cop& C : Cops) if (C.bTied && !C.bLeft) Try(C.At, 1.4f, EDo::Trade, C.Id, T.TradeTime * 3.f, 0.2f); } } // the captain is on the line
	for (int I = 0; I < 3; ++I) if (Crew[I].Down()) Try(Crew[I].At, 1.5f, EDo::Revive, I, T.ReviveTime, 0.6f);
	if (!Me.Bag) for (const LootBag& B : Bags) if (B.By == -2 && !B.bLoaded && B.Fly <= 0.f) Try(B.At, 1.3f, EDo::PickBag, B.Id, 0.35f, 0.05f);
	if (CarHere()) { if (Me.Bag) Try(CarAt, T.LoadReach, EDo::LoadBag, Me.Bag, 0.3f, 0.6f); else if (BagsLoaded() >= T.BagsNeeded) Try(CarAt, 2.9f, EDo::EnterCar, 0, 1.f, 0.1f); }
	for (const Kit& K : Kits) if (K.Left > 0) Try(K.At, 1.3f, K.Kind == EDeploy::DoctorsBag ? EDo::UseDoctor : EDo::UseCrate, K.Id, K.Kind == EDeploy::DoctorsBag ? 2.f : 1.f, Me.Health < 50.f || Me.Downs > 0 ? 0.2f : -0.1f);
	return Best;
}
inline void Job::StepUse(float Dt) {
	Hero& M = Me; const bool bHeld = (In.Buttons & BtnUse) != 0 && !M.bDown && M.Stun <= 0.f && !M.Go.Climbing(); float& Soon = M.Go.UseSoon; Soon = std::max(0.f, Soon - Dt); const auto Let = [&] { if (M.Busy.Do == EDo::Takedown) H.Cancel(); M.Busy = {}; M.BusyFor = 0.f; };
	if (M.Busy.Do == EDo::SetDown) { if (M.bDown || M.Stun > 0.f || M.Go.Climbing()) Let(); else if ((M.BusyFor += Dt) >= M.Busy.Seconds) { const JobOffer O = M.Busy; Let(); Finish(O); } return; } // no key has to be held for this
	if (Setup.bVisit && !bOffered && bHeld && Nearby().Do == EDo::None) bOffered = Twist.Refuses(*this, 0, true);
	if (!bHeld) { bOffered = false; if (M.Busy.Do != EDo::None) Let(); if (Soon > 0.f && !M.bDown) if (const JobOffer O = Nearby(); O.Do != EDo::None && O.Seconds <= 0.f) { Soon = 0.f; Finish(O); } return; } // a tap a moment before the door still opens it
	if (M.Busy.Do == EDo::None) {
		const JobOffer O = Nearby(); if (O.Do == EDo::None && !bOffered) Soon = T.Move.Buffer; if (O.Do == EDo::None || (bOffered && (O.Seconds <= 0.f || O.Do == EDo::EnterCar || O.Do == EDo::PlaceDrill))) return; // a held key goes on to the next piece of the same work, never to a door or the car
		bOffered = true; Soon = 0.f; if (O.Seconds <= 0.f) { Finish(O); return; }
		M.Busy = O; M.BusyFor = 0.f; M.ReloadLeft = 0.f; if (O.Do == EDo::Takedown) H.Start({EAct::Takedown, O.With, O.Seconds});
	}
	M.BusyFor += Dt;
	if (M.Busy.Do == EDo::Takedown && H.Wren.Busy != EAct::Takedown) { const Guard* G = H.Find(M.Busy.With); if (G && !G->Up()) Finish(M.Busy); Let(); return; }
	if (M.Busy.Do == EDo::Revive) { Mate& C = Crew[M.Busy.With]; if (!C.Down()) { Let(); return; } C.DownLeft += Dt; }
	if ((M.Busy.Do == EDo::PryBack || M.Busy.Do == EDo::Grate || M.Busy.Do == EDo::Skylight) && int(M.BusyFor * 4.f) != int((M.BusyFor - Dt) * 4.f)) H.AddNoise(M.Busy.Do == EDo::PryBack ? jobmap::BackIn : M.Busy.At, 1.6f);
	if (M.BusyFor >= M.Busy.Seconds && M.Busy.Do != EDo::Takedown) { const JobOffer O = M.Busy; M.Busy = {}; M.BusyFor = 0.f; Finish(O); }
}
inline int Job::NewBag(EBag K, Pt At) { LootBag B; B.Id = NewId(); B.Kind = K; B.At = At; B.Yaw = Rng.In(-3.f, 3.f); Bags.push_back(B); Say(EJobCue::BagReady, B.Id, At, 0.4f, float(int(K))); return B.Id; }
inline void Job::Finish(JobOffer O) {
	Hero& M = Me; using namespace jobmap;
	const auto Enter = [&](EWay Way, Pt In_, EFact) { const bool bWas = H.WayOpened[size_t(Way)]; H.Way = Way; H.Finish(EAct::Enter, int(Way)); (void)bWas; M.At = M.Last = W.Nearest(In_); };
	switch (O.Do) {
	case EDo::OpenDoor:
		if (O.With < 3) { Door& D = H.Map.Doors[size_t(O.With)]; const size_t K = size_t(O.With); if (D.bOpen && (!WasOpen[K] || Clock - OpenedAt[K] < 0.5f)) break; /* somebody else opened it while he reached for it: he does not shut it again */ D.bOpen = WasOpen[K] = !D.bOpen; OpenedAt[K] = -9.f; D.bLeftByThief = D.bOpen && !Loud(); Say(D.bOpen ? EJobCue::DoorOpen : EJobCue::DoorShut, 0, D.At); H.AddNoise(D.At, M.bCrouched ? 1.6f : 4.f); }
		else { bool& B = O.With == 3 ? W.bShutterOpen : W.bBackOpen; B = !B; Say(B ? EJobCue::DoorOpen : EJobCue::DoorShut, 0, O.At); H.AddNoise(O.At, M.bCrouched ? 2.f : 4.f); if (O.With == 4 && B) H.WayOpened[0] = true; }
		break;
	case EDo::PryBack: { const Pt At = M.At; Enter(EWay::BackDoor, At, EFact::EntryDoor); M.At = M.Last = At; W.bBackOpen = true; Say(EJobCue::DoorOpen, 0, BackDoor); break; }
	case EDo::Skylight: Enter(EWay::Skylight, ToPt(pawnshop::Ways[1].Inside), EFact::EntrySkylight); break;
	case EDo::Grate: Enter(EWay::Grate, ToPt(pawnshop::Ways[2].Inside), EFact::EntrySewer); break;
	case EDo::SmashFront: case EDo::CrankShutter: W.bShutterOpen = true; Say(O.Do == EDo::SmashFront ? EJobCue::FrontSmashed : EJobCue::ShutterUp, 0, FrontDoor); Facts.insert(EFact::EntryFront); GoLoud(3); break;
	case EDo::Lever: H.Finish(EAct::Lever, 0); if (!H.Map.Power[1]) bLeverUsed = true; break;
	case EDo::CutLine: H.Finish(EAct::CutLine, 0); Facts.insert(EFact::CutLine); break;
	case EDo::CutBattery: bBattery = true; Say(EJobCue::BatteryCut, 0, Battery); break;
	case EDo::PunchClock: --PunchesLeft; ClockDue = T.ClockEvery; MissLeft = -1.f; Say(EJobCue::ClockPunched, 0, ClockStand, 1.4f, float(PunchesLeft)); break;
	case EDo::Takedown: break;
	case EDo::PlaceDrill: Bit.bPlaced = true; Bit.State = H.Map.Power[2] ? EDrill::Running : EDrill::NoPower; Say(EJobCue::DrillPlaced, 0, ToPt(pawnshop::SafeStand)); Facts.insert(EFact::UsedDrill); break;
	case EDo::FixDrill: if (Bit.State == EDrill::Jammed) { Bit.State = EDrill::Running; Say(EJobCue::DrillFixed, 0, ToPt(pawnshop::SafeStand)); } break;
	case EDo::Dial: bDialling = true; M.bAiming = false; break;
	case EDo::TakeSafe: { static const EBag Order_[] = {EBag::Cash, EBag::Cash, EBag::Silver}; if (SafeTaken >= 3) break; if (!bPage) { bPage = true; Say(EJobCue::PageFound, 0, O.At); }
		const int Id = NewBag(Order_[SafeTaken++], M.At); if (!M.Bag) { M.Bag = Id; FindBag(Id)->By = -1; Say(EJobCue::BagUp, 0, M.At); } break; }
	case EDo::Smash: Counters[size_t(O.With)].State = 1; Say(EJobCue::GlassSmash, 0, Counters[size_t(O.With)].At, 1.f); H.AddNoise(O.At, 11.f); Ears(O.At, 11.f, 0); if (Quietly()) for (Civ& C : Civs) if (!C.bInside && C.At.Dist(FrontDoor) < (H.bRaining ? 5.f : 10.f)) C.Alarm += 0.35f; break;
	case EDo::BagGoods: { Counter& C = Counters[size_t(O.With)]; if (C.State > 1) break; C.State = 2; const int Id = NewBag(C.Kind, M.At); if (!M.Bag) { M.Bag = Id; FindBag(Id)->By = -1; Say(EJobCue::BagUp, 0, M.At); } break; }
	case EDo::PickBag: if (LootBag* B = FindBag(O.With)) if (B->By == -2 && !B->bLoaded && !M.Bag) { B->By = -1; M.Bag = B->Id; Say(EJobCue::BagUp, 0, B->At, 0.4f, float(int(B->Kind))); } break;
	case EDo::LoadBag: if (LootBag* B = FindBag(M.Bag)) { B->By = -2; B->bLoaded = true; B->At = CarAt; M.Bag = 0; Say(EJobCue::BagLoaded, 0, CarAt, 0.8f, float(BagsLoaded())); } break;
	case EDo::Tie: { if (M.Ropes <= 0) break;
		if (O.With < 100) { for (Guard& G : H.Guards) if (G.Id == O.With && !G.Up() && G.At.Dist(M.At) < 1.8f) { G.DownFor = -1e9f; --M.Ropes; Say(EJobCue::CivTied, G.Id, G.At); } for (Cop& C : Cops) if (C.Id == O.With && CanTie(C) && C.At.Dist(M.At) < 1.9f) { C.bTied = true; C.Pose = EPose::Tied; --M.Ropes; Say(EJobCue::CivTied, C.Id, C.At); } break; }
		for (Civ& C : Civs) if (C.Id == O.With && C.Task == ECiv::Floor && C.At.Dist(M.At) < 1.8f) { C.Task = ECiv::Tied; --M.Ropes; Say(EJobCue::CivTied, C.Id, C.At); }
		for (Cop& C : Cops) if (C.Id == O.With && CanTie(C) && C.At.Dist(M.At) < 1.9f) { C.bTied = true; C.Pose = EPose::Tied; --M.Ropes; Say(EJobCue::CivTied, C.Id, C.At); } break; }
	case EDo::SetDown: if (M.Kits > 0) { --M.Kits; Kits.push_back(Kit{NewId(), Setup.Deploy, W.Slide(M.At, Heading(M.Yaw) * 0.7f), KitMost}); Say(EJobCue::Deployed, 0, Kits.back().At, 0.2f, float(int(Setup.Deploy))); } break;
	case EDo::Trade: if (bPhone) { if (!H.bLineCut) Say(EJobCue::PhoneTaken, 0, O.At); Trade(O.With); } break;
	case EDo::Revive: { Mate& C = Crew[O.With]; if (C.Down()) { ++Result.Helped[O.With]; C.Health = T.MateHealth * 0.6f; C.HurtAgo = 0.f; C.Task = EMate::Follow; C.NextThink = 0.f; Say(EJobCue::MateUp, C.Id, C.At); Line(O.With, ELine::BackAgain, 0.f); } break; }
	case EDo::RollVan: case EDo::CutGate: Twist.Clear(*this, 0); break;
	case EDo::EnterCar: if (CarHere()) { M.bInCar = true; M.bAiming = false; CarIn = T.CarWait; for (int I = 0; I < 3; ++I) if (Crew[I].Up()) { Crew[I].Order = EOrder::Car; Crew[I].NextThink = 0.f; } Line(2, ELine::LetsGo, 0.f); } break;
	case EDo::UseDoctor: for (Kit& K : Kits) if (K.Id == O.With && K.Left > 0) { --K.Left; M.Health = T.Health; M.Downs = std::max(0, M.Downs - 1); Say(EJobCue::BagUsed, 0, K.At, 0.3f, float(K.Left)); } break;
	case EDo::UseCrate: for (Kit& K : Kits) if (K.Id == O.With && K.Left > 0) { --K.Left; for (int S = 0; S <= int(HasSecond()); ++S) M.Reserve[S] = Arms[S].Reserve; Say(EJobCue::CrateUsed, 0, K.At, 0.3f, float(K.Left)); } break;
	default: break;
	}
}

inline Pt Job::Landing(float Far) const { // where something thrown the way he looks comes down
	const Pt F = Heading(Me.Yaw); const float Want = std::clamp(Far * (Me.Pitch < 0.f ? 1.f + Me.Pitch * 0.9f : 1.f), 0.9f, Far); Pt Good = Me.At;
	for (float D = 0.3f; D <= Want; D += 0.15f) { const Pt P = Me.At + F * D; if (W.Reach(Me.At, 1.5f, P, 1.35f) < 0.999f) break; if (W.Free(P)) Good = P; }
	return Good;
}
inline void Job::ThrowBag() {
	LootBag* B = Me.Bag ? FindBag(Me.Bag) : nullptr; if (!B || Me.Busy.Do != EDo::None) return;
	B->To = Landing(T.ThrowFar); B->At = Me.At; B->By = -2; B->Fly = B->FlyTotal = 0.25f + 0.1f * B->To.Dist(Me.At); Me.Bag = 0; Say(EJobCue::BagThrown, 0, Me.At, 1.3f, float(int(B->Kind)), B->To);
}
inline void Job::UseGadget() {
	const bool bIn = W.Inside(Me.At); if (!bIn || H.Stage != EStage::Inside) return;
	if (GadgetSlot < int(H.Wren.Bag.size())) {
		const EGadget G = H.Wren.Bag[size_t(GadgetSlot)]; const bool bThrown = G == EGadget::NoiseMaker || G == EGadget::Decoy || G == EGadget::Smoke || G == EGadget::SleepGas;
		int Link = 0; if (G == EGadget::Tripwire) for (const auto& P : H.Tools.Gadgets) if (!P.second.bSpent && P.second.Type == EGadget::SleepGas && P.second.At.Dist(Me.At) < 4.f) Link = P.first;
		const bool bSetDown = G == EGadget::SleepGas && Me.Pitch < -0.6f; // looking at your feet sets the gas down for a wire
		const Pt At = G == EGadget::FuseJumper ? H.Map.Fuse() : bThrown && !bSetDown ? Landing(5.8f) : W.Slide(Me.At, Heading(Me.Yaw) * 0.9f);
		int Id = 0; for (float K = 1.f; !Id && K > 0.1f; K -= 0.1f) Id = H.PlaceGadget(size_t(GadgetSlot), Me.At + (At - Me.At) * K, Link); // a table in the way shortens the throw, it does not swallow it
		if (Id) { if (GadgetSlot >= int(H.Wren.Bag.size())) GadgetSlot = std::max(0, int(H.Wren.Bag.size()) - 1); if ((bThrown && !bSetDown) || G == EGadget::Magnet) { if (Loud()) ToolsOnCops(); H.TriggerGadget(Id); } return; }
	}
	for (const auto& P : H.Tools.Gadgets) if (!P.second.bSpent && (P.second.Type == EGadget::FuseJumper || P.second.Type == EGadget::SleepGas)) { if (Loud()) ToolsOnCops(); H.TriggerGadget(P.first); return; }
}
inline void Job::Shout() {
	Say(EJobCue::IShout, 0, Me.At, 1.6f); Ears(Me.At, 12.f, 0); if (Quietly()) H.AddNoise(Me.At, 12.f);
	if (Me.bDown || !Me.bMasked) return;
	for (Civ& C : Civs) if (C.Task != ECiv::Tied && C.Task != ECiv::Gone && !C.bSent && C.At.Dist(Me.At) < T.Shout && W.Walls(C.At, Me.At) < 2) { if (C.Task != ECiv::Floor) Say(EJobCue::CivDown, C.Id, C.At); C.Task = ECiv::Floor; C.Left = Rng.In(T.CivStay[0], T.CivStay[1]); C.Alarm = 0.f; C.bSaw = true; C.Path.clear(); }
	const Pt F = Heading(Me.Yaw);
	for (Cop& C : Cops) if (Fights(C) && C.Kind != EKind::Bulldog && C.Kind != EKind::Marksman && C.At.Dist(Me.At) < 10.f && C.Health < CopDefs[int(C.Kind)].Health * T.CopHealth * T.GiveUpHealth) {
		const Pt D = Norm(C.At - Me.At); if (D.X * F.X + D.Y * F.Y < 0.94f || !W.Sees(Me.At, EyeOfMe(), C.At, 1.2f)) continue;
		bool bAlone = true; for (const Cop& O : Cops) if (&O != &C && Fights(O) && O.At.Dist(C.At) < 7.f && W.Walls(O.At, C.At) == 0) bAlone = false;
		if (bAlone) { C.Task = ECop::Surrender; C.Path.clear(); C.Shots = 0; C.Tell = C.Throw = 0.f; Fell(C, 0); Say(EJobCue::CopGivesUp, C.Id, C.At); }
	}
}

// ---- guns ----
inline void Job::StepGuns(float Dt, bool bCan) {
	Hero& M = Me; if (M.bDown && M.Slot != LowSlot()) { M.Slot = LowSlot(); M.Switch = 0.3f; M.ReloadLeft = 0.f; }
	const GunDef& G = Gun(); int& Mag = M.Mag[M.Slot]; int& Res = M.Reserve[M.Slot];
	Motion& Go = M.Go; const float Quick = Setup.Tricks & QuickHands ? 1.33f : 1.f; Go.Aim = std::clamp(Go.Aim + (M.bAiming ? Dt : -Dt * 1.2f) / G.AimIn * Quick, 0.f, 1.f); Go.Ready = M.bSprinting || Go.Climbing() ? G.Ready : std::max(0.f, Go.Ready - Dt * Quick);
	const float Low = Go.Posture(T.Move.Eye, T.Move.EyeLow), Rest = (G.Spread + (G.SpreadAim - G.Spread) * Go.Aim) * (1.f - 0.2f * Low) + G.SpreadMove * std::min(1.5f, M.Speed / T.Move.Walk) * (1.f - 0.5f * Go.Aim) + G.SpreadMove * (M.bAir ? 1.f : 0.5f * Go.Land);
	M.Spread = M.Spread > Rest ? std::max(Rest, Rest + (M.Spread - Rest) * std::exp(-7.f * Dt) - T.SpreadFall * Dt) : std::min(Rest, M.Spread + T.SpreadFall * 1.5f * Dt);
	const bool bFire = (In.Buttons & BtnFire) != 0, bPress = bFire && !bNear, bLoad = (In.Buttons & BtnReload) != 0, bAsk = bLoad && !bAsked; bNear = bFire; bAsked = bLoad; const bool bWait = (bCan && M.Switch > 0.f) || (M.bMasked && Go.Climbing()); const auto Keep = [&](float& Soon, bool bNew, bool bHold) { Soon = bNew ? T.Move.Buffer : bHold ? Soon : std::max(0.f, Soon - Dt); }; Keep(Go.FireSoon, bPress, bWait || Go.Ready > 0.f || (G.bShells && M.ReloadLeft > 0.f)); Keep(Go.ReloadSoon, bAsk, bWait); // a tap that comes a little too early is kept, also while the other gun comes up or his hands are on a ledge
	if (!bCan || M.Switch > 0.f) { if (!bCan) M.ReloadLeft = 0.f; return; }
	if (M.ReloadLeft > 0.f) {
		if (G.bShells && Go.FireSoon > 0.f && Mag > 0) { M.ReloadLeft = Go.ReloadSoon = 0.f; Go.FireSoon = T.Move.Buffer + std::max(0.f, M.FireIn); } // the trigger ends the loading, and the tap waits for the pump
		else if ((M.ReloadLeft -= Dt * Quick) <= 0.f) {
			const int N = G.bShells ? 1 : std::min(Res, G.Magazine - Mag); Mag += std::min(N, Res); Res -= std::min(N, Res); M.ReloadLeft = 0.f; Say(G.bShells ? EJobCue::ShellIn : EJobCue::Reloaded, 0, M.At);
			if (G.bShells && Mag < G.Magazine && Res > 0) M.ReloadLeft = G.Reload; else if (G.bShells) Say(EJobCue::Reloaded, 0, M.At);
		}
		if (M.ReloadLeft > 0.f) return;
	}
	if ((Go.ReloadSoon > 0.f || (Mag <= 0 && bPress)) && Mag < G.Magazine && Res > 0) { M.ReloadLeft = G.Reload; Go.ReloadSoon = Go.FireSoon = 0.f; Say(EJobCue::Reload, 0, M.At, 1.2f, G.Reload); return; }
	if (M.FireIn > 0.f || M.bSprinting || Go.Ready > 0.f || !(G.bAuto ? bFire || Go.FireSoon > 0.f : Go.FireSoon > 0.f)) return;
	Go.FireSoon = 0.f; if (Mag <= 0) { M.FireIn = 0.3f; Say(EJobCue::DryFire, 0, M.At); return; }
	Shoot();
}
inline void Job::Shoot() {
	Hero& M = Me; const GunDef& G = Gun(); --M.Mag[M.Slot]; M.FireIn = std::min(0.f, M.FireIn) + 1.f / G.Rate; if (M.Go.ShotAgo > 0.4f) M.Go.Shot = 0; M.Go.ShotAgo = 0.f; if (!Lane.bOn) { ++Result.Shots; Result.LongShots += !IsPistol(M.Gun[M.Slot]); }
	if (Quietly() && !bFree) GoLoud(1);
	if (Lane.bOn) { Lane.bHit = Lane.bHead = Lane.bVoid = false; Slate& S = Lane.Slates[1]; ++S.Shots; if (Clock - Lane.Last > 1.6f / G.Rate + 0.35f) { Lane.Row = 0; Lane.First = Clock; } ++Lane.Row; Lane.Last = Clock; if (Lane.Row > 1 && Clock > Lane.First) S.Rate = 60.f * float(Lane.Row - 1) / (Clock - Lane.First); }
	bool bHit = false; const float Yaw = M.Yaw + M.RecoilYaw, Pitch = M.Pitch + M.RecoilPitch;
	for (int K = 0; K < G.Pellets; ++K) { const float A = Rng.In(0.f, 6.2832f), R = M.Spread * std::sqrt(Rng.Unit()); const float Was_ = DamageMine; FireRay(RayAt(M.bInCar ? M.At + Heading(M.Yaw) * 2.7f : EyeOf(M), EyeOfMe() - 0.06f, Yaw + R * std::cos(A), Pitch + R * std::sin(A)), 0, G.Body, G.Head, G, M.Gun[M.Slot]); bHit |= DamageMine > Was_; }
	if (Lane.bOn) { Slate& S = Lane.Slates[1]; if (Lane.bHit) ++S.Hits; else if (Lane.bVoid) --S.Shots; /* a round for a target that lies there counts neither way */ S.Heads += Lane.bHead; } else Result.Hits += bHit;
	const float* Path = KickPath[M.Go.Shot++ % int(std::size(KickPath))]; const float Hold = (1.f - 0.25f * M.Go.Aim) * (1.f - 0.15f * M.Go.Posture(T.Move.Eye, T.Move.EyeLow));
	M.RecoilPitch += G.KickPitch * Hold * (0.8f * Path[0] + 0.2f * Rng.In(0.f, 2.f)); M.RecoilYaw += G.KickYaw * Hold * (1.6f * Path[1] + 0.2f * Rng.In(-1.f, 1.f)); M.Spread = std::min(G.SpreadMax, M.Spread + G.SpreadShot); Ears(M.At, G.Loud, 0);
}
// One bullet from anybody. Thieves hit police and careless civilians, police hit thieves. Returns how far it went in metres.
inline float Job::FireRay(const Ray& R, int Who, float Damage, float HeadDamage, const GunDef& G, EGun Kind) {
	if (Who == 0 && Lane.bOn) { float Go = 0.f; bool bHead = false; if (const int N = LaneHit(R, Go, bHead); N >= 0 && Lane.Down[N] > 0.f) Lane.bVoid = true; else if (N >= 0) {
		const Pt End = R.From + R.Dir * Go; const float ZE = R.Z + R.Rise * Go, To9 = 9.f / std::max(1.f, Go); Say(EJobCue::Shot, 0, R.From, R.Z, float(int(Kind)), End, ZE); Say(EJobCue::HitWall, 0, End, ZE); Lane.bHit = true; Lane.bHead |= bHead; Lane.Hit = N; Lane.Age = 0.f; Lane.Beside = std::hypot(End.Y - Range::Boards[N].Y, ZE - 1.1f); Slate& S = Lane.Slates[1];
		if ((Lane.Left[N] += (bHead ? HeadDamage : Damage) * Falloff(G, Go)) >= CopDefs[int(EKind::Patrolman)].Health * T.CopHealth) { Lane.Down[N] = Range::Again; ++S.Falls; }
		if (Lane.Holes.size() < 200) Lane.Holes.push_back(Pt{(End.Y - Range::Boards[N].Y) * To9, (ZE - 1.1f) * To9}); Pt Mid; for (const Pt& P : Lane.Holes) Mid = Mid + P * (1.f / float(Lane.Holes.size())); float Sum = 0.f; for (const Pt& P : Lane.Holes) { const float L = P.Dist(Mid); Sum += L * L; } S.Group = Lane.Holes.size() < 2 ? 0.f : 200.f * std::sqrt(Sum / float(Lane.Holes.size())); return Go; } } // as wide as the holes would lie at 9 m, whichever target he takes
	const float Max = G.Far * 1.4f; const bool bThief = Who < 1 || (Who >= 100 && Who < 200); RayHit Best; Cop* C = nullptr; Civ* V = nullptr; int Thief = -1;
	if (bThief) {
		for (Cop& Q : Cops) if (Q.bUp && !Q.bLeft && !Q.bTied && Q.Task != ECop::Leave) { RayHit K = HitPerson(R, Q.At, Q.Z, Q.Tall()); if (Q.Kind == EKind::Gasser && (R.Dir.X * Q.Face.X + R.Dir.Y * Q.Face.Y) > 0.2f) { if (K.Part == EPart::Body) K.Part = EPart::Tank; else if (const RayHit B = HitTank(R, Q.At, Q.Z); B.Part != EPart::None) K = B; } if (K.Part != EPart::None && K.Along < Best.Along && K.Along < Max) { Best = K; C = &Q; } }
		if (Who == 0) for (Civ& Q : Civs) if (Q.Task != ECiv::Gone && Q.Health > 0.f) { const RayHit K = HitPerson(R, Q.At, 0.f, Q.Tall()); if (K.Part != EPart::None && K.Along < Best.Along && K.Along < Max) { Best = K; V = &Q; C = nullptr; } }
	} else {
		for (int I = 0; I < CrewSize; ++I) if (ThiefUp(I)) { const RayHit K = HitPerson(R, ThiefAt(I), I == 0 ? Me.Z : 0.f, ThiefTall(I)); if (K.Part != EPart::None && K.Along < Best.Along && K.Along < Max) { Best = K; Thief = I; } }
	}
	float Go = Best.Part != EPart::None ? Best.Along : Max; if (R.Rise < -1e-3f) Go = std::min(Go, R.Z / -R.Rise);
	const Pt To = R.From + R.Dir * Go; const float ZT = R.Z + R.Rise * Go, K = std::min(W.Reach(R.From, R.Z, To, ZT), W.Ajar(R.From, R.Z, To, ZT)), Far = Go * K; const Pt End = R.From + R.Dir * Far; const float ZE = R.Z + R.Rise * Far; const bool bLands = Best.Part != EPart::None && Go == Best.Along && (K > 0.995f || (Thief == 0 && Me.bInCar && End.Dist(Me.At) < 2.9f));
	Say(EJobCue::Shot, Who, R.From, R.Z, float(int(Kind)), End, ZE);
	if (!bLands) { if (Go * K < Max * 0.99f) Say(EJobCue::HitWall, Who, End, ZE);
		if (!bThief && ThiefUp(0)) if (const float D = SegmentDistance(Me.At, R.From, End); D < 0.9f) Say(EJobCue::NearMiss, Who, End, ZE, D);
		if (bThief) for (Cop& Q : Cops) if (Fights(Q) && SegmentDistance(Q.At, R.From, End) < 0.8f) Q.Pin = std::min(1.4f, Q.Pin + 0.25f); // bullets close by keep heads down
		return Far; }
	const float F = Falloff(G, Far);
	if (C) { const bool bStood = C->bUp; HurtCop(*C, (Best.Part == EPart::Head ? HeadDamage : Damage) * F, Best.Part, R.From, Who); Say(Best.Part == EPart::Head ? EJobCue::HitHead : EJobCue::HitBody, C->Id, End, ZE, Damage * F); if (Who == 0 && Best.Part == EPart::Head) ++Result.Heads; if (Who == 0 && bStood && !C->bUp) ++Result.ByGun[int(Kind)]; }
	else if (V) HurtCiv(*V, Who);
	else if (Thief == 0) HurtMe(Damage * F * (Best.Part == EPart::Head ? 1.4f : 1.f), Who, R.From); else if (Thief > 0) HurtMate(Thief - 1, Damage * F, Who);
	return Far;
}
inline void Job::Melee() {
	if (Me.MeleeIn > 0.f || Me.Busy.Do != EDo::None) return; Me.MeleeIn = 0.6f; Me.ReloadLeft = 0.f; Say(EJobCue::Melee, 0, Me.At); const Pt F = Heading(Me.Yaw);
	if (Quietly()) { H.Punch(); return; }
	Cop* Best = nullptr; for (Cop& C : Cops) if (Fights(C)) { const Pt D = C.At - Me.At; if (Len(D) < 1.7f && Norm(D).X * F.X + Norm(D).Y * F.Y > 0.6f && (!Best || Len(D) < Best->At.Dist(Me.At)) && W.Walls(Me.At, C.At) == 0) Best = &C; }
	if (Best) { HurtCop(*Best, T.MeleeDamage, EPart::None, Me.At, 0); Best->Recover = std::max(Best->Recover, Best->Kind == EKind::Bulldog ? 0.4f : 1.f); Best->Tell = 0.f; Best->Shots = 0; Say(EJobCue::HitBody, Best->Id, Best->At, 1.3f, T.MeleeDamage); }
}

inline void Job::HurtMe(float D, int By, Pt From) {
	Hero& M = Me; if (M.bDown || M.bTaken || Over()) return; if (M.bInCar) D *= 0.35f;
	M.HurtAgo = 0.f; HitBy = By; bDialling = false; Say(EJobCue::HitMe, By, M.At, 1.2f, D, From);
	if (M.Armour > 0.f) { const float A = std::min(M.Armour, D); M.Armour -= A; D = (D - A) * 0.5f; if (M.Armour <= 0.f) Say(EJobCue::ArmourGone, 0, M.At); }
	M.Health -= D; if (M.Health <= 0.f) { M.Health = 0.f; DropMe(); } else if (M.Health < 35.f) for (int I = 0; I < 3; ++I) if (Crew[I].Up() && Loud()) { Line(I, ELine::TheyHurtYou, 6.f); break; }
}
template <class Streets> inline void Job::StreetShots(Streets& D) {
	const float Hit = D.Me.Hurt; D.Me.Hurt = 0.f; if (Hit <= 0.f || Me.bInCar) return; const float Rest = Me.Armour > 0.f ? (Hit - std::min(Me.Armour, Hit)) * 0.5f : Hit;
	if (Me.Health - Rest <= 0.f) { Me.Health = 1.f; D.ShotDown(); } else HurtMe(Hit, D.Me.HurtBy, D.Me.HurtFrom);
}
inline void Job::DropMe() {
	Hero& M = Me; if (M.bInCar) { M.bInCar = false; M.At = W.Nearest(CarAt); }
	M.bDown = true; if (M.Go.Climbing()) M.At = M.Last = M.Climb > 0.5f ? M.Go.To : M.Go.From; ++M.Downs; ++Result.Downs; M.DownLeft = T.DownTime; M.ReviveFor = 0.f; M.Busy = {}; M.ReloadLeft = 0.f; M.Slot = LowSlot(); M.Switch = 0.4f; H.Cancel(); if (M.Mag[M.Slot] == 0) M.Mag[M.Slot] = std::min(6, Gun().Magazine);
	if (LootBag* B = M.Bag ? FindBag(M.Bag) : nullptr) { B->By = -2; B->At = M.At; } M.Bag = 0;
	{ EKind By = EKind::Patrolman; for (const Cop& C : Cops) if (C.Id == HitBy) By = C.Kind; bool bBy = false, bGone = false; for (const Mate& Q : Crew) bBy |= Q.Up() && Q.At.Dist(M.At) < 9.f, bGone |= Q.Task == EMate::Arrested; FellTo = HitBy == -2 ? ELoss::Gassed : By == EKind::Bulldog ? ELoss::ToBulldog : By == EKind::Marksman ? ELoss::ToMarksman : !W.Inside(M.At) && !bBy && Helpers() ? ELoss::AloneOutside : Helpers() ? ELoss::NobodyUp : bGone ? NoTrade(ELoss::PartnersTaken) : ELoss::PartnersDown; HitBy = 0; }
	Say(EJobCue::IAmDown, 0, M.At, 0.5f, float(M.Downs)); if (Quietly()) GoLoud(0);
	if (M.Downs > T.DownsAllowed) M.DownLeft = 0.01f; // out of luck: they take him
}
inline void Job::RaiseMe(float Health) { Me.bDown = false; Me.bTaken = false; Me.Health = Health; Me.Armour = T.Armour * 0.5f; Me.HurtAgo = 0.f; Me.ReviveFor = 0.f; Breath = T.UpBreath; Say(EJobCue::IAmUp, 0, Me.At); } // they lower their guns for a moment, as when one of the crew falls

} // namespace nr
