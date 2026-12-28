// What the city remembers from night to night, and the text of the save file. No engine code, so it can be tested anywhere.
// Web/bridge_job.cpp does the same for the browser playtest; the two are compared in tests.
#pragma once
#include "Core/NRHeist.h"
#include "Core/NRSave.h"

namespace nr {

class City {
public:
	static constexpr int Shop = 0, Owner = 90, Price = 2000; // Price: what the page that clears Wren's name costs
	int Night = 0, Cash = 0, Best = 0;
	uint32_t Finds = 0; // one bit for each secret
	bool bWon = false;

	City() { Settle(); }
	std::set<ECounter> Prepared() const { return Net.Counters(Shop); }

	// The night is over: guards tell the owner, the owner tells whoever phones. Returns what was witnessed.
	std::set<EFact> Finish(const Heist& H, bool bKeepsCash) {
		std::set<EFact> Seen;
		const int Base = 100 + Night * 10; // tonight's watchmen are new people in the city
		for (const auto& L : H.Learned) {
			Net.Add(Base + L.first, Shop, 1);
			for (EFact F : L.second) { Net.Witness(Base + L.first, F, Night); Seen.insert(F); }
		}
		for (const auto& L : H.Learned) { Net.Meet(Base + L.first, Owner); Net.Meet(Base + L.first, 91); }
		Net.PassTime(8.f); Net.Phone(Owner, 92); Net.Meet(92, 93); Net.PassTime(16.f); Net.Meet(Owner, 91);
		for (const auto& L : H.Learned) Net.Silence(Base + L.first); // they do not work every night; only what they passed on counts
		++Night;
		if (bKeepsCash) { Cash += H.Wren.Cash; Best = std::max(Best, H.Wren.Cash); }
		return Seen;
	}
	void Rest(int Nights) { Net.PassTime(24.f * float(Nights)); Night += Nights; } // lie low: people forget

	// One line for the numbers the core save has no place for, then the core save itself. Both are covered by a check sum.
	std::string Write() const {
		SaveGame S; S.Cash = Cash;
		for (const auto& P : Net.All()) if (!P.second.Knows.empty()) S.Memory[P.first] = P.second.Knows;
		const std::string Body = std::to_string(Night) + ' ' + std::to_string(Best) + ' ' + std::to_string(Finds) + ' ' + (bWon ? '1' : '0') + '\n' + WriteSave(S);
		return std::to_string(Fnv1a(Body)) + ' ' + Body;
	}
	bool Read(const std::string& Text) { // changes nothing unless all of it is sound
		const size_t Space = Text.find(' '), Line = Text.find('\n');
		if (Space == std::string::npos || Line == std::string::npos || Space > Line) return false;
		const std::string Body = Text.substr(Space + 1);
		if (std::to_string(Fnv1a(Body)) != Text.substr(0, Space)) return false;
		City C; SaveGame S; int Won = 0;
		std::istringstream I(Text.substr(Space + 1, Line - Space - 1)); I.imbue(std::locale::classic());
		if (!(I >> C.Night >> C.Best >> C.Finds >> Won) || C.Night < 0 || !ReadSave(Text.substr(Line + 1), S)) return false;
		C.bWon = Won != 0; C.Cash = S.Cash;
		for (const auto& P : S.Memory) {
			if (!C.Net.Find(P.first)) { C.Net.Add(P.first, Shop, 1); C.Net.Silence(P.first); }
			C.Net.Find(P.first)->Knows = P.second;
		}
		*this = C;
		return true;
	}

private:
	GossipNet Net;
	void Settle() { // the owner, his two friends on the telephone line and two people they meet
		Net.Add(Owner, Shop, 1);
		for (int K = 91; K < 95; ++K) Net.Add(K, K == 91 ? Shop : -1, K < 93 ? 1 : -1);
	}
};

} // namespace nr
