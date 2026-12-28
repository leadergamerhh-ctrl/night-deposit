// The browser playtest runs the same rules as the Unreal game: this file only passes messages across.
#include "NRHeist.h"
#include "NRSave.h"
#include <emscripten/emscripten.h>
#include <memory>
#define API extern "C" EMSCRIPTEN_KEEPALIVE
using namespace nr;

static std::unique_ptr<Heist> H;
static GossipNet City;                       // who knows what, kept from night to night
static constexpr int Shop = 0, OwnerId = 90; // the owner runs the shop and decides how it prepares
static float Out[256];
static int Night = 0, LastCues = 0;
static std::string Text;

static void Settle() { if (!City.Find(OwnerId)) City.Add(OwnerId, Shop, 1); for (int K = 91; K < 95; ++K) if (!City.Find(K)) City.Add(K, K == 91 ? Shop : -1, K < 93 ? 1 : -1); }

API void nr_forget() { City = GossipNet(); Night = 0; Settle(); }
API int nr_counters() { Settle(); int M = 0; for (ECounter C : City.Counters(Shop)) M |= 1 << int(C); return M; }
API float nr_belief(int Fact) { return City.VenueBelief(Shop, EFact(Fact)); }
API void nr_rest(int Nights) { Settle(); City.PassTime(24.f * float(Nights)); Night += Nights; } // lie low: people forget
API int nr_night() { return Night; }

API void nr_start(int Seed, int Level, int Bag) { // Bag: one hex digit per gadget, 1-based
	Settle();
	std::vector<EGadget> B; for (; Bag; Bag >>= 4) B.push_back(EGadget((Bag & 15) - 1));
	H = std::make_unique<Heist>(uint32_t(Seed), EHardness(Level), B, City.Counters(Shop)); LastCues = 0;
}
API void nr_way(int W) { H->ChooseWay(EWay(W)); }
API void nr_move(float X, float Y, float Dt, int Sprint) { H->Move(Pt{X, Y}, Dt, Sprint != 0); }
API void nr_look(float X, float Y) { H->Wren.Face = Pt{X, Y}; }
API void nr_crouch(int On) { H->Wren.bCrouched = On != 0; }
API int nr_use() { return H->Use(); }
API void nr_cancel() { H->Cancel(); }
API int nr_turn(int Dir) { return int(H->Turn(Dir)); }
API int nr_handle() { return H->PullHandle(); }
API int nr_place(int Slot, float X, float Y, int Link) { return H->PlaceGadget(size_t(Slot), Pt{X, Y}, Link); }
API void nr_trigger(int Id) { H->TriggerGadget(Id); }
API void nr_block(int On) { H->SetBlock(On != 0); }
API int nr_punch() { return H->Punch(); }
API int nr_shove() { return H->Shove(); }
API int nr_shoot() { return H->Shoot(); }
API int nr_walls(float X, float Y, float Z, float W) { return H ? H->Map.Walls(Pt{X, Y}, Pt{Z, W}) : 0; }
API int nr_sees(float X, float Y, float A, float Z, float W, float B) { return H->Map.Sees(Pt{X, Y}, A, Pt{Z, W}, B); }
API int nr_lands(float X, float Y) { return H->Map.Lands(Pt{X, Y}); }
API void nr_calm() { for (Guard& G : H->Guards) { G.Task = ETask::Down; G.DownFor = -999.f; } } // for pictures and tests
API int nr_path(float X, float Y, float Z, float W, float* Out, int Max) { const auto P = H->Map.Path(H->Map.Nearest(Pt{X, Y}), H->Map.Nearest(Pt{Z, W})); int N = 0; for (const Pt& Q : P) if (N < Max) { Out[N * 2] = float(Q.X); Out[N * 2 + 1] = float(Q.Y); ++N; } return N; } // for the test player
API void nr_noise(float X, float Y, float Loud) { H->MakeNoise(Pt{X, Y}, Loud); } // a gramophone, a radio: anything in the room can be a lure
API int nr_covers(float* Into) { int N = 0; for (const auto& C : pawnshop::Cover) { Into[N * 2] = C.X; Into[N * 2 + 1] = C.Y; ++N; } return N; }
API float nr_due(float X, float Y) { return H->DueAt(Pt{X, Y}); } // seconds until the round comes back to this spot
API int nr_combo(int K) { return H->Combo[size_t(K)]; } // for the note on the blotter
API int nr_learned() { int M = 0; for (const auto& L : H->Learned) for (EFact F : L.second) M |= 1 << int(F); return M; } // what they would tell Moreau if you left now
API void nr_tick(float Dt) { H->Tick(Dt); }

