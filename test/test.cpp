#include "../src/CompressorEngine.h"
#include <cstdio>
int main(){ fc::Compressor c; c.prepare(48000); fc::Params p; p.psi=200; c.set(p); float gr=0;
 for(int i=0;i<48000;++i){ float l=0.5f*std::sin(i*0.05f), r=l; gr=c.process(l,r); if(!std::isfinite(l)) return 1; }
 std::printf("GR=%.1f dB\n",gr); return gr>1?0:1; }
