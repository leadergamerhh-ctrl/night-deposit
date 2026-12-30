#include "Game/NRGameFlow.h"
#include <bridge_job.cpp>
#include "/tmp/claude-0/s/936695750120/scratchpad/t1unreal/hr/tests/job_bot.h"
#include "bot.h"
#include "/tmp/claude-0/s/936695750120/scratchpad/t1unreal/hr/rec.h"
static std::vector<Pt> P;
struct Seat_::In_{std::unique_ptr<JobBot>B;};
static void Lend_(nrg::Flow& G) { (void)J.release(); (void)D.release(); J.reset(G.World.Rules()); D.reset(G.World.Streets()); } static void Back_(Job* A, Drive* B) { (void)J.release(); (void)D.release(); J.reset(A); D.reset(B); }
void Seat_::Begin(nrg::Flow&G,int St,int Skill,unsigned Seed){Style=St;Held.clear();LX=LY=RT=LT=MX=MY=0;I=std::make_shared<In_>();I->B=std::make_unique<JobBot>(*G.World.Rules(),EStyle(St),Skill,Seed);}
void Seat_::WayIn(int K){I->B->WayIn=EWayIn(K);Leg_=0;bWalks=bFrom=false;P.clear();In=Hold=Aside=0;}
void Seat_::Think(nrg::Flow&G,float Dt,bool bCrash){
 static const std::pair<uint32_t,const char*> Map[]={{BtnFire,"LeftMouseButton"},{BtnAim,"RightMouseButton"},{BtnSprint,"LeftShift"},{BtnCrouch,"C"},{BtnUse,"E"},{BtnReload,"R"},{BtnShout,"V"},{BtnThrow,"T"},{BtnMask,"G"},{BtnMelee,"F"},{BtnDeploy,"X"},{BtnGadget,"H"}};
 auto Hold=[&](const char*K,bool b){if(b)Held.insert(K);else Held.erase(K);};auto&A=*I->B;MX=MY=0;const nrg::State&S=G.World.Latest();
 if(S.Driving()){Job*OJ=J.get();Drive*OD=D.get();Lend_(G);const float*W=nj_pilot(Dt,15.f,1.f);Back_(OJ,OD);for(auto&Q:Map)Hold(Q.second,false);LY=0;RT=std::max(0.f,W[0]);LT=std::max(0.f,-W[0]);LX=-(W[1]>0?1.f:-1.f)*std::pow(std::fabs(W[1]),.62f);if(bCrash){RT=0;LT=0;LX=0;}Hold("Gamepad_RightTrigger",RT>.12f);Hold("Gamepad_LeftTrigger",LT>.12f);Hold("SpaceBar",W[3]>0);return;}
 RT=LT=0;Hold("Gamepad_RightTrigger",false);Hold("Gamepad_LeftTrigger",false);Hold("SpaceBar",false);
 if(S.Stage==3.f){LX=LY=0;for(auto&Q:Map)Hold(Q.second,Q.first==BtnUse&&!bCrash);return;}
 A.Tick(Dt);for(auto&Q:Map)Hold(Q.second,(A.In.Buttons&Q.first)!=0);const float L=std::hypot(A.In.MoveX,A.In.MoveY);LX=LY=0;if(L>.05f){const float M=.12f+.88f*std::min(1.f,std::pow(L,1.f/1.15f));LX=A.In.MoveX/L*M;LY=A.In.MoveY/L*M;}
 const float Z=std::min(1.f,std::tan(G.View.Last().Eye.Up*.00872665f)/std::tan(G.Opt.Fov*.00872665f))*.0021f*(S.Aiming>0?.9f:1.f);MX=-nr::Turned(A.In.Yaw-G.View.Yaw)/Z;MY=(A.In.Pitch-G.View.Pitch)/Z;}

static const std::vector<Pt> Ways_[6]={ {{-62,14.8f},{-90,14.8f}}, {{4,40},{-50,41},{-62,34}}, {{-28,2},{-60,-10},{-94,-6}}, {{-60,-10},{-94,-6}}, {{-55,0},{-62,14.8f},{-90,14.8f}}, {{-28,20},{-50,41},{-62,34}} };
void Seat_::Steer(nrg::Flow&G,float Dt,int Way){
 const nrg::State&S=G.World.Latest();::Drive*D=G.World.Streets();if(S.Stage!=3.f||Way<0){Think(G,Dt);return;}
 if(Way==9){ // leaves the car as soon as nobody sees him, 40 m from where he got in, and walks home with the keys
  if(S.Driving()){if(!bFrom){bFrom=true;FX=S.X;FY=S.Y;}Think(G,Dt);if(std::hypot(S.X-FX,S.Y-FY)>40&&S.Heat<=0&&S.Drive.Known<1){LX=RT=0;Held.clear();Held.insert("SpaceBar");if(std::fabs(S.Drive.Speed)<.5f&&S.Drive.CanLeave>0&&((Tick_++)&8))Held.insert("E");}return;}
  RT=LT=MX=MY=LX=LY=0;Held.clear();const Pt A{S.X,S.Y};auto&W=*G.World.Town();if((In-=Dt)<=0){In=1.2f;P=W.Path(A,D->Hideout);}while(P.size()>1&&A.Dist(P.front())<.25f)P.erase(P.begin());const Pt T=P.empty()?D->Hideout:P.front();if(A.Dist({WX,WY})>.4f){WX=A.X;WY=A.Y;Hold=0;}else if((Hold+=Dt)>1.5f){Hold=0;Aside=.5f;++Side;}
  const float Y=nr::YawOf(T-A),Z=.0021f;MX=std::clamp(-nr::Turned(Y-G.View.Yaw)/Z,-150.f,150.f);if(Aside>0){Aside-=Dt;Held.insert(Side&1?"A":"D");}else Held.insert("W");Held.insert("LeftShift");return;}
 if(!S.Driving()){Think(G,Dt);return;}
 const auto&V=Ways_[Way];if(Leg_>=int(V.size())||S.Heat>0){if(Leg_>=int(V.size())){Think(G,Dt);return;}}
 static Flow F;static int For=-1;const Pt To=V[size_t(Leg_)];auto&C=D->Cars[size_t(D->Mine)];if(C.At.Dist(To)<7){++Leg_;For=-1;if(Leg_>=int(V.size())){Think(G,Dt);return;}}
 if(For!=Leg_*10+Way){For=Leg_*10+Way;Pt Q=V[size_t(Leg_)];float Lo=1e9f;for(const auto&B:D->Map.Best)if(const float d=B.Dist(Q);d<Lo){Lo=d;}F=Flow{};F.Start(D->Map,Q);F.Finish(D->Map);}
 const Controls O=D->Pilot(C,F,13.f,1.f,Dt);Held.clear();LY=MX=MY=0;RT=std::max(0.f,O.Throttle);LT=std::max(0.f,-O.Throttle);LX=-(O.Steer>0?1.f:-1.f)*std::pow(std::fabs(O.Steer),.62f);if(RT>.12f)Held.insert("Gamepad_RightTrigger");if(LT>.12f)Held.insert("Gamepad_LeftTrigger");if(O.bHand)Held.insert("SpaceBar");}