// One flat picture of the world for the view. Layout is mirrored in game.js.
API float* nr_state() {
	const Thief& W = H->Wren; float* P = Out; auto Put = [&](float V) { *P++ = V; };
	const Offer O = H->Nearby();
	Put(float(int(H->Stage))); Put(H->Clock); Put(W.At.X); Put(W.At.Y); Put(W.Speed); Put(W.bCrouched); Put(W.bSprinting); Put(float(W.Health)); // 0..7
	Put(float(W.Bullets)); Put(float(W.Cash)); Put(W.Stamina); Put(float(int(W.Busy))); Put(W.BusyTotal > 0 ? 1.f - W.BusyLeft / W.BusyTotal : 0.f); Put(H->Heat()); Put(H->LightOnThief()); Put(H->Loudness()); // 8..15
	Put(H->Hidden()); Put(H->AtSafe()); Put(float(H->Safe.At())); Put(float(H->Safe.Progress())); Put(H->Whisper()); Put(H->bSafeOpened); Put(H->Map.Power[1]); Put(H->Map.Power[2]); // 16..23
	Put(H->bPoliceCalled); Put(H->PoliceIn); Put(H->bBell); Put(H->bTrain); Put(H->bRaining); Put(H->bLineCut); Put(float(int(O.Act))); Put(float(O.With)); // 24..31
	Put(O.Seconds); Put(W.Stun); Put(W.bBlocking); Put(float(H->T.ThiefHealth)); Put(float(H->LootLeft())); Put(float(int(H->Way))); Put(float(W.Bag.size())); Put(float(H->Guards.size())); // 32..39
	for (int K = 0; K < 4; ++K) Put(K < int(W.Bag.size()) ? float(int(W.Bag[size_t(K)])) : -1.f); // 40..43
	for (int K = 0; K < 3; ++K) Put(H->Map.Doors[size_t(K)].bOpen); // 44..46
	for (int K = 0; K < 3; ++K) Put(H->WayOpened[size_t(K)]);       // 47..49
	for (int K = 0; K < 4; ++K) Put(H->Taken[size_t(K)]);           // 50..53
	P = Out + 56;
	for (size_t K = 0; K < H->Guards.size() && K < 6; ++K, P = Out + 56 + 14 * K) {
		const Guard& G = H->Guards[K]; Put(float(G.Id)); Put(G.At.X); Put(G.At.Y); Put(G.Face.X); Put(G.Face.Y); Put(float(int(G.Task))); Put(G.Mind.Level); Put(float(int(G.Mind.Mind)));
		Put(G.WindUp); Put(G.Stagger); Put(G.SeenNow); Put(G.bPolice); Put(G.bAiming); Put(float(G.Toughness));
	}
	P = Out + 140; int N = 0; // gadgets lying about
	for (const auto& G : H->Tools.Gadgets) { if (N++ >= 16) break; Put(float(G.first)); Put(float(int(G.second.Type))); Put(G.second.At.X); Put(G.second.At.Y); Put(G.second.bSpent); }
	Out[139] = float(std::min(N, 16));
	return Out;
}
// What happened since the last call: kind, who, x, y.
API int nr_cues(float* Into, int Max) {
	int N = 0; for (const Cue& C : H->Cues) { if (N >= Max) break; Into[N * 4] = float(int(C.What)); Into[N * 4 + 1] = float(C.Who); Into[N * 4 + 2] = C.At.X; Into[N * 4 + 3] = C.At.Y; ++N; }
	H->Cues.clear(); return N;
}
// The night is over: guards tell the owner, the owner tells whoever phones. Returns the facts witnessed as bits.
API int nr_finish() {
	int Seen = 0; for (const auto& L : H->Learned) for (EFact F : L.second) Seen |= 1 << int(F);
	const int Base = 100 + Night * 10; // tonight's watchmen are new people in the city
	for (const auto& L : H->Learned) { City.Add(Base + L.first, Shop, 1); for (EFact F : L.second) City.Witness(Base + L.first, F, Night); }
	for (const auto& L : H->Learned) { City.Meet(Base + L.first, OwnerId); City.Meet(Base + L.first, 91); }
	City.PassTime(8.f); City.Phone(OwnerId, 92); City.Meet(92, 93); City.PassTime(16.f); City.Meet(OwnerId, 91);
	for (const auto& L : H->Learned) City.Silence(Base + L.first); // they do not work every night; only what they passed on counts
	++Night; return Seen;
}
// Saving uses the game's own checked format, so a damaged save is refused instead of half-loaded.
API const char* nr_save(int Cash) {
	SaveGame S; S.Cash = Cash; S.Heat = 0.f; S.VaultsRobbed.clear(); for (int K = 0; K < Night; ++K) S.VaultsRobbed.insert(K);
	for (const auto& P : City.All()) if (!P.second.Knows.empty()) S.Memory[P.first] = P.second.Knows;
	Text = WriteSave(S); return Text.c_str();
}
API int nr_load(const char* Saved) { // returns the cash, or -1
	SaveGame S; if (!ReadSave(Saved, S)) return -1;
	City = GossipNet(); Settle(); Night = int(S.VaultsRobbed.size());
	for (const auto& P : S.Memory) { if (!City.Find(P.first)) { City.Add(P.first, Shop, 1); City.Silence(P.first); } City.Find(P.first)->Knows = P.second; }
	return S.Cash;
}
