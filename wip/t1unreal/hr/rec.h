#pragma once
#include <cstdio>
inline FILE* Rec_ = nullptr; inline int Rec_Mute = 0;
inline void RecOp(int Op, float A=0, float B=0, float C=0, float D=0, float E=0, float F=0, float G=0, float H=0, float I=0) { if (!Rec_ || Rec_Mute) return; const float V[10] = {float(Op),A,B,C,D,E,F,G,H,I}; std::fwrite(V,4,10,Rec_); }
