// one voice, many hits: stdin lines "voice nq q... tune-args(5) volts seconds"; stdout float32
#include "Audio/Tuned.h"

#include <iostream>
#include <vector>
#include <memory>
#include <cstdio>
#include <fcntl.h>
#include <io.h>
using namespace omega::rd9;
int main(){ _setmode(_fileno(stdout),_O_BINARY); int v,n; const double R=96000;
 while(std::cin>>v>>n){ for(int i=0;i<n;++i)std::cin>>omega::rd9::q[i]; float a[5],volts; double sec; for(auto&x:a)std::cin>>x; std::cin>>volts>>sec;
  auto b=std::make_unique<BassDrum>(); auto s=std::make_unique<SnareDrum>(); auto t=std::make_unique<Tom>(); auto r=std::make_unique<Rim>(); auto h=std::make_unique<Hands>();
  b->prepare(R); s->prepare(R); t->prepare(R, v==3?lowTomParts:v==4?midTomParts:hiTomParts); r->prepare(R); h->prepare(R);
  static int go=0; unsigned seed=12345u+7919u*(unsigned)(go++%6); omega::circuit::OnePole top; top.prepare(R,12000.0); const float nv=0.35f/(0.577f*std::sqrt(top.step));
  omega::circuit::Filter one,two; one.tune(R,21000,.54); two.tune(R,21000,1.31);
  auto tick=[&]{ seed^=seed<<13; seed^=seed>>17; seed^=seed<<5; const float z=top.low((float)((int)seed)/2147483648.0f*nv);
   switch(v){case 1:return b->next(z,a[0],a[1],a[2],a[3],a[4]); case 2:return s->next(z,a[0],a[1],a[2]); case 6:return r->next(); case 7:return h->next(z); default:return t->next(z,a[0],a[1]);} };
  for(int i=0;i<9600;++i)tick();
  switch(v){case 1:b->strike(volts);break;case 2:s->strike(volts);break;case 6:r->strike(volts);break;case 7:h->strike(volts);break;default:t->strike(volts);}
  std::vector<float> o; for(int i=0;i<(int)(sec*R);++i){const float x=two.process(one.process(tick()).low).low; if(!(i&1))o.push_back(x);}
  fwrite(o.data(),4,o.size(),stdout); fflush(stdout);} }
