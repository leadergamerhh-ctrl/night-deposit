// tester BY CAR: every lane, both ways, every turn, every car
#include "NRDrive.h"
#include <cstdio>
#include <cstdlib>
#include <set>
using namespace nr;
static const char* Mn[]={"sedan","maroon","getaway","taxi","truck","squad"};
struct Res{bool ok=false; float t=0,way=0,hit=0,still=0; int hits=0; Pt end; float into=0;};
static Res Follow(Drive&D,EAuto M,std::vector<Pt> P,float cap,bool say=false){
	Res R; if(D.Mine>=0){auto&C=D.Cars[size_t(D.Mine)];C.By=EDriver::None;C.bGhost=true;D.Mine=-1;}
	float yaw=YawOf(P[1]-P[0]); Pt at=P[0]; Auto T;T.Model=M;
	// start a little along if it does not fit exactly
	bool fit=false; for(float s=0;s<12.f&&!fit;s+=.5f){Pt q=P[0]+Norm(P[1]-P[0])*s; if(s>P[0].Dist(P[1])*.6f)break; T.At=q;T.Yaw=yaw; if(D.Fits(T,q,yaw,0.f)&&D.Into(T)<.02f){at=q;fit=true;}}
	if(!fit){R.t=-1;R.end=P[0];return R;}
	int I=D.AddCar(M,at,yaw,EDriver::None); if(I<0){R.t=-2;return R;} D.SeatIn(I); D.Getaway=EGetaway::None;
	size_t k=1; float L=0;for(size_t i=1;i<P.size();++i)L+=P[i].Dist(P[i-1]); R.way=L; float lim=20.f+L*1.2f, still=0; Pt from=P[0];
	for(float t=0;t<lim;t+=Drive::H){ auto&C=D.Cars[size_t(D.Mine)]; D.Heat=0;D.Unseen=99;
		while(k<P.size()){ Pt d=P[k]-P[k-1]; float l=Len(d); d=Norm(d); float s=Dot(C.At-P[k-1],d); if(s>l-(k+1<P.size()?1.f:3.f)&&C.At.Dist(P[k-1]+d*s)<4.f)++k; else break;} if(k>=P.size()){R.ok=true;R.t=t;R.end=C.At;return R;}
		Pt d=Norm(P[k]-P[k-1]); float l=P[k].Dist(P[k-1]),s=std::clamp(Dot(C.At-P[k-1],d),0.f,l); float ahead=4.5f+std::fabs(C.Speed())*.35f; Pt aim=P[k-1]+d*std::min(l,s+ahead); float rest=ahead-(l-s); float bend=0; if(rest>0&&k+1<P.size()){Pt e=Norm(P[k+1]-P[k]); aim=P[k]+e*std::min(rest,P[k].Dist(P[k+1]));} if(k+1<P.size()){float to=l-s; Pt e=Norm(P[k+1]-P[k]); if(to<14.f)bend=std::fabs(Turned(YawOf(e)-YawOf(d)));}
		float e=Turned(YawOf(aim-C.At)-C.Yaw); float v=C.Speed(); float want=cap; if(bend>.3f)want=std::min(want,5.f); if(std::fabs(e)>.5f)want=std::min(want,4.f);
		D.Wheel.Steer=std::clamp(e*2.2f,-1.f,1.f); D.Wheel.Throttle=v<want?1.f:v>want+1.5f?-1.f:0.f; D.Wheel.bHand=false;
		if(D.Wheel.Throttle<0&&v<1)D.Wheel.Throttle=0;
		float im=C.Impact; D.Step(); D.Cues.clear();D.Meets.clear(); if(D.Mine<0){R.end=D.Me.At;R.t=-3;return R;} auto&B=D.Cars[size_t(D.Mine)]; if(B.Impact>im+.5f){++R.hits;R.hit=std::max(R.hit,B.Impact);} R.into=std::max(R.into,D.Into(B));
		still=Len(B.V)<.4f?still+Drive::H:0; R.still=std::max(R.still,still); if((say||(getenv("TR")&&R.way<30&&t>0))&&int(t*60+.5f)%30==0)printf("   %.1f at %.1f %.1f yaw %.0f v %.1f k%zu\n",t,B.At.X,B.At.Y,B.Yaw*57.3f,B.Speed(),k);
	} R.end=D.Cars[size_t(D.Mine)].At; R.t=lim; return R; }
