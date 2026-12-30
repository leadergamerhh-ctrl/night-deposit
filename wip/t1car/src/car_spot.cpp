#include "NRDrive.h"
#include <cstdio>
#include <memory>
using namespace nr;
int main(){Room R;World W(R);Drive D(W,1,EHardness::Normal);printf("map x %.1f..%.1f y %.1f..%.1f\n",district::MinX,district::MaxX,district::MinY,district::MaxY);Pt P{-69.854f,68.139f};printf("free .2 %d, .3 %d, wall distance %.2f, way to shop %zu, way to hideout %zu\n",W.Free(P,.2f),W.Free(P,.3f),D.Flat.At(P),W.Path(P,{2.2f,-1.6f}).size(),W.Path(P,{-91,27}).size());for(float y=64;y<71;y+=.5f){for(float x=-74;x<-64;x+=.5f)printf("%c",W.Free({x,y},.2f)?(W.Path({x,y},{2.2f,-1.6f}).empty()?'?':'.'):'#');printf("  y %.1f\n",y);}}
