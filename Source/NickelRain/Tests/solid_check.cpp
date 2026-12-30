// Is what stops the player where it is drawn? Built and run by Tools/check_solid.py, which writes every triangle of Unreal's models below 3.4 m. Unreal reads this file too, but finds nothing in it: NR_SOLID_CHECK is only set there.
#ifdef NR_SOLID_CHECK
#include "Game/NRGameView.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <string>
using namespace nr;

struct V3 { float X, Y, Z; };
static V3 operator-(V3 A, V3 B) { return {A.X - B.X, A.Y - B.Y, A.Z - B.Z}; }
static V3 operator+(V3 A, V3 B) { return {A.X + B.X, A.Y + B.Y, A.Z + B.Z}; }
static V3 operator*(V3 A, float K) { return {A.X * K, A.Y * K, A.Z * K}; }
static float Dot3(V3 A, V3 B) { return A.X * B.X + A.Y * B.Y + A.Z * B.Z; }
static float Long(V3 A) { return std::sqrt(Dot3(A, A)); }
static float ToLine(V3 P, V3 A, V3 B) { const V3 E = B - A; const float L = Dot3(E, E); return Long(A + E * (L > 0.f ? std::clamp(Dot3(P - A, E) / L, 0.f, 1.f) : 0.f) - P); }
static float ToTriangle(V3 P, V3 A, V3 B, V3 C) { // from a point to the nearest place of a triangle
	const V3 U = B - A, V = C - A, N{U.Y * V.Z - U.Z * V.Y, U.Z * V.X - U.X * V.Z, U.X * V.Y - U.Y * V.X}; const float S = Dot3(N, N); float D = std::min({ToLine(P, A, B), ToLine(P, B, C), ToLine(P, C, A)}); if (S < 1e-12f) return D;
	const float H = Dot3(P - A, N) / S; const V3 W = P - N * H - A; const auto Dot = [](V3 K, V3 L) { return double(K.X) * double(L.X) + double(K.Y) * double(L.Y) + double(K.Z) * double(L.Z); }; // doubles: strips of 6 m by 6 mm are among them
	const double UU = Dot(U, U), UV = Dot(U, V), VV = Dot(V, V), WU = Dot(W, U), WV = Dot(W, V), Q = UU * VV - UV * UV, S1 = (VV * WU - UV * WV) / Q, T1 = (UU * WV - UV * WU) / Q;
	return S1 >= 0. && T1 >= 0. && S1 + T1 <= 1. ? std::fabs(H) * std::sqrt(S) : D;
}

