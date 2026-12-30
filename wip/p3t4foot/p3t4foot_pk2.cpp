#include "Core/NRJob.h"
#include <cstdio>
using namespace nr;
int main(){ JobSetup S; S.Seed=5; Job J(S); World&W=J.W; W.bShutterOpen=W.bBackOpen=true; for(auto&D:W.Shop.Doors)D.bOpen=true; W.Settle();
 for(Pt P:{Pt{21.2f,2.8f},Pt{21.3f,3.7f},Pt{21.0f,3.5f},Pt{20.1f,2.f},Pt{19.6f,7.1f}}){ const Pt N=W.Nearest(P); std::printf("%.1f %.1f free %d linked %d reach %d path %zu | nearest %.2f %.2f reach %d path %zu floor %.2f\n",double(P.X),double(P.Y),W.Free(P),W.Linked(P),J.Reachable(P),W.Path(P,jobmap::FrontOut).size(),double(N.X),double(N.Y),J.Reachable(N),W.Path(N,jobmap::FrontOut).size(),double(W.Floor(P,.3f))); } }
