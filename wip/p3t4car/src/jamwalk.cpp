// tester: he walks through the town from place to place (or drives) as a player would: how much of the time does he see a car of the traffic that has stood for over 90 s
#include "NRDrive.h"
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
using namespace nr;
int main(int c,char**v){ int mins=c>1?atoi(v[1]):60; uint32_t s0=c>2?atoi(v[2]):1; int n=c>3?atoi(v[3]):4; float wait=c>4?atof(v[4]):20; double T=0,Seen=0; int J=0; for(int q=0;q<n;++q){ Room Rm;World W(Rm); auto O=std::make_unique<Drive>(W,s0+q,EHardness::Normal);Drive&D=*O; Dice R(s0*7+q); Pt me=W.Nearest({2,-2}); std::vector<Pt> P; float rest=0; D.SetFoot(me,{0,-1},0,false,false); std::map<int,std::pair<Pt,float>> St; std::set<int> told; double seen=0; float most=0; Pt at,from; int longs=0;
 for(int f=0;f<mins*3600;++f){ if(P.empty()){ if((rest-=Drive::H)<0){ const auto&Pl=W.Places(); Pt to=Pl[R.Below(int(Pl.size()))].At; P=W.Path(me,to); rest=R.In(3,wait);} } float sp=0; Pt face{0,1}; if(!P.empty()){Pt d=P[0]-me; float l=Len(d); if(l<.06f)P.erase(P.begin()); else {face=d*(1/l); me=me+face*std::min(l,3.5f*Drive::H); sp=3.5f;}} D.SetFoot(me,face,sp,false,false); D.Step(); D.Cues.clear(); D.Meets.clear(); if(f%30)continue; bool any=false;
  for(auto&C:D.Cars){ if(C.bGhost||C.By!=EDriver::Traffic){St.erase(C.Id);told.erase(C.Id);continue;} auto it=St.find(C.Id); if(it==St.end()||it->second.first.Dist(C.At)>1.5f){St[C.Id]={C.At,0};told.erase(C.Id);} else it->second.second+=.5f; float s=St[C.Id].second; if(s>90&&C.At.Dist(me)<80&&W.Sees(me,1.6f,C.At,1.2f)){any=true; if(told.insert(C.Id).second)++longs; if(s>most){most=s;at=C.At;from=me;}} } if(any)seen+=.5; }
 printf("walk %d: %d min, sees a car that has stood over 90 s for %.0f s, %d such cars, longest %.0f s at %.1f %.1f seen from %.1f %.1f\n",q,mins,seen,longs,most,at.X,at.Y,from.X,from.Y); fflush(stdout); T+=mins*60; Seen+=seen; J+=longs; } printf("ALL %.1f h: %.1f %% of the time, %d cars\n",T/3600,100*Seen/T,J); }
