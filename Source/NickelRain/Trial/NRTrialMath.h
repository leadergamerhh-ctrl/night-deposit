// The small Unreal test: the one place where numbers of the rules become numbers of Unreal, and back. No engine code; Tests/trial_check.cpp proves it.
// Rules: metres, x east, y north, z up, radians, turns to the left count up, a direction angle of 0 looks along +y.
// Unreal: centimetres, x east, y SOUTH, z up, degrees, turns to the right count up, a yaw of 0 looks along +x.
#pragma once
#include <algorithm>
#include <cmath>

namespace nrt {

constexpr double Degree = 57.295779513082321;
struct Place { double X = 0.0, Y = 0.0, Z = 0.0; };
struct Turn { double Pitch = 0.0, Yaw = 0.0, Roll = 0.0; }; // in the order of FRotator

inline double Round(double A) { A = std::fmod(A + 180.0, 360.0); return A < 0.0 ? A + 180.0 : A - 180.0; } // degrees, -180 up to 180

inline Place ToUnreal(double X, double Y, double Z) { return {X * 100.0, -Y * 100.0, Z * 100.0}; }
inline Place ToRules(const Place& P) { return {P.X * 0.01, -P.Y * 0.01, P.Z * 0.01}; }

// where somebody or a car looks. The nose of every car model lies along +x, so the same angle turns the model
inline double YawToUnreal(double Yaw) { return Round(-(Yaw * Degree) - 90.0); }
inline double YawToRules(double Yaw) { return Round(-Yaw - 90.0) / Degree; }
// a turn of something about itself, such as front wheels or a door leaf: no direction, so nothing is added
inline double SpinToUnreal(double A) { return -A * Degree; }
// nose up and lean to the right count up in both worlds
inline Turn TurnToUnreal(double Pitch, double Yaw, double Roll) { return {Pitch * Degree, YawToUnreal(Yaw), Roll * Degree}; }

// The rules and the browser measure how high the picture reaches, Unreal how wide. Wide: width of the picture through its height.
inline double Across(double Up, double Wide) { return 2.0 * std::atan(std::tan(Up / Degree * 0.5) * std::max(0.1, Wide)) * Degree; }
inline double UpFrom(double Side, double Wide) { return 2.0 * std::atan(std::tan(Side / Degree * 0.5) / std::max(0.1, Wide)) * Degree; }

} // namespace nrt