int main(int c,char**v){ int traffic=c>1?atoi(v[1]):0; float cap=c>2?atof(v[2]):9.f; Room Rm;World W(Rm); auto O=std::make_unique<Drive>(W,21,EHardness::Normal);Drive&D=*O; D.bDispatch=false; if(!traffic){D.T.Traffic=0;D.T.People=0;} D.SetFoot({2,-2},{0,-1},0,false,false);
	for(int k=0;k<120;++k){D.Step();D.Cues.clear();} if(!traffic)for(auto&C:D.Cars)if(C.By==EDriver::Traffic||C.By==EDriver::Police)C.bGhost=true;
	const auto&L=W.Lanes(); int kinds[3]={}; std::vector<int> car; for(size_t i=0;i<L.size();++i)if(!L[i].bWalk){car.push_back(int(i));++kinds[L[i].Kind];} printf("lanes for cars: street %d, turns %d, back %d\n",kinds[0],kinds[1],kinds[2]);
	int n=0,bad=0,hit=0; float worst=0; std::set<std::pair<int,int>> pair; for(int i:car){for(int x:L[i].Next)if(x>=0)pair.insert({i,x}); if(L[i].From>=0)pair.insert({L[i].From,i});}
	int gaps=0; auto end=[&](int i){ if(L[i].Kind==2){bool any=false;for(int x:L[i].Next)any|=x>=0; return any;} return true;};
	for(int i:car)if(!end(i)){printf("lane %d kind %d %.1f %.1f > %.1f %.1f has no next\n",i,L[i].Kind,L[i].A.X,L[i].A.Y,L[i].B.X,L[i].B.Y);++gaps;}
	for(EAuto M:{EAuto::Sedan,EAuto::Getaway,EAuto::Truck}){ int N=0,B=0,H=0,NF=0;
		auto run=[&](std::vector<Pt>P,const char*w,int a,int b){ std::vector<Pt>Q; for(Pt p:P)if(Q.empty()||p.Dist(Q.back())>.3f)Q.push_back(p); if(Q.size()<2)return; ++N;++n; Res R=Follow(D,M,Q,cap); if(R.t==-1){++NF; if(NF<6)printf("  %s: start does not fit, lane %d %s at %.1f %.1f\n",Mn[int(M)],a,w,Q[0].X,Q[0].Y);return;} if(!R.ok){++B;++bad; if(B<40)printf("  %s NOT THROUGH %s lane %d>%d kinds %d %d from %.1f %.1f to %.1f %.1f ends %.1f %.1f (code %.0f)\n",Mn[int(M)],w,a,b,L[a].Kind,b>=0?L[b].Kind:-1,Q[0].X,Q[0].Y,Q.back().X,Q.back().Y,R.end.X,R.end.Y,R.t);} else {worst=std::max(worst,R.t); if(R.hit>3.f){++H;++hit; if(H<14)printf("  %s hits %.1f m/s %s lane %d>%d from %.1f %.1f to %.1f %.1f\n",Mn[int(M)],R.hit,w,a,b,Q[0].X,Q[0].Y,Q.back().X,Q.back().Y);} if(R.still>5)printf("  %s stands %.0f s %s lane %d>%d %.1f %.1f\n",Mn[int(M)],R.still,w,a,b,Q[0].X,Q[0].Y);} };
		for(int i:car){ if(L[i].Kind==1)continue; run({L[i].A,L[i].B},"along",i,-1); run({L[i].B,L[i].A},"against",i,-1);} 
		for(auto[a,b]:pair){ Pt A0=L[a].A,B0=L[a].B; if(L[a].Kind==0&&A0.Dist(B0)>25)A0=B0+Norm(A0-B0)*25; Pt j=L[b].A; if(L[a].Kind==0&&L[b].Kind==2){ // leaves the street anywhere along it
				Pt d=Norm(L[a].B-L[a].A); float s=Dot(j-L[a].A,d); A0=L[a].A+d*std::max(0.f,s-18.f); B0=L[a].A+d*std::max(0.f,s-2.f); if(s<4){A0=L[a].A;B0=j;} }
			Pt E=L[b].B; if(L[b].Kind==0&&L[b].A.Dist(E)>25)E=L[b].A+Norm(E-L[b].A)*25; if(L[a].Kind==2&&L[b].Kind==0){Pt d=Norm(L[b].B-L[b].A);float s=Dot(L[a].B-L[b].A,d);float l=L[b].A.Dist(L[b].B); j=L[b].A+d*std::min(l,s+3.f);E=L[b].A+d*std::min(l,s+20.f);}
			run({A0,B0,j,E},"turn",a,b); run({E,j,B0,A0},"turn back",a,b);} 
		printf("%s: %d drives, %d not through, %d hard hits, %d starts blocked\n",Mn[int(M)],N,B,H,NF); fflush(stdout);} printf("ALL %d drives, %d bad, slowest %.0f s, %d hits, %d gaps\n",n,bad,worst,hit,gaps); return bad?1:0; }
