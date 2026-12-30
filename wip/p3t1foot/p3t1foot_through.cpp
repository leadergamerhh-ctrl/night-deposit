// foot tester: walk the player's own body straight at drawn things and see how far in he gets
#include <bits/stdc++.h>
#define private public
#include "NRWorld.h"
#include "NRJob.h"
#undef private
using namespace std; using namespace nr;
int main(){ Room R; World W(R); W.bShutterOpen=W.bBackOpen=true; for(auto&D:R.Doors)D.bOpen=true; W.Settle();
 struct L{const char*n;float x,y,tx,ty;}; const L A[]={{"water tower column from the south",94.45f,22.f,94.45f,29.f},{"water tower column from the north",94.45f,29.f,94.45f,22.f},{"water tower column from the west",91.5f,25.57f,98.f,25.57f},{"newsstand 1 flap",23.4f,-16.f,23.4f,-20.f},{"hotel armchair",25.2f,6.f,25.2f,2.f},{"power front",117.f,2.5f,120.f,2.5f},{"hotel seats E",28.f,3.7f,22.f,3.7f}};
 MoveTune T; for(auto&l:A)for(int crouch=0;crouch<1;++crouch){ Hero M; M.At.X=l.x;M.At.Y=l.y; const float yaw=atan2(-(l.tx-l.x),l.ty-l.y); M.Yaw=yaw; printf("%s: free at the start %d\n",l.n,W.Free({l.x,l.y},.27f)); float len=hypot(l.tx-l.x,l.ty-l.y); for(int i=0;i<60*4;++i){ WalkWish I{0.f,1.f,yaw,false,false,false,false,false,false,1.f,1.f}; WalkHero(M,W,T,I,1.f/60.f); if(i%20==19)printf("   %.2f %.2f",M.At.X,M.At.Y);} printf("\n"); } }
