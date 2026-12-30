// a bag in a place that Linked calls good but no path leads to: how far to the nearest place he can walk to
#include "Core/NRJob.h"
#include <cstdio>
using namespace nr;
int main(){ JobSetup S; S.Seed=5; Job J(S); World&W=J.W; W.bShutterOpen=W.bBackOpen=true; for(auto&D:W.Shop.Doors)D.bOpen=true; W.Settle();
 int n=0,bad=0; float most=0; for(float y=0;y<12;y+=.1f)for(float x=14;x<36;x+=.1f){ Pt P{x,y}; if(!W.Free(P)||!J.Reachable(P)||!W.Path(P,jobmap::FrontOut).empty())continue; ++n; float b=99; for(float r=.1f;r<2.6f&&b>90;r+=.1f)for(int k=0;k<40;++k){Pt Q=P+Pt{std::cos(k*.157f),std::sin(k*.157f)}*r; if(W.Free(Q)&&!W.Path(Q,jobmap::FrontOut).empty()){b=r;break;}} if(b>1.25f){++bad; if(bad<9)std::printf("%.1f %.1f: %.1f m\n",double(x),double(y),double(b));} most=std::max(most,b); } std::printf("%d pocket points in the hotel, %d further than an arm from a walkable place, worst %.1f m\n",n,bad,double(most)); }
