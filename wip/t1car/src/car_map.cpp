#include "NRDrive.h"
#include <cstdio>
using namespace nr;
int main(){Room R;World W(R);Drive D(W,21,EHardness::Normal);FILE*f=fopen("map.bin","wb");int w=0,h=0;const float s=8;w=int((district::MaxX-district::MinX)*s);h=int((district::MaxY-district::MinY)*s);fwrite(&w,4,1,f);fwrite(&h,4,1,f);for(int y=0;y<h;++y)for(int x=0;x<w;++x){Pt p{district::MinX+x/s,district::MaxY-y/s};unsigned char c=W.Free(p,.05f)?(W.OnRoad(p)?60:D.KindOf(p)==2?130:100):0;if(c&&D.Flat.At(p)<1.0f)c-=30;fwrite(&c,1,1,f);}fclose(f);
f=fopen("lanes.txt","w");for(auto&L:W.Lanes())if(!L.bWalk)fprintf(f,"%d %f %f %f %f\n",L.Kind,L.A.X,L.A.Y,L.B.X,L.B.Y);fclose(f);f=fopen("places.txt","w");for(auto&P:W.Places())fprintf(f,"%s %f %f\n",P.Id,P.At.X,P.At.Y);fclose(f);
f=fopen("cars.txt","w");for(auto&C:D.Cars)if(!C.bGhost)fprintf(f,"%d %d %f %f %f %f %f\n",int(C.Model),int(C.By),C.At.X,C.At.Y,C.Yaw,Drive::Def(C).Long,Drive::Def(C).Wide);fclose(f);printf("%f %f %f %f\n",district::MinX,district::MaxY,s,0.f);}
