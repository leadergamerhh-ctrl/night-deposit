#include "NRDrive.h"
#include <cstdio>
using namespace nr;
int main(){Room Rm;World W(Rm);auto O=std::make_unique<Drive>(W,3,EHardness::Normal);Drive&D=*O;D.bDispatch=false;D.SetFoot({2,-2},{0,-1},0,false,false);D.Step();
 for(float y=36;y>29;y-=.25f){for(float x=105;x<112;x+=.25f)printf("%c",W.Free({x,y},.2f)?'.':W.Free({x,y},.05f)?'o':'#');printf(" %.2f\n",y);} Pt q{109.25f,33.38f};printf("free .2 %d .1 %d .05 %d gap %.3f\n",W.Free(q,.2f),W.Free(q,.1f),W.Free(q,.05f),W.Gap(q,1.f,2.f));
 for(EAuto M:{EAuto::Getaway,EAuto::Sedan,EAuto::Taxi})for(int k=0;k<1;++k){int I=D.AddCar(M,{109.38f,31.97f},-85/57.3f,EDriver::None);D.SeatIn(I);D.Wheel={0,0,true,false};D.Step();bool l=D.Leave();Pt t=D.Me.At;printf("leave %d first at %.2f %.2f free %d;",l,t.X,t.Y,W.Free(t,.2f));for(int f=0;f<100;++f){D.Step();if(f%20==0)printf(" %.2f,%.2f(%d)",D.Me.At.X,D.Me.At.Y,W.Free(D.Me.At,.2f));}Auto&C=D.Cars[size_t(I)];printf(" car now %.2f %.2f %.0f, gap to car %.2f\n",C.At.X,C.At.Y,C.Yaw*57.3f,Drive::Gap(C,D.Me.At));C.bGhost=true;D.Mine=-1;D.Leaving=0;}}
