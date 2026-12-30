#include <bridge_job.cpp>
#include <cstdio>
#include <cmath>
int main(int n,char**v){int Bad=0;for(int f=1;f<n;++f){FILE*F=fopen(v[f],"rb");float a[10],q[244];long St=0,First=-1;int W=-1;float U=0,B=0;nj_forget();int Seen[6]={};
 while(fread(a,4,10,F)==10){const int o=int(a[0]);const float*p=a+1;switch(o){case 1:nj_begin(int(p[0]),int(p[1]),int(p[2]),int(p[3]),p[7]?-9:int(p[4]),int(p[5]),p[6]);break;case 2:nj_roam(int(p[0]),p[1],p[2],p[3]);break;case 3:nj_place(p[0],p[1],p[2]);break;case 4:nj_gun(int(p[0]));break;case 5:nj_order(int(p[0]),p[1],p[2]);break;case 6:nj_pick(int(p[0]));break;case 7:nj_dial(int(p[0]));break;case 8:nj_handle();break;case 9:nj_leave_dial();break;case 10:nj_leave_car();break;case 11:nj_horn();break;
  case 12:{nj_input(p[1],p[2],p[3],p[4],int(p[5]));nj_wheel(p[6],p[7],int(p[8]),0);nj_tick(p[0]);nj_cues();nj_drive_cues();++St;if(fread(q,4,244,F)!=244)goto End;const float*S=nj_state();++Seen[int(S[0])];const float*D_=nj_drive();for(int k=0;k<244&&First<0;++k){const float w=k<164?S[k]:D_[k-164];if(!(w==q[k]||(std::isnan(w)&&std::isnan(q[k])))){First=St;W=k;U=q[k];B=w;}}break;}
  default:printf("op %d\n",o);return 2;}}
 End:fclose(F);printf("%s %s: %ld steps, stages %d %d %d %d %d %d",First<0?"SAME":"DIFF",v[f],St,Seen[0],Seen[1],Seen[2],Seen[3],Seen[4],Seen[5]);if(First>=0){printf(", first at %ld number %d: unreal %.9g browser %.9g",First,W,U,B);++Bad;}printf("\n");}return Bad;}
