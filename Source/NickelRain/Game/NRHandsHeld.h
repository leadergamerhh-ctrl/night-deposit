// What he holds without a mask and without a gun: the camera in both hands, a sausage in the left one. Times and places only, no Unreal. NRHandsHeld.cpp draws it, NRScreenHud.h what he sees through the finder.
#pragma once
#include "Game/NRHandsRig.h"

namespace nrh {

struct Pocket {
	int Want = 0, Left = 8;                           // Want: 0 the camera is away, 1 in his hands, 2 at his eye, as nr::SpyShow::Camera. Left: pictures
	int TapAt = 0;                                    // where his tap hangs: 0 nowhere, 1 behind Moreau's, 2 behind the bank
	double Work = -1, Ear = 0; bool bListen = false, bStill = false; // Work: 0..1 while he hangs the tap on the wall, else below 0. Ear: how far the receiver is up. bStill: testers, the work stands still
	double Stash = -1; bool bTakes = false;           // he hides a parcel: 0..1, below 0 nothing. bTakes: the other way, he takes it back
	bool bSausage = false, bShoot = false, bEvery = false; // bEvery: for a measure, a picture in every frame. bShoot: the screen takes the picture in this frame
	double Out = 0, Up = 0, Wound = 1, Ring = 0, Blink = 0, Card = 99, Snack = 0, Angle = 0; // Card: seconds since the picture. Angle: of the wheel
	bool bWinds = false;
	static constexpr double TapTime = 5, OutTime = .5, UpTime = .25, WindTime = .8, StashTime = 1.5;
	static constexpr double StashGone = .72;          // from here on the parcel lies where he hides it
	double Down() const { return bWinds ? std::sin(Pi * Smooth(Wound)) : 0; }                // while he turns the film the camera sinks from the eye
	double AtEye() const { return Smooth(Up) * (1 - Smooth(Down() * 2)); }                   // 1: he looks through it
	bool Any() const { return Out > 0 || Snack > 0 || Ear > 0 || Work >= 0 || Stash >= 0; }
	double Pushed() const { return bTakes ? 1 - Stash : Stash; }
	void Snap() { if (Up < .95 || Wound < 1 || Left <= 0) return; --Left; Wound = 0; Blink = 1; Card = 0; bShoot = true; }
	void Wind() { if (Wound < 1 && !bWinds) { bWinds = true; Wound = 1e-6; } }
	void Step(double Dt, bool bMay) {
		const auto To = [Dt](double& V, double Aim, double Time) { V = V < Aim ? std::min(Aim, V + Dt / Time) : std::max(Aim, V - Dt / Time); };
		if (Stash >= 0 && (!bMay || (!bStill && (Stash += Dt / StashTime) >= 1))) Stash = -1;
		const int W = bMay && Stash < 0 ? Want : 0; if (W < 2 || Out >= 1) To(Up, W == 2 ? 1 : 0, UpTime); if (Up <= 0 || W > 0) To(Out, W > 0 ? 1 : 0, OutTime);
		if (Work >= 0) { if (!bMay) Work = -1; else if (!bStill && (Work += Dt / TapTime) >= 1) Work = -1; } To(Ear, bMay && bListen && Out <= 0 && Work < 0 ? 1 : 0, .45); To(Snack, bMay && bSausage && Out <= 0 && Ear <= 0 && Work < 0 ? 1 : 0, .35); To(Blink, 0, .38); Card += Dt;
		if (bWinds) { Angle += Dt / WindTime * 4.2 * std::fabs(std::sin(Wound * Pi * 3)); if ((Wound += Dt / WindTime) >= 1) { Wound = 1; bWinds = false; } } }
};
inline Pocket Pocket_;

/** A hand round a bar: z is the bar and points where the thumb is, the wrist lies to the side (right hand +x, left -x), y is the back of the hand. Found for the crowbar, see Arms::Pry. */
inline Pose Fist(bool bLeft, const Pose& Bar, double Turn) {
	const Quat Q = Quat::About({0, 1, 0}, Pi) * Quat{-.701, -.056, -.126, .700}; const Pose On = Bar * Pose{{}, Quat::About({0, 0, 1}, bLeft ? -Turn : Turn)};
	return bLeft ? On * Pose{{-.067, .030, -.045}, {-Q.Y, -Q.X, Q.W, Q.Z}} : On * Pose{{.067, .030, -.045}, Q}; }

struct Hold { double X, Y, Z, Turn, Lean, Bend, Thumb; }; // where the bar lies in the thing, how the hand is turned round it and along it, how far fingers and thumb are bent
inline Hold Holds_[8] = {{.060, .012, 0, -1.15, .5, .6, .2}, {-.060, .012, 0, -1.15, -.5, .6, .2}, {0, 0, 0, 0, 0, .85, .7}, {0, 0, -.045, 0, 0, .75, .6}, {-.060, -.012, .020, -.9, -.4, .5, .3}, {.140, .020, .020, -1.2, -.3, .55, .75}, {.128, .020, .010, -1.45, .15, .30, .35}, {-.128, .020, .010, -1.45, -.15, .30, .35}}; // camera right, camera left, sausage, receiver, the tap left and right, the parcel right and left

} // namespace nrh
