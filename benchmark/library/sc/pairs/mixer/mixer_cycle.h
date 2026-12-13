#pragma once
#include <systemc>
#include <cstdint>
#include "mixer_params.h"
namespace cbb_sc::mixer {
SC_MODULE(Model) {
 sc_core::sc_in<sc_dt::sc_uint<64>> x,z; sc_core::sc_in<bool> clk,rst; sc_core::sc_out<sc_dt::sc_uint<64>> y; unsigned ct[8]={127,126,123,120,115,109,102,94},st[8]={6,19,31,43,55,66,76,86};unsigned phase=0,addr=0,sw=0,ci=0,si=0,sw1=0,ci1=0,si1=0,q=0;int rc=127,rs=0,wave_c=127,wave_s=0;
 void eval(){[[maybe_unused]] uint64_t a=x.read().to_uint64(), b=z.read().to_uint64(), out=0; if(!rst.read()){phase=addr=sw=ci=si=sw1=ci1=si1=rs=wave_s=q=0;rc=wave_c=127;}else if(b&1){int re=a&15,im=(a>>4)&15;if(re&8)re-=16;if(im&8)im-=16;int pre=(re+im)*(wave_c-wave_s),p0=im*wave_c,p1=re*wave_s;int pp[2]={p1-p0+pre,p1+p0};q=0;for(int j=0;j<2;j++){unsigned bits=pp[j]&4095,h=bits>>10;bool over=h!=0&&h!=3;unsigned outlane=over?((bits&2048)?8:7):((bits>>7)&15);q|=outlane<<(4*j);}wave_c=sw1?rs:rc;wave_s=sw1?rc:rs;if(ci1)wave_c=-wave_c;if(si1)wave_s=-wave_s;rc=ct[addr];rs=st[addr];sw1=sw;ci1=ci;si1=si;unsigned p=((phase>>2)+((phase>>1)&1))&63,oct=p>>3;addr=(oct&1)?7-(p&7):(p&7);sw=(oct==1||oct==2||oct==5||oct==6);ci=oct>=2&&oct<=5;si=oct<4;phase=(phase+((a>>8)&255))&255;}out=q; y.write(out); }
 SC_CTOR(Model){SC_METHOD(eval); sensitive<<clk.pos()<<rst.neg();}
};
}
