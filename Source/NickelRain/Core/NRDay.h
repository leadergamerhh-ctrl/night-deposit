// Night Deposit core: the clock of the city. A whole day takes 24 minutes, 8 of daylight and 16 of night, because the night is the heart of the game.
//   CityClock C;  each step: C.Step(Dt, bHeld);   bHeld in a job, a hunt or a cinematic sequence: then the clock stands and the morning cuts nothing off
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace nr {

enum class EDayPart : uint8_t { Night, Morning, Day, Dusk, Count };
constexpr const char* PartNames[] = {"Night", "Morning", "Day", "Dusk"};
enum class EStore : uint8_t { Moreau, Cafe, Hotel, Newsstand, Hardware, GunSeller, Scrapyard, Count };
struct Hours { float Open, Shut; const char* Name; bool bLate; bool bRob = true; }; // hours of the day, Shut may be after midnight. bLate: still serves somebody when it is dark, and is robbed all the same. Everything else is robbed only when it is shut. bRob: can be robbed at all
constexpr Hours StoreHours[] = {{8.f, 20.f, "Moreau's pawnshop", false}, {6.f, 5.f, "Comet cafe", true}, {0.f, 24.f, "the hotel", true}, {6.f, 5.f, "the newsstand", true},
	{8.f, 18.f, "the hardware shop", false, false}, {21.f, 5.f, "the gun seller", false, false}, {7.f, 19.f, "the scrapyard", false, false}}; // one rule for all that can be robbed: eight in the evening to five in the morning. The Comet and the newsstand rest only from five to six: the quiet way to rob them needs somebody who looks away
static_assert(sizeof(StoreHours) / sizeof(StoreHours[0]) == size_t(EStore::Count) && sizeof(PartNames) / sizeof(PartNames[0]) == size_t(EDayPart::Count));

// Where one buys. He stands before the counter in the open door and looks at Face. The car wash is his own place (EBusiness::CarWash) and keeps no hours: its Store is Count. The map has the same places, kind 9, and comes first (Drive::ShopNear)
struct StoreSpot { EStore Store; const char* Id; float X, Y, FaceX, FaceY; static constexpr float Reach = 1.6f; };
constexpr StoreSpot StoreSpots[] = {{EStore::Hardware, "shop_tools", -66.54f, -19.4f, 0.f, -1.f}, {EStore::GunSeller, "shop_guns", -64.94f, -55.5f, 0.f, -1.f}, {EStore::Scrapyard, "shop_scrap", 61.9f, -41.32f, 1.f, 0.f}, {EStore::Count, "shop_wash", -62.f, 27.f, -1.f, 0.f}};
struct StoreFront { int Store = -1; bool bWash = false, bOpen = false, bWanted = false; float OpensAt = 0.f, X = 0.f, Y = 0.f; explicit operator bool() const { return Store >= 0 || bWash; } }; // the counter he stands at: EStore, or -1 and the car wash or none. bWanted: the police look for him, nobody sells him anything. OpensAt: the hour, for who comes too early

struct DayShow { // for screen, sky and lamps, all float
	float Hour = 22.f, Days = 1.f, Part = 0.f;       // 0 to 24; which day; EDayPart
	float Sun = 0.f, Lamps = 1.f, Signs = 1.f;       // 0..1: daylight, street lamps, shop signs. Sun and Lamps never change by more than 0.1 in a second of play
	float Open = 0.f, MayRob = 1.f;                  // Moreau's: 1 open to customers; 1 a job may begin
	float Next = 0.f, Held = 1.f, Folk = 1.f;        // seconds of play until the next EDayPart, 0 while it stands; 1 the clock stands; how full the streets are, 1 the most
};

struct CityClock {
	static constexpr float DayFrom = 7.f, DayTo = 19.f, DaySeconds = 480.f, NightSeconds = 960.f, RobFrom = 20.f, RobTo = 5.f, Evening = 20.f, Morning = 7.f;
	float Hour = 22.f; int Days = 1; bool bHeld = true; // Days: which day it is, it changes at midnight
	static constexpr float Closing = 0.4f, LastGuests = 45.f; // for so long after eight the last customers are still inside: Moreau's shuts so many seconds after such a job began
	static constexpr float FewestLeft = 15.f;                 // who comes in so many seconds before eight is told to come back
	static float Wrap(float H) { H = std::fmod(H, 24.f); return H < 0.f ? H + 24.f : H; }
	static bool Within(float H, float A, float B) { return A <= B ? H >= A && H < B : H >= A || H < B; }
	static float Rate(float H) { return Within(H, DayFrom, DayTo) ? (DayTo - DayFrom) / DaySeconds : (24.f - DayTo + DayFrom) / NightSeconds; } // hours of the city in a second of play
	static float Up(float K) { K = std::clamp(K, 0.f, 1.f); return K * K * (3.f - 2.f * K); }
	EDayPart Part() const { return Hour >= 6.f && Hour < 8.f ? EDayPart::Morning : Hour >= 8.f && Hour < 18.f ? EDayPart::Day : Hour >= 18.f && Hour < 20.f ? EDayPart::Dusk : EDayPart::Night; }
	bool Open(EStore S) const { const Hours& Q = StoreHours[size_t(S)]; return Q.Shut - Q.Open >= 24.f || Within(Hour, Q.Open, Q.Shut); }
	bool MayRob(EStore S) const { return StoreHours[size_t(S)].bRob && Within(Hour, RobFrom, RobTo) && (StoreHours[size_t(S)].bLate || !Open(S)); }
	float Until(float To) const { float S = 0.f, H = Hour, Far = Wrap(To - Hour); while (Far > 1e-4f) { const float Edge = H < DayFrom ? DayFrom - H : H < DayTo ? DayTo - H : 24.f - H, D = std::min(Far, std::max(Edge, 1e-3f)); S += D / Rate(H); Far -= D; H = Wrap(H + D); } return S; } // seconds of play until it is To o'clock
	bool Visits() const { return Open(EStore::Moreau) && Until(StoreHours[0].Shut) > FewestLeft; } // he may go in as a customer
	bool Bright() const { return Within(Hour, RobTo, RobFrom); } // the bed offers the evening, else the morning
	float Bed() const { return Bright() ? Evening : Morning; }   // when he wakes up
	// A job begins. bNow: from the street in front of the shop. From a table or a menu it is planned: by day for tonight at eight, and who wants to look first comes while the last customers are inside, tonight or tomorrow. Returns the seconds until the shop shuts, 0 when it has
	float Begin(bool bLook, bool bNow) { const bool bLast = Within(Hour, Evening, Evening + Closing); if (Bright() || (bLook && !bNow && !bLast)) { if (Hour >= Evening) ++Days; Hour = Evening; } return bLook && Within(Hour, Evening, Evening + Closing) ? LastGuests : 0.f; }
	void Over() { Sleep(false); }                               // a job takes what is left of the night: the newspaper comes in the morning, and no shop is robbed twice in one night
	// Rain by three hours at a time: seldom dry in the morning, often at night, always in the first night. The same day always has the same weather
	static bool Rains(int Day, float H) { const int B = int(Wrap(H) / 3.f); if (Day <= 1 && B >= 6) return true; uint32_t X = uint32_t(Day * 8 + B) * 2654435761u; X ^= X >> 15; X *= 2246822519u; X ^= X >> 13; constexpr uint32_t Of100[8] = {75, 75, 85, 70, 45, 45, 60, 70}; return X % 100u < Of100[B]; }
	bool Rains() const { return Rains(Days, Hour); }
	void Set(float H, int Day = 1) { Hour = Wrap(H); Days = std::max(1, Day); }
	void Sleep(bool bToEvening) { const float To = bToEvening ? Evening : Morning; if (Hour >= To) ++Days; Hour = To; } // in the hideout: nobody ever waits for the dark
	void Step(float Dt, bool bHold) { bHeld = bHold; if (bHold || !(Dt > 0.f)) return; for (float Left = Dt; Left > 0.f;) { const float D = std::min(Left, 0.25f); Left -= D; Hour += Rate(Hour) * D; if (Hour >= 24.f) { Hour -= 24.f; ++Days; } } }
	DayShow Show() const {
		DayShow S; S.Hour = Hour; S.Days = float(Days); S.Part = float(int(Part())); S.Sun = Up((Hour - 5.5f) / 2.5f) * (1.f - Up((Hour - 17.5f) / 2.5f)); S.Lamps = Hour < 12.f ? 1.f - Up((Hour - 6.5f) / 1.f) : Up((Hour - 18.f) / 1.f); S.Signs = Hour < 2.f || Hour >= 17.5f ? 1.f : 0.f;
		S.Open = Open(EStore::Moreau); S.MayRob = MayRob(EStore::Moreau); S.Held = bHeld; const bool bLight = Hour >= 7.f && Hour < 20.f; S.Folk = bLight ? 1.f : Hour >= 20.f ? 0.75f : 0.5f; if (bHeld) return S;
		const float To = Hour < 6.f ? 6.f : Hour < 8.f ? 8.f : Hour < 18.f ? 18.f : Hour < 20.f ? 20.f : 30.f; float H = Hour; while (H < To && S.Next < 1000.f) { H += Rate(Wrap(H)); S.Next += 1.f; } return S;
	}
};

} // namespace nr
