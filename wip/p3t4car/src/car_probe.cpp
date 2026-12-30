#define main other
#include "car_uecam.cpp"
#undef main
int main(int c,char**v){load(v[1],false);float x,y,z;while(scanf("%f %f %f",&x,&y,&z)==3){float p[3]={x,y,z};int w;float d=dist(p,.99f,w);float a[3]={x-3,y,z},b[3]={x+3,y,z};int r=ray(a,b);printf("%.2f %.2f %.2f: %.3f %s, ray %s\n",x,y,z,d,w<0?"-":Ks[size_t(w)].n.c_str(),r<0?"-":Ks[size_t(r)].n.c_str());}}