struct Drawn {
	static constexpr float Cell = 0.5f, Dot_ = 0.05f, Low = 0.45f, High = 1.7f; static constexpr float X0 = district::MinX - 4.f, Y0 = district::MinY - 4.f; static constexpr int NX = int((district::MaxX - district::MinX + 8.f) / Cell), NY = int((district::MaxY - district::MinY + 8.f) / Cell), MX = NX * 10, MY = NY * 10;
	struct Tri { V3 P[3]; int Of; }; std::vector<Tri> T; std::vector<std::vector<int>> In; std::vector<std::string> Names; std::vector<bool> Mark; // Mark: something is drawn here between knee and head
	void Load(const std::string& Folder) {
		std::ifstream N(Folder + "/names.txt"); for (std::string S; std::getline(N, S);) Names.push_back(S);
		std::ifstream F(Folder + "/town.bin", std::ios::binary); float R[10]; In.resize(size_t(NX * NY)); Mark.resize(size_t(MX) * size_t(MY));
		while (F.read(reinterpret_cast<char*>(R), sizeof R)) {
			const Tri Q{{{R[0], R[1], R[2]}, {R[3], R[4], R[5]}, {R[6], R[7], R[8]}}, int(R[9])}; const int I = int(T.size()); T.push_back(Q);
			const auto Span = [&](float V3::*A, float O, float C, int Most, int& Lo, int& Hi) { Lo = std::max(0, int(std::floor((std::min({Q.P[0].*A, Q.P[1].*A, Q.P[2].*A}) - O) / C))); Hi = std::min(Most - 1, int(std::floor((std::max({Q.P[0].*A, Q.P[1].*A, Q.P[2].*A}) - O) / C))); };
			int A, B, C, D; Span(&V3::X, X0, Cell, NX, A, B); Span(&V3::Y, Y0, Cell, NY, C, D); if ((B - A) * (D - C) > 20000) continue; // the ground under everything
			for (int Y = C; Y <= D; ++Y) for (int X = A; X <= B; ++X) In[size_t(Y * NX + X)].push_back(I);
			V3 S[9]; const int M = Band(Q, Low - 0.15f, High + 0.6f, S); if (M < 2) continue; // floors lie between -0.13 and 0.54
			const float L = std::max({Long(Q.P[1] - Q.P[0]), Long(Q.P[2] - Q.P[1]), Long(Q.P[0] - Q.P[2])}); const int K = int(L / 0.04f) + 1;
			for (int J = 1; J + 1 < std::max(M, 3); ++J) for (int U = 0; U <= K; ++U) for (int W = 0; W + U <= K; ++W) { const V3 P = S[0] + (S[J] - S[0]) * (float(U) / float(K)) + (S[std::min(J + 1, M - 1)] - S[0]) * (float(W) / float(K)); const int X = int((P.X - X0) / Dot_), Y = int((P.Y - Y0) / Dot_); if (X >= 0 && Y >= 0 && X < MX && Y < MY) Mark[size_t(Y) * size_t(MX) + size_t(X)] = true; }
		}
	}
	static int Band(const Tri& Q, float Z0, float Z1, V3* O) { // the part of a triangle between two heights
		int N = 3; for (int I = 0; I < 3; ++I) O[I] = Q.P[I];
		for (int S = 0; S < 2; ++S) { V3 W[9]; int M = 0; for (int I = 0; I < N; ++I) { const V3 U = O[I], V = O[(I + 1) % N]; const float A = S ? Z1 - U.Z : U.Z - Z0, B = S ? Z1 - V.Z : V.Z - Z0; if (A >= 0.f) W[M++] = U; if ((A >= 0.f) != (B >= 0.f)) W[M++] = U + (V - U) * (A / (A - B)); } N = M; for (int I = 0; I < N; ++I) O[I] = W[I]; }
		return N;
	}
	template <class F> void Each(Pt P, float R, F Do) const { for (int Y = std::max(0, int((P.Y - R - Y0) / Cell)); Y <= std::min(NY - 1, int((P.Y + R - Y0) / Cell)); ++Y) for (int X = std::max(0, int((P.X - R - X0) / Cell)); X <= std::min(NX - 1, int((P.X + R - X0) / Cell)); ++X) for (int I : In[size_t(Y * NX + X)]) Do(I); }
	bool Any(Pt P, float R) const { const int X = int((P.X - X0) / Dot_), Y = int((P.Y - Y0) / Dot_), K = int(R / Dot_) + 1; for (int J = Y - K; J <= Y + K; ++J) for (int I = X - K; I <= X + K; ++I) if (I >= 0 && J >= 0 && I < MX && J < MY && Mark[size_t(J) * size_t(MX) + size_t(I)]) return true; return false; }
	float Near(V3 P, float R, int& Which) const { float B = R; Which = -1; Each({P.X, P.Y}, R, [&](int I) { const Tri& Q = T[size_t(I)]; if (std::min({Q.P[0].Z, Q.P[1].Z, Q.P[2].Z}) > P.Z + B || std::max({Q.P[0].Z, Q.P[1].Z, Q.P[2].Z}) < P.Z - B) return; if (const float D = ToTriangle(P, Q.P[0], Q.P[1], Q.P[2]); D < B) { B = D; Which = Q.Of; } }); return B; }
	float Side(Pt P, float Z0, float Z1, float R, int& Which) const { // level distance to what is drawn between two heights
		float B = R; Which = -1; const V3 O{P.X, P.Y, 0.f};
		Each(P, R, [&](int I) { const Tri& Q = T[size_t(I)]; if (std::min({Q.P[0].X, Q.P[1].X, Q.P[2].X}) > P.X + B || std::max({Q.P[0].X, Q.P[1].X, Q.P[2].X}) < P.X - B || std::min({Q.P[0].Y, Q.P[1].Y, Q.P[2].Y}) > P.Y + B || std::max({Q.P[0].Y, Q.P[1].Y, Q.P[2].Y}) < P.Y - B) return;
			V3 S[9]; const int N = Band(Q, Z0, Z1, S); if (N < 1) return; for (int K = 0; K < N; ++K) S[K].Z = 0.f; float D = Long(S[0] - O); for (int K = 1; K < N; ++K) D = std::min(D, ToLine(O, S[K - 1], S[K])); for (int K = 1; K + 1 < N; ++K) D = std::min(D, ToTriangle(O, S[0], S[K], S[K + 1])); if (D < B) { B = D; Which = Q.Of; } });
		return B;
	}
};

