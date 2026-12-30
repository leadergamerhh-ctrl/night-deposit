#define main whole_main
#include "car_whole.cpp"
#undef main
int main(){nrg::Flow G;G.Boot("","","board",3);G.StartJob(nrg::EStart::Loud);nr::Job&J=*G.World.Rules();nr::World&W=J.W;Drive&D=*G.World.Streets();for(int k=0;k<60;++k){Hand K;G.Frame(K,Dt);G.Seen();}
 Pt q{4.9f,14.8f};printf("static %.2f free %d free0 %d floor %.2f reachable %d\n",D.Flat.At(q),W.Free(q),W.Free(q,.01f),W.Floor(q,2),J.Reachable(q));for(auto&C:W.Cars())if(C.bHere&&C.At.Dist(q)<8)printf("car model %d who %d at %.1f %.1f\n",C.Model,C.Who,C.At.X,C.At.Y);for(auto&C:D.Cars)if(!C.bGhost&&C.At.Dist(q)<8)printf("drive car %d guest %d by %d at %.1f %.1f gap %.2f\n",int(C.Model),C.bGuest,int(C.By),C.At.X,C.At.Y,Drive::Gap(C,q));printf("job car %.1f %.1f state %d\n",J.CarAt.X,J.CarAt.Y,int(J.Car));
 for(float y=17;y>11;y-=.25f){for(float x=1;x<10;x+=.125f){Pt p{x,y};putchar(p.Dist(q)<.1f?'B':W.Free(p)?'.':W.Free(p,.02f)?'o':D.Flat.At(p)<.02f?'#':'c');}printf(" %.2f\n",y);}
 // everywhere near, does reach work: E at the bag
 for(float r=.3f;r<1.6f;r+=.1f){int n=0;for(int h=0;h<32;++h){Pt s=q+nr::Heading(h*.19635f)*r;n+=W.Free(s)&&J.Reachable(s);}printf("ring %.1f free %d;",r,n);}puts("");}
