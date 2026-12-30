#pragma once
#include <memory>
#include <set>
#include <string>
namespace nrg { class Flow; }
struct Seat_ { std::set<std::string> Held; float LX=0,LY=0,RT=0,LT=0,MX=0,MY=0; int Style=0; struct In_; std::shared_ptr<In_> I; void Begin(nrg::Flow&G,int Style,int Skill,unsigned Seed); void WayIn(int K); void Steer(nrg::Flow&G,float Dt,int Way); int Leg_=0,Tick_=0,Side=0; bool bWalks=false,bFrom=false; float FX=0,FY=0,In=0,WX=0,WY=0,Hold=0,Aside=0; void Think(nrg::Flow&G,float Dt,bool bCrash=false); };
