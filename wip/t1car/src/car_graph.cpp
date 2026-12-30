#define YawOf YawOfD
#include "NRDrive.h"
#undef YawOf
#include "NRJob.h"
#include <cstdio>
#include <map>
#include <string>
using namespace nr;
int main(){Room Rm;World W(Rm);auto O=std::make_unique<Drive>(W,5,EHardness::Normal);Drive&D=*O;
 std::map<std::string,Pt> N={{"canal",{2.2f,-3.f}},{"walkway",{5.6f,5.f}},{"alley",{2.75f,13.4f}},{"yard",{19.8f,18.2f}},{"north alley",{10,35}},{"cut",{12.5f,-26}},{"cut lane",{12.5f,-34.4f}},{"court",{-55,3}},{"nw alley",{-55,14.2f}},{"canal west",{-55,-3}},{"back yard",{-66,27.1f}},{"nw north alley",{-55,34.1f}},{"hideout",{-80.5f,25.f}},{"quay",{-91,27.1f}},{"range",{-72,19.7f}},{"square",{71.3f,-22.4f}},{"canal east",{71,-17}},{"railway",{60,-26}},{"square lane",{71,-34.4f}},{"union",{-22,14}},{"railway n",{46,14}},{"union lane",{-22,-34}},{"railway lane",{46,-34}}};
 auto way=[&](Pt a,Pt b){auto P=W.Path(W.Nearest(a),W.Nearest(b));float L=0;Pt q=a;for(Pt p:P){L+=q.Dist(p);q=p;}return P.empty()?-1.f:L;};
 auto car=[&](Pt a,Pt b){Flow F;F.Start(D.Map,b);F.Finish(D.Map);int k=D.Map.Of(a);if(F.Far(k)>1e6f)return -1.f;float L=0;while(F.To(k)!=k&&F.To(k)>=0){int o=F.To(k);L+=D.Map.Best[k].Dist(D.Map.Best[o]);k=o;}return L;};
 const char*L[][3]={{"canal","walkway","f"},{"canal","cut","fc"},{"canal west","court","fc"},{"canal","union","fc"},{"walkway","alley","f"},{"alley","yard","fc"},{"alley","union","fc"},{"alley","railway n","fc"},{"yard","north alley","fc"},{"cut","cut lane","fc"},{"cut lane","union lane","fc"},{"cut lane","railway lane","fc"},{"court","nw alley","fc"},{"court","back yard","f"},{"back yard","nw north alley","fc"},{"back yard","hideout","fc"},{"hideout","quay","fc"},{"hideout","nw alley","f"},{"range","hideout","f"},{"square","canal east","f"},{"square","railway","f"},{"square","square lane","fc"}};
 for(auto&l:L){Pt a=N[l[0]],b=N[l[1]];float f=way(a,b),c=car(a,b),d=a.Dist(b);printf("%-10s %-15s %-2s straight %5.1f foot %6.1f car %6.1f%s\n",l[0],l[1],l[2],d,f,c,f<0||f>d*1.7+4?"  <-- foot":"");}
 printf("court to back yard by car: %.1f (design: no direct way)\n",car(N["court"],N["back yard"]));
 W.bShutterOpen=W.bBackOpen=true;W.Settle(); float lo=1e9,ld=1e9; for(auto&S:W.Spawns()){float a=way(S.At,jobmap::FrontOut),b=way(S.At,jobmap::BackOut);printf("spawn %.1f %.1f: straight %.0f, on foot front %.0f back %.0f\n",S.At.X,S.At.Y,S.At.Dist(jobmap::FrontOut),a,b);lo=std::min({lo,a,b});ld=std::min({ld,S.At.Dist(jobmap::FrontOut),S.At.Dist(jobmap::BackOut)});} printf("police: least way %.0f, least straight %.0f (design: 40 m or more)\n",lo,ld);
 for(const char*g:{"home_gate","home_yard","home_front","home_side","home_back"}){auto*P=W.Find(g);Pt o=P->At+P->Face*1.6f;printf("%s: out %.1f %.1f free %d way %.1f\n",g,o.X,o.Y,W.Free(o),way(P->At,o));}
 for(auto&P:W.Places())if(way(P.At,jobmap::FrontOut)<0)printf("PLACE %s cut off\n",P.Id);
}
