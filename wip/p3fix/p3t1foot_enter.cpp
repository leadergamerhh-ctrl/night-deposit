#include <bits/stdc++.h>
#define private public
#include "NRWorld.h"
#include "NRJob.h"
#undef private
using namespace std; using namespace nr;
int main(){ Room R; World W(R); W.Settle(); ifstream f("houses.txt"); string n; float x,y,r; map<string,array<int,4>> T; string open; while(f>>n>>x>>y>>r){ auto L=[&](float a,float b){return Pt{x+a*cos(r)-b*sin(r),y+a*sin(r)+b*cos(r)};}; bool in=false,street=false; for(float a=-4;a<=4;a+=.25f){for(float b=1.f;b<=3.f;b+=.25f){Pt q=L(a,b); in|=W.Free(q,.27f)&&W.Linked(q);} Pt q=L(a,-1.8f); street|=W.Free(q,.27f)&&W.Linked(q);} auto&t=T[n]; ++t[0]; t[1]+=in; t[2]+=street; t[3]+=street&&!in; if(in){char b[60];sprintf(b," %s(%.1f %.1f)",n.c_str(),x,y);open+=b;} }
 for(auto&[k,t]:T)printf("%s: %d houses, front reachable %d, inside reachable %d, front reachable but shut %d\n",k.c_str(),t[0],t[2],t[1],t[3]); printf("open:%s\n",open.c_str()); }
