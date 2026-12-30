// eye pressed against everything: from each free grid point beside something solid, on in 8 directions in 5 mm steps as far as the rules let him
#include "Core/NRJob.h"
#include "p3t4foot_town.h"
#include <cstdio>
#include <map>
#include <string>
using namespace nr;
int main(int c,char**v){ static TownTris T; T.Load(v[1],[](const std::string&n){return n.find("{'type'")==std::string::npos;}); JobSetup S; S.Seed=5; Job J(S); World&W=J.W; W.bShutterOpen=W.bBackOpen=true; W.Settle(); std::vector<World::Car>No; long N=0,B3=0,B5=0; struct G{int n=0;float least=9;Pt at;float x0=1e9f,x1=-1e9f,y0=1e9f,y1=-1e9f;}; std::map<std::string,G>M;
 for(float y=district::MinY;y<district::MaxY;y+=.1f)for(float x=district::MinX;x<district::MaxX;x+=.1f){ const Pt P{x,y}; if(!W.Free(P)||!W.Linked(P))continue; for(int k=0;k<8;++k){ const float a=float(k)*.785398f; const Pt D{std::cos(a),std::sin(a)}; if(W.Free(P+D*.11f))continue; Pt Q=P; for(int i=0;i<24&&W.Free(Q+D*.005f);++i)Q=Q+D*.005f; ++N; int w=-1; const float Z=W.Floor(Q,.3f)+1.62f; const float d=T.Near({Q.X,Q.Y,Z},.1f,&w); if(w<0||d>=.05f)continue; B5++; B3+=d<.03f; std::string n=std::string(T.Name(w)); G&g=M[n+" "+T.Mat(w)]; ++g.n; if(d<g.least){g.least=d;g.at=Q;} g.x0=std::min(g.x0,Q.X);g.x1=std::max(g.x1,Q.X);g.y0=std::min(g.y0,Q.Y);g.y1=std::max(g.y1,Q.Y); } }
 std::printf("%ld standing places pressed against something: eye nearer than 3 cm to a drawn thing %ld, than 5 cm %ld\n",N,B3,B5); for(auto&m:M)std::printf("%5d least %.3f at %.2f %.2f  x %.1f..%.1f y %.1f..%.1f  %s\n",m.second.n,double(m.second.least),double(m.second.at.X),double(m.second.at.Y),double(m.second.x0),double(m.second.x1),double(m.second.y0),double(m.second.y1),m.first.c_str()); }
