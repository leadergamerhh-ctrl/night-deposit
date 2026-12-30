#include "Game/NRGameFlow.h"
#include <bridge_job.cpp>
#include <job_bot.h>
#include "bot.h"
struct Seat_::In_{std::unique_ptr<JobBot>B;};
static void Lend_(nrg::Flow& G) { (void)J.release(); (void)D.release(); J.reset(G.World.Rules()); D.reset(G.World.Streets()); } static void Back_(Job* A, Drive* B) { (void)J.release(); (void)D.release(); J.reset(A); D.reset(B); }
void Seat_::Begin(nrg::Flow&G,int St,int Skill,unsigned Seed){Style=St;Held.clear();LX=LY=RT=LT=MX=MY=0;I=std::make_shared<In_>();I->B=std::make_unique<JobBot>(*G.World.Rules(),EStyle(St),Skill,Seed);}
void Seat_::Think(nrg::Flow&G,float Dt,bool bCrash){
 static const std::pair<uint32_t,const char*> Map[]={{BtnFire,"LeftMouseButton"},{BtnAim,"RightMouseButton"},{BtnSprint,"LeftShift"},{BtnCrouch,"C"},{BtnUse,"E"},{BtnReload,"R"},{BtnShout,"V"},{BtnThrow,"T"},{BtnMask,"G"},{BtnMelee,"F"},{BtnDeploy,"X"},{BtnGadget,"H"}};
 auto Hold=[&](const char*K,bool b){if(b)Held.insert(K);else Held.erase(K);};auto&A=*I->B;MX=MY=0;const nrg::State&S=G.World.Latest();
 if(S.Driving()){Job*OJ=J.get();Drive*OD=D.get();Lend_(G);const float*W=nj_pilot(Dt,15.f,1.f);Back_(OJ,OD);for(auto&Q:Map)Hold(Q.second,false);LY=0;RT=std::max(0.f,W[0]);LT=std::max(0.f,-W[0]);LX=-(W[1]>0?1.f:-1.f)*std::pow(std::fabs(W[1]),.62f);if(bCrash){RT=0;LT=0;LX=0;}Hold("Gamepad_RightTrigger",RT>.12f);Hold("Gamepad_LeftTrigger",LT>.12f);Hold("SpaceBar",W[3]>0);return;}
 RT=LT=0;Hold("Gamepad_RightTrigger",false);Hold("Gamepad_LeftTrigger",false);Hold("SpaceBar",false);
 if(S.Stage==3.f){LX=LY=0;for(auto&Q:Map)Hold(Q.second,Q.first==BtnUse&&!bCrash);return;}
 A.Tick(Dt);for(auto&Q:Map)Hold(Q.second,(A.In.Buttons&Q.first)!=0);const float L=std::hypot(A.In.MoveX,A.In.MoveY);LX=LY=0;if(L>.05f){const float M=.12f+.88f*std::min(1.f,std::pow(L,1.f/1.15f));LX=A.In.MoveX/L*M;LY=A.In.MoveY/L*M;}
 const float Z=std::min(1.f,std::tan(G.View.Last().Eye.Up*.00872665f)/std::tan(G.Opt.Fov*.00872665f))*.0021f*(S.Aiming>0?.9f:1.f);MX=-nr::Turned(A.In.Yaw-G.View.Yaw)/Z;MY=(A.In.Pitch-G.View.Pitch)/Z;}
