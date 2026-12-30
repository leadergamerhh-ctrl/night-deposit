#include "NRJob.h"
#include <cstdio>
#include <memory>
using namespace nr;
int main(){ for(int lv=0;lv<3;++lv){ int Bad=0,N=300; float Mx=0; for(int s=0;s<N;++s){ JobSetup S; S.Seed=uint32_t(s*7919+1); S.Level=EHardness(lv); auto J=std::make_unique<Job>(S); float t=0; for(;t<200&&J->bOpen&&J->Stage==EJobStage::Look;t+=1.f/60){ JobInput I; I.Yaw=J->Me.Yaw; J->Input(I); J->Tick(1.f/60); J->Cues.clear(); } if(J->bOpen)++Bad; else Mx=std::max(Mx,t);} std::printf("rules alone, level %d: %d of %d still open after 200 s, the rest closed by %.0f s\n",lv,Bad,N,double(Mx)); } }
