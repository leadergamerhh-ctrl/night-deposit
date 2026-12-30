#include <bridge_job.cpp>
#include <cstdio>
#include <cmath>
static void Step(const float*p){nj_input(p[1],p[2],p[3],p[4],int(p[5]));nj_wheel(p[6],p[7],int(p[8]),0);nj_tick(p[0]);nj_cues();nj_drive_cues();}
static bool Load(const char*f,long N){FILE*F=fopen(f,"rb");float a[10],q[244];long St=0;nj_forget();
 while(St<N&&fread(a,4,10,F)==10){const int o=int(a[0]);const float*p=a+1;switch(o){
#include "ops.inc"
 case 12:Step(p);++St;if(fread(q,4,244,F)!=244)return false;break;default:printf("op %d\n",o);return false;}}
 fclose(F);return true;}
int main(int n,char**v){ if(!Load(v[1],14000))return 1; const nr::Pt H=D->Hideout;
 printf("hideout point %.1f %.1f; he %.1f %.1f; stage %d heat %d\n",H.X,H.Y,J->Me.At.X,J->Me.At.Y,int(nj_state()[0]),D->Heat);
 std::vector<nr::Pt> Eyes;for(auto&P:D->People)if(P.bUsed&&P.Police()&&P.Want==nr::EWant::Hunt){Eyes.push_back(P.At);printf("officer %.1f %.1f\n",P.At.X,P.At.Y);}
 int All=0,Near=0,Hid=0,NearHid=0;std::vector<nr::Pt> L,Far;auto&R=nr::district::Home[0];
 for(float y=R[3]-.3f;y>R[1];y-=.5f){for(float x=R[0]+.25f;x<R[2];x+=.5f){nr::Pt P{x,y};if(D->Flat.At(P)<.35f){putchar('#');continue;}bool s=false;for(auto E:Eyes)s|=D->W.Sees(E,1.6f,P,1.2f);bool nr6=P.Dist(H)<6;++All;Near+=nr6;Hid+=!s;NearHid+=nr6&&!s;if(!s)(nr6?L:Far).push_back(P);putchar(s?(nr6?'S':'s'):(nr6?'O':'o'));}putchar('\n');}
 printf("places %d, within 6 m %d, out of sight %d, both %d\n",All,Near,Hid,NearHid);
 auto Try=[&](nr::Pt A,const char*Name,nr::Pt B,float Sec){Load(v[1],14000);float p[9]={1/60.f,0,0,0,0,0,0,0,0};long k=0;for(;k<60*180;++k){J->Me.At=J->Me.Last=(k<Sec*60?A:B);Step(p);const int s=int(nj_state()[0]);if(s!=3)break;}printf("%s at %.1f %.1f: after %.1f s stage %d (4 paid) heat %d unseen %.1f\n",Name,A.X,A.Y,k/60.,int(nj_state()[0]),D->Heat,D->Unseen);};
 if(L.size())Try(L[L.size()/2],"hidden within 6 m",L[L.size()/2],999);
 if(L.size())Try(L[0],"hidden within 6 m",L[0],999);
 if(Far.size())Try(Far[Far.size()/2],"hidden farther, 20 s, then the hideout point",H,20);
 Try(H,"stands on the hideout point",H,999);}
