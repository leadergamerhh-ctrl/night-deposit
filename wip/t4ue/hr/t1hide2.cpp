#include <bridge_job.cpp>
#include <cstdio>
#include <cmath>
static void Step(const float*p){nj_input(p[1],p[2],p[3],p[4],int(p[5]));nj_wheel(p[6],p[7],int(p[8]),0);nj_tick(p[0]);nj_cues();nj_drive_cues();}
static bool Load(const char*f,long N){FILE*F=fopen(f,"rb");float a[10],q[245];long St=0;nj_forget();
 while(St<N&&fread(a,4,10,F)==10){const int o=int(a[0]);const float*p=a+1;switch(o){
#include "ops.inc"
 case 12:Step(p);++St;if(fread(q,4,245,F)!=245)return false;break;default:printf("op %d\n",o);return false;}}
 fclose(F);return true;}
int main(int n,char**v){ if(!Load(v[1],14000))return 1; const nr::Pt H=D->Hideout;
 printf("hideout point %.1f %.1f; he %.1f %.1f; stage %d heat %d\n",H.X,H.Y,J->Me.At.X,J->Me.At.Y,int(nj_state()[0]),D->Heat);
 std::vector<nr::Pt> Eyes;for(auto&P:D->People)if(P.bUsed&&P.Police()&&P.Want==nr::EWant::Hunt){Eyes.push_back(P.At);printf("officer %.1f %.1f\n",P.At.X,P.At.Y);}
 auto Go=[&](const char*Name,nr::Pt A,float Sec){Load(v[1],14000);float p[9]={1/60.f,0,0,0,0,0,0,0,0};printf("%s\n",Name);long k=0;int s=3;
 for(;k<60*(Sec+90)&&s==3;++k){J->Me.At=J->Me.Last=(k<Sec*60?A:H);Step(p);s=int(nj_state()[0]);if(k%900==0||s!=3){printf("  %5.1f s he %.1f %.1f stage %d heat %d unseen %.1f known %.2f getaway %d;",k/60.,J->Me.At.X,J->Me.At.Y,s,D->Heat,D->Unseen,D->Known,int(D->Getaway));for(auto&P:D->People)if(P.bUsed&&P.Police()&&P.At.Dist(H)<40)printf(" officer %.1f %.1f want %d",P.At.X,P.At.Y,int(P.Want));printf("\n");}}};
 Go("deep in the shooting lane 60 s, then home",{-60,19},60);
 Go("behind the garage's back, 60 s, then home",D->W.Nearest({-92.f,40.f}),60);
 Go("two streets away 60 s, then home",D->W.Nearest({-27.f,-70.f}),60);}