struct Found { Pt At; float D; int Of; float Z = 0.f; };
static int Told = 0;
static void Tell(const char* What, std::vector<Found>& L, const Drawn& A, bool bFar, size_t Most) { // spots of 1.2 m, worst first
	std::sort(L.begin(), L.end(), [&](const Found& P, const Found& Q) { return bFar ? P.D > Q.D : P.D < Q.D; }); std::vector<Found> G;
	for (const Found& F : L) { bool bNew = true; for (const Found& H : G) bNew &= H.At.Dist(F.At) > 1.2f; if (bNew) G.push_back(F); }
	std::printf("%s %s: %zu spots", G.size() > Most ? "FAIL" : "PASS", What, G.size()); if (Most) std::printf(", at most %zu", Most); std::printf("\n"); Told += G.size() > Most;
	for (size_t I = 0; I < std::min<size_t>(G.size(), std::getenv("NR_ALL") ? 9999 : Most && G.size() <= Most ? 3 : 25); ++I) std::printf("     %.2f, %.2f, %.2f: %.3f m, %s\n", double(G[I].At.X), double(G[I].At.Y), double(G[I].Z), double(G[I].D), G[I].Of < 0 ? "nothing" : A.Names[size_t(G[I].Of)].c_str());
}

int main(int, char** V) {
	Drawn A; A.Load(V[1]); JobSetup S; S.Seed = 5; Job J(S); World& W = J.W; for (size_t K = 0; K < W.Cars().size(); ++K) W.Leave(int(K)); W.bShutterOpen = W.bBackOpen = true; for (auto& D : W.Shop.Doors) D.bOpen = true; W.Settle();
	const auto Solid = [&W](float X, float Y, float Z) { return std::min({W.Gap({X, Y}, Z, 0.3f), nrfx::ShopGap(X, Y, Z, 0.3f), nrt::RailGap(X, Y, Z, 0.3f)}); }; // what the eye of the game asks
	std::vector<Found> Eye, Body, Air, Lean, Climb; long N = 0, Presses = 0, Leans = 0, Climbs = 0; float Least = 9.f; constexpr float Grid = 0.1f; std::printf("%zu triangles below 3.4 m\n", A.T.size());
	uint32_t Dice = 77; const auto Any = [&Dice] { Dice = Dice * 1664525u + 1013904223u; return float(Dice >> 16) / 65536.f; };
	const auto Heads = [&](Pt P, float F) { for (int S = 0; S < 24; ++S) { const float U = (float(S) + Any()) * 0.2617994f, H = S % 3 == 0 ? 1.62f : S % 3 == 1 ? 0.98f : 0.98f + 0.64f * Any(); int O = -1; ++Leans; // leaning, turning while he leans, the sway of his steps: the head may be anywhere so far from him, where the eye of the game lets it
		nrt::Sight G; G.X = P.X; G.Y = P.Y; G.Z = F + H; nrg::HeadTo(G, P.X + std::cos(U) * 0.38f, P.Y + std::sin(U) * 0.38f, F + H, Solid); const int M = int(P.Dist({G.X, G.Y}) / 0.03f) + 1; // on the whole way there, so that he is not found deep in something either
		for (int I = 1; I <= M; ++I) { const Pt Q = P + (Pt{G.X, G.Y} - P) * (float(I) / float(M)); if (const float E = A.Near({Q.X, Q.Y, G.Z}, 0.03f, O); O >= 0) { Lean.push_back({Q, E, O, G.Z}); break; } } } };
	for (float Y = district::MinY + 0.05f; Y < district::MaxY; Y += Grid) for (float X = district::MinX + 0.05f; X < district::MaxX; X += Grid) {
		const Pt P{X, Y}; if (!W.Free(P) || !W.Linked(P)) continue; ++N; const bool bIn = W.Inside(P); const float F = W.Floor(P, 0.6f); int O = -1;
		if (!bIn && A.Any(P, 0.1f)) if (const float D = A.Side(P, F + Drawn::Low, F + Drawn::High, 0.09f, O); O >= 0) Body.push_back({P, D, O});
		bool bAir = false; for (int K = 0; K < 8; ++K) {
			const Pt D{std::cos(float(K) * 0.7853982f), std::sin(float(K) * 0.7853982f)}; if (W.Free(P + D * 0.11f)) continue;
			Pt Q = P; for (int I = 0; I < 24 && W.Free(Q + D * 0.005f); ++I) Q = Q + D * 0.005f; // on until something stops him
			++Presses; if (const float E = A.Near({Q.X, Q.Y, W.Floor(Q, 0.6f) + 1.62f}, 0.05f, O); O >= 0) { Least = std::min(Least, E); if (E < 0.03f) Eye.push_back({Q, E, O}); }
			Heads(Q, F);
			if (const auto V = W.Over(Q, D, F); V.bOk) { ++Climbs; const int M = int(Q.Dist(V.To) / 0.02f) + 1; for (int S = 0; S <= M; ++S) { const Pt G = Q + (V.To - Q) * (float(S) / float(M)); if (const float E = A.Near({G.X, G.Y, F + 1.5f}, 0.03f, O); O >= 0) Climb.push_back({G, E, O}); } } // over it, the head as high as it is then at the least
			if (!bIn && !bAir) if (const float E = A.Side(Q, F + 0.1f, F + 1.9f, 1.5f, O); E > World::Body + 0.55f) { bAir = true; Air.push_back({Q, E, O}); }
		}
		if (!W.Free(P, 0.5f)) { const Pt Q = P + Pt{Any() - 0.5f, Any() - 0.5f} * Grid; if (W.Free(Q)) Heads(Q, W.Floor(Q, 0.6f)); }
	}
	std::printf("%ld places he can stand, %ld times pressed against something, eye never nearer than %.3f m\n", N, Presses, double(Least));
	Tell("the eye nearer than 3 cm to something drawn", Eye, A, false, 0); std::printf("%ld times leaning, %ld climbs\n", Leans, Climbs); Tell("the eye nearer than 3 cm to something drawn, leaning", Lean, A, false, 0); Tell("the eye nearer than 3 cm to something drawn, climbing", Climb, A, false, 0);
	Tell("the middle of the body nearer than 9 cm to something drawn, knee to head", Body, A, false, 0); Tell("stopped with more than 0.55 m of nothing before his chest", Air, A, true, 0);
	std::printf("%s\n", Told ? "FAILED" : "PASSED: what stops him is where it is drawn"); return Told != 0;
}
#endif
