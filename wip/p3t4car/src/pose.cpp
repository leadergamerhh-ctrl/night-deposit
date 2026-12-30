#include "NRDrive.h"
#include <cstdio>
using namespace nr;
int main(){ for(auto M:{EAuto::Sedan,EAuto::Getaway,EAuto::Taxi,EAuto::Truck})for(float g:{1.f,-1.f})for(float s:{0.f,.3f,1.f,-1.f}){Room Rm;World W(Rm);auto O=std::make_unique<Drive>(W,3,EHardness::Normal);Drive&D=*O;D.T.Traffic=0;D.bDispatch=false;int I=D.AddCar(M,{-64.6f,-12.85f},35/57.3f,EDriver::None);if(I<0){printf("no\n");continue;}D.SeatIn(I);float t=0;for(;t<20;t+=Drive::H){D.Wheel={g,s,false,false};D.Step();D.Cues.clear();if(D.Spot().Dist({-64.6f,-12.85f})>3)break;}printf("his car model %d gas %.0f steer %.1f: 3 m away after %.1f s\n",int(M),g,s,t);} }
