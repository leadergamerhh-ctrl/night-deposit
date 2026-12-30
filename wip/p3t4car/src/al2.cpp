#define main whole_main
#include "car_whole.cpp"
#undef main
int main(){ nrg::Flow G;G.Boot("","","board",7);Player P(G,false);G.Roam();for(int k=0;k<60;++k)P.Go();Drive&D=*G.World.Streets(); for(auto&C:D.Cars)if(!C.bGhost&&C.At.Dist({1,14.15f})<8)printf("car %d model %d by %d at %.2f %.2f yaw %.0f sleep %d\n",C.Id,int(C.Model),int(C.By),C.At.X,C.At.Y,C.Yaw*57.3,C.bSleep);
 // take the car that really stands there, or one a bit to the side
 int I=-1; for(size_t k=0;k<D.Cars.size();++k)if(!D.Cars[k].bGhost&&D.Cars[k].At.Dist({1,14.15f})<5)I=int(k); if(I<0){printf("none\n");return 0;} printf("taken by key: %d\n",(G.World.Place(4.9f,16.9f,0),P.GetIn(I,40))); P.NoFoot(); 
 std::vector<Pt> p={{-86,14.2f},{-81,27.1f}}; int f=0; for(Pt to:p){nr::Flow F;F.Start(D.Map,to);F.Finish(D.Map);for(int k=0;k<60*40;++k){auto&C=D.Cars[size_t(D.Mine)];float g=C.At.Dist(to);bool end=to.Dist(p.back())<.1f;if(g<(end?1.8f:9.f))break;Controls W=D.Pilot(C,F,end&&g<14?std::max(0.f,(g-1)*1.1f):11.f,6.f,Dt);D.Heat=0;P.Wheel(W);P.Go();if(++f%60==0){const auto&E=G.Now().View.Eye;const auto*Q=G.World.Shown().Car();printf("alley_%02d car %.2f %.2f %.3f eye %.2f %.2f %.2f %.3f %.3f %.1f v %.1f\n",f/60,Q->X,Q->Y,Q->Yaw,E.X,E.Y,E.Z,E.Yaw,E.Pitch,E.Up,Q->Speed);}}} }
