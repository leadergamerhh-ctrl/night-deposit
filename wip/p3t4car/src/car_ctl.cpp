#define main lanes_main
#include "car_lanes.cpp"
#undef main
int main(){Room Rm;World W(Rm);auto O=std::make_unique<Drive>(W,21,EHardness::Normal);Drive&D=*O;D.bDispatch=false;D.T.Traffic=0;D.T.People=0;D.SetFoot({2,-2},{0,-1},0,false,false);
 for(auto P:{std::vector<Pt>{{20,-8.4f},{20,10}},std::vector<Pt>{{-60,-8.4f},{-60,30}},std::vector<Pt>{{-22,-60},{60,-50}}}){Res R=Follow(D,EAuto::Sedan,P,9);printf("control through houses: ok %d code %.0f hit %.1f still %.1f end %.1f %.1f\n",R.ok,R.t,R.hit,R.still,R.end.X,R.end.Y);}}
