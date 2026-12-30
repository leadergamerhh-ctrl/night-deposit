#define main whole_main
#include "car_whole.cpp"
#undef main
int main(){nrg::Flow G;G.Boot("","","board",3);Drive&D=*G.World.Streets();Auto T;T.Model=EAuto::Getaway;T.At={-87.62f,27.10f};T.Yaw=2.813f;printf("fits %d half %.2f %.2f\n",D.Fits(T,T.At,T.Yaw,.12f),Drive::Def(T).Long,Drive::Def(T).Wide);for(float y=31;y>23;y-=.2f){printf("%6.1f ",y);for(float x=-92;x<-82;x+=.1f){Pt p{x,y};bool c=Drive::Gap(T,p)<=0;bool s=D.Flat.At(p)<=0;putchar(c&&s?'X':c?'c':s?'#':'.');}puts("");}}
