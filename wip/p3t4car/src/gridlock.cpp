#define main whole_main
#include "car_whole.cpp"
#undef main
int main(int c,char**v){ uint32_t seed=atoi(v[1]); int mins=atoi(v[2]); nrg::Flow G;G.Boot("","","board",seed);Player P(G,false);G.Roam();Hand K;Drive&D=*G.World.Streets(); for(int f=0;f<mins*3600;++f){G.Frame(K,1/60.f);G.Seen();K.After();}
 int n=0,ppl=0; FILE*o=fopen("o/grid.txt","w"); for(auto&C:D.Cars)if(!C.bGhost){fprintf(o,"c %d %d %.2f %.2f %.3f\n",int(C.Model),int(C.By),C.At.X,C.At.Y,C.Yaw); if(C.By==EDriver::Traffic&&C.At.Dist({-96,-10})<32)++n;} for(auto&B:D.People)if(B.bUsed){fprintf(o,"p %.2f %.2f %.2f\n",B.At.X,B.At.Y,Len(B.V)); if(D.W.OnRoad(B.At)&&B.At.Dist({-96,-10})<20)++ppl;} fclose(o); printf("seed %u minute %d: %d traffic cars within 32 m of the crossing, %d people on its road\n",seed,mins,n,ppl);
 // he comes out of the garage on foot and looks
 int I=D.AddCar(EAuto::Getaway,{-20,-8.f},1.57f,EDriver::None); if(I<0){printf("no room\n");return 1;} D.SeatIn(I); P.NoFoot();P.Go(); std::vector<Pt> w={{-86,-8.4f},{-96,-2},{-96,14}}; float f0=P.frames; bool ok=true; for(Pt q:w){bool k=DriveTo(P,G,q,6,11,60,nullptr,false);printf("  to %.0f %.0f %s after %.0f s, at %.1f %.1f\n",q.X,q.Y,k?"ok":"NOT",(P.frames-f0)/60,D.Spot().X,D.Spot().Y);ok&=k;if(!k)break;} bool h=DriveTo(P,G,D.Hideout,1.6f,10,90,&D.Home);printf("  home %d after %.0f s (free road: about 17 s)\n",h,(P.frames-f0)/60); }
