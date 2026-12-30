#include <bits/stdc++.h>
#define private public
#include "NRWorld.h"
#include "NRJob.h"
#undef private
using namespace std; using namespace nr;
int main(){ Room R; World W(R); W.Settle(); const float L[][4]={{22.9f,-18.6f,24.1f,-16.6f},{24.1f,-16.8f,22.9f,-18.6f},{19.2f,-18.6f,20.4f,-16.6f},{20.4f,-16.8f,19.f,-18.6f},{64.f,-29.3f,65.1f,-31.f},{68.6f,-29.3f,67.8f,-31.f},{65.f,-31.f,64.f,-29.2f},{67.6f,-31.f,68.8f,-29.f}};
 for(auto&l:L){ Hero M; M.At={l[0],l[1]}; float w=atan2(-(l[2]-l[0]),l[3]-l[1]); M.Yaw=w; bool f=W.Free(M.At,.27f); MoveTune T; string s; for(int i=0;i<150;++i){WalkWish I;I.Y=1;I.Yaw=w;WalkHero(M,W,T,I,1/60.f); if(M.At.Dist({l[2],l[3]})<.1f)break; if(i%12==0){char b[40];sprintf(b," %.2f,%.2f",M.At.X,M.At.Y);s+=b;}} printf("free %d:%s\n",f,s.c_str()); } }
