#define NR_SOLID_CHECK
#define main solid_main
#include "Tests/solid_check.cpp"
#undef main
int main(int c,char**v){ Drawn A;A.Load(v[1]);JobSetup S;S.Seed=5;Job J(S);World&W=J.W;for(size_t K=0;K<W.Cars().size();++K)W.Leave(int(K));W.Settle();auto O=std::make_unique<Drive>(W,5,EHardness::Normal);Drive&D=*O;
 for(int i=2;i+2<c;i+=3){Pt p{(float)atof(v[i]),(float)atof(v[i+1])};float y=atof(v[i+2])/57.29578f;Auto T;T.Model=EAuto::Sedan;auto&Q=Drive::Def(T);Pt f=Ahead(y),l{-f.Y,f.X};printf("car %.1f %.1f yaw %.0f fits %d, 10 cm on %d\n",p.X,p.Y,y*57.3,D.Fits(T,p,y,0.f),D.Fits(T,p+f*.1f,y,0.f));
  // map: # wall of rules (static), o drawn between .35 and 1.25, * both, + drawn low/high only, C car
  for(float Y=p.Y+4;Y>p.Y-4;Y-=.25f){for(float X=p.X-5;X<p.X+5;X+=.125f){Pt q{X,Y};int w;bool r=D.Flat.At(q)<.02f;A.Side(q,.35f,1.25f,.07f,w);bool o=w>=0;A.Side(q,.02f,3.3f,.07f,w);bool h=w>=0;Pt e=q-p;bool k=std::fabs(Dot(e,f))<Q.Long&&std::fabs(Cross(f,e))<Q.Wide;putchar(o?(r?'*':k?'X':'o'):r?'#':h?'+':k?'c':'.');}putchar('\n');} std::map<std::string,int>N;for(float a=-4;a<4;a+=.2f)for(float b=-4;b<4;b+=.2f){int w;A.Side(p+Pt{a,b},.1f,2.4f,.15f,w);if(w>=0)++N[A.Names[w]];}for(auto&n:N)printf("   %s %d\n",n.first.c_str(),n.second); } }
