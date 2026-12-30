// foot tester: ascii map of one spot. # drawn and solid, D drawn only (he can stand there), s solid only, . neither
#include <bits/stdc++.h>
#define private public
#include "NRWorld.h"
#include "NRJob.h"
#undef private
using namespace std; using namespace nr;
int main(int c,char**v){ Room R; World W(R); W.bShutterOpen=W.bBackOpen=true; for(auto&D:R.Doors)D.bOpen=true; W.Settle(); float cx=atof(v[1]),cy=atof(v[2]),r=atof(v[3]),s=.1f;
 set<pair<int,int>> S; ifstream f("pts.txt"); float x,y,z; string n; map<string,int>N; while(f>>x>>y>>z>>n) if(fabs(x-cx)<=r&&fabs(y-cy)<=r&&z>.45&&z<1.75){S.insert({(int)lround(x/s),(int)lround(y/s)});N[n]++;}
 for(auto&[k,q]:N)printf("%s %d  ",k.c_str(),q); printf("\nrows: y from %.1f down to %.1f, columns: x from %.1f to %.1f\n",cy+r,cy-r,cx-r,cx+r);
 for(int j=lround((cy+r)/s);j>=lround((cy-r)/s);--j){ printf("%7.1f ",j*s); for(int i=lround((cx-r)/s);i<=lround((cx+r)/s);++i){ bool d=S.count({i,j}),q=!W.Free({i*s,j*s},.05f); putchar(d?(q?'#':'D'):(q?'s':'.')); } puts(""); }
 for(int k=0;k<8;++k){ float w=k*.785398f; Hero M; Pt a{cx-cos(w)*3.2f,cy-sin(w)*3.2f}; float yaw=atan2(-cos(w),sin(w)); bool fr=W.Free(a,.27f); M.At=a;M.Yaw=yaw; MoveTune T; float best=9; Pt b; for(int i=0;i<240;++i){WalkWish I;I.Y=1;I.Yaw=yaw;WalkHero(M,W,T,I,1/60.f);float d=M.At.Dist({cx,cy});if(d<best){best=d;b=M.At;}} printf("from %.2f %.2f (free %d) nearest to the middle %.2f at %.2f %.2f, ends %.2f %.2f\n",a.X,a.Y,fr,best,b.X,b.Y,M.At.X,M.At.Y);} }
