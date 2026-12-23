// Parameter fuzz test (all 121 parameters random, 900 runs). Build with sanitizers:
//   g++ -std=c++17 -O1 -g -fsanitize=address,undefined -ISource -Itools tools/fuzz_test.cpp Source/Presets.cpp -o fuzz_test
#include "common.h"
#include <random>
using namespace tool;
int main(){ std::mt19937 rng(7); std::uniform_real_distribution<float> u(0,1);
 for(int it=0; it<900; ++it){ Rig r(it%3?48000:44100, it%2?512:64); r.prep(); r.preset(it%300);
   for(int k=0;k<NUM_PARAMS;++k){ auto& d=paramDefs()[k]; float x=u(rng); float v=d.min+(d.max-d.min)*x; if(d.type!=0) v=std::round(v); r.e.params[k]=v; }
   r.msg(0,0x90,36+it%48,100); r.msg(0,0x90,48+it%30,80); r.run(0.25); r.msg(0,0x80,36+it%48,0); r.run(0.1);
   if(!std::isfinite(r.peak())) printf("it %d NaN\n",it);
 } puts("fuzz done"); }
