#include "Core/NRJob.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <map>
using namespace nr; int main(int c,char**v){ JobSetup S; S.Seed=5; Job J(S); World&W=J.W; if(c>5){for(size_t k=0;k<W.Cars().size();++k)W.Leave(int(k));} const float cx=float(atof(v[1])),cy=float(atof(v[2])),r=float(atof(v[3])),st=float(atof(v[4])); for(float y=cy+r;y>=cy-r;y-=st){ std::printf("%7.2f ",double(y)); for(float x=cx-r;x<=cx+r;x+=st){ Pt P{x,y}; std::putchar(!W.Free(P)?'#':W.Path(P,jobmap::FrontOut).empty()?'X':W.Linked(P)?'.':'o'); } std::puts(""); }
 std::map<int,int>M; if(c>6){int n=0; std::vector<Pt>L; for(float y=district::MinY;y<district::MaxY;y+=.35f)for(float x=district::MinX;x<district::MaxX;x+=.35f){ Pt P{x,y}; if(!W.Free(P)||!W.Linked(P))continue; if(W.Path(P,jobmap::FrontOut).empty()){++n; bool f=false; for(auto&q:L)f|=q.Dist(P)<2; if(!f)L.push_back(P);} } std::printf("Linked says yes, no path: %d points in %zu spots:",n,L.size()); for(auto&q:L)std::printf(" (%.2f %.2f)",double(q.X),double(q.Y)); std::puts(""); } }
