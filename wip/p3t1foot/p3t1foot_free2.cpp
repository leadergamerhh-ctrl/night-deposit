#include <bits/stdc++.h>
#define private public
#include "NRWorld.h"
#include "NRJob.h"
#undef private
using namespace std; using namespace nr;
int main(){ Room R; World W(R); W.Settle(); const float P[][2]={{52,68.45},{52,-88.65},{13.7,0.05},{-79,48.2},{-40.3,-88.65},{20.9,68.45},{28.4,48.2},{23,-68.4},{-66.6,-20.25},{91.5,.05},{-36.75,24},{61.75,24},{108.4,67.25},{-66.5,-1.15},{118,68.45}};
 for(auto&p:P){ printf("%.2f %.2f: he stands up to",p[0],p[1]); for(int k=0;k<4;++k){float w=k*1.570796f;int c=(int)round(cos(w)),s=(int)round(sin(w)); for(float d=0;d<1.2f;d+=.05f){Pt q{p[0]+c*d,p[1]+s*d}; if(W.Free(q,.27f)&&W.Linked(q)){printf("  (%.2f %.2f)",q.X,q.Y);break;}}} puts(""); } }
