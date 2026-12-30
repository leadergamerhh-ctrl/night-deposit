#pragma once
#include <memory>
#include <set>
#include <string>
namespace nrg { class Flow; }
struct Seat_ { std::set<std::string> Held; float LX=0,LY=0,RT=0,LT=0,MX=0,MY=0; int Style=0; struct In_; std::shared_ptr<In_> I; void Begin(nrg::Flow&G,int Style,int Skill,unsigned Seed); void Think(nrg::Flow&G,float Dt,bool bCrash=false); };
