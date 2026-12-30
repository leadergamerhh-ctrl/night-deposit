// foot tester: every place where the walkable ground ends at a solid. How far is it from the solid's edge to the next drawn thing between 0.25 and 1.75 m?
#include <bits/stdc++.h>
#define private public
#include "NRWorld.h"
#include "NRJob.h"
#undef private
using namespace std; using namespace nr;
int main(){ Room R; World W(R); W.bShutterOpen=W.bBackOpen=true; for(auto&D:R.Doors)D.bOpen=true; W.Settle();
 unordered_map<long,vector<array<float,3>>> G; auto key=[](float x,float y){return long(floor(x/.5f))*100003+long(floor(y/.5f));}; ifstream f("pts_all.txt"); float x,y,z; string n; size_t c=0; while(f>>x>>y>>z>>n){ G[key(x,y)].push_back({x,y,z}); ++c;} printf("%zu drawn points\n",c);
 vector<array<float,3>> B; long tested=0; const float S=.1f; for(int i=-1060;i<1190;++i)for(int j=-900;j<900;++j){ const Pt p{i*S,j*S}; if(W.Free(p,.05f))continue; bool edge=false; for(int k=0;k<8&&!edge;++k){const float w=k*.785398f; const Pt q{p.X+cos(w)*.4f,p.Y+sin(w)*.4f}; edge=W.Free(q,.27f)&&W.Linked(q);} if(!edge)continue; ++tested; const float F=W.Floor({p.X,p.Y},0.f); float best=2.f; for(int a=-3;a<=3;++a)for(int b=-3;b<=3;++b){auto it=G.find(key(p.X+a*.5f,p.Y+b*.5f)); if(it==G.end())continue; for(auto&q:it->second){ best=min(best,hypot(q[0]-p.X,q[1]-p.Y)); }} if(best>.2f)B.push_back({p.X,p.Y,best}); }
 printf("%ld edge cells, %zu further than 0.20 m from anything drawn\n",tested,B.size()); vector<int> g(B.size(),0); vector<array<float,6>> C; for(size_t a=0;a<B.size();++a)if(!g[a]){ g[a]=1; vector<int>s{int(a)}; array<float,6>k{1e9,-1e9,1e9,-1e9,0,0}; while(!s.empty()){int q=s.back();s.pop_back();k={min(k[0],B[q][0]),max(k[1],B[q][0]),min(k[2],B[q][1]),max(k[3],B[q][1]),max(k[4],B[q][2]),k[5]+1};for(size_t b=0;b<B.size();++b)if(!g[b]&&hypot(B[b][0]-B[q][0],B[b][1]-B[q][1])<.35f){g[b]=1;s.push_back(b);}} C.push_back(k);} sort(C.begin(),C.end(),[](auto&a,auto&b){return a[4]>b[4];}); printf("%zu places\n",C.size()); int m=0; for(auto&k:C)if(k[4]>.6f)printf("  x %.1f..%.1f y %.1f..%.1f  up to %.2f m, %.0f cells\n",k[0],k[1],k[2],k[3],k[4],k[5]); }
