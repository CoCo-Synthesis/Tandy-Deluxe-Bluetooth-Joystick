#include "../Deluxe/Controls.h"
#include "../Deluxe/Diagnostics.h"
using namespace tdj;
#define CHECK(c) do{if(!(c))return __LINE__;}while(0)
extern "C" int check(){
  AxisStats stats;
  stats.add(0);stats.add(2);stats.add(0);
  CHECK(stats.codes==2&&stats.window.span()==2&&stats.travel.span()==2);
  stats.window={};
  stats.add(4095);stats.add(4094);
  CHECK(stats.codes==4&&stats.window.span()==1&&stats.travel.span()==4095);
  for(int i=0;i<4096;++i)stats.add(i);
  CHECK(stats.codes==4096);
  stats={};stats.add(4095);
  CHECK(stats.codes==1&&stats.window.span()==0&&stats.travel.lo==4095);
  CHECK(percent(0)==0&&percent(3199)==0&&percent(3200)==1);
  CHECK(percent(3500)==10&&percent(3600)==30&&percent(3700)==50);
  CHECK(percent(4000)==75&&percent(4200)==100&&percent(4350)==100);
  for(int mv=1;mv<4500;mv++)CHECK(percent(mv)>=percent(mv-1));
  for(int j=0;j<2;++j){
    Config c=defaults(j);CHECK(c.valid());
    for(int r=0;r<2;r++){
      Axis a=c.x;if(r){int t=a.low;a.low=a.high;a.high=t;}
      CHECK(a.valid()&&a.mapRaw(a.mid,j)==16384);
      CHECK(a.mapRaw(a.low,j)==0&&a.mapRaw(a.high,j)==32767);
      int prev=-1;
      for(int i=0;i<=4095;i++){int y=a.mapRaw(r?4095-i:i,j);CHECK(y>=prev&&y<=32767);prev=y;}
    }
  }
  Axis bad={0,1,100};CHECK(!bad.valid());
  Axis d={0,2100,2800};CHECK(d.mapRaw(1400,true)==8192);
  CHECK(centered(16383,1)==16384&&centered(0,10)==0&&centered(32767,10)==32767);
  // On the PCjr a slow approach could leave the old filter one count
  // short, then the 3% dead-zone rescale produced 1 and 32765 in Windows.
  for(int dead=0;dead<=10;dead++){
    for(int distance=0;distance<=385;distance++){
      CHECK(centered(smooth(0,distance),dead)==0);
      CHECK(centered(smooth(32767,32767-distance),dead)==32767);
    }
  }
  CHECK(smooth(16384,16383)==16384&&smooth(16384,16385)==16384);
  CHECK(smooth(15300,15000)==15100&&smooth(14000,15000)==14000);
  CHECK(period(59999,0)==10&&period(60000,0)==40);
  CHECK(timedOut(300000,0)&&!timedOut(299999,0)&&timedOut(299990,0xfffffff6));
  CHECK(!unlock(Shipping,1,9000)&&!unlock(Shipping,3,4999)&&unlock(Shipping,3,5000));
  CHECK(!unlock(Off,1,9999)&&unlock(Off,3,5000));
  for(int buttons=0;buttons<=3;buttons++){
    CHECK(unlock(Ready,buttons,0));
    CHECK(unlock(Shipping,buttons,60000)==(buttons==3));
  }
  CHECK(!moved(640,0)&&moved(641,0)&&!moved(0,640)&&moved(0,641));
  CHECK(!timedOut(299989,0xfffffff6)&&period(59990,0xfffffff6)==40);
  // USB bench, no harness. The off reading drifts after enabling either pull.
  CHECK(classify(244,3297,1376)==Unknown&&classify(173,3296,1002)==Unknown);
  CHECK(classify(235,3297,1381)==Unknown&&classify(160,3297,1001)==Unknown);
  CHECK(classify(221,3297,1391)==Unknown&&classify(150,3297,1008)==Unknown);
  // PCjr bench. A floating X can look like a three-terminal pot on the
  // first pass. Never commit a mixed pair or carry it into the next streak.
  Detector bench;
  CHECK(bench.observe(classify(1388,3296,1341),classify(0,2049,1))==Unknown);
  CHECK(bench.observe(classify(465,3296,1221),classify(0,2049,0))==Unknown);
  CHECK(bench.observe(classify(411,3296,1295),classify(1,2049,1))==Unknown);
  CHECK(bench.observe(classify(1,2274,1),classify(1,2041,1))==Unknown);
  CHECK(bench.observe(classify(1,2272,0),classify(1,2049,1))==Unknown);
  CHECK(bench.observe(classify(1,2278,5),classify(1,2049,1))==Junior);
  CHECK(classify(0,2100,16)==Junior&&classify(1600,2300,1590)==Tandy);
  CHECK(classify(0,4095,0)==Unknown&&classify(0,0,0)==Unknown);
  CHECK(classify(700,2100,1300)==Unknown&&classify(100,2000,100)==Unknown);
  Detector dtr;
  Wiring profiles[]={Tandy,Junior};for(Wiring w:profiles){
    CHECK(dtr.observe(w,w)==Unknown&&dtr.observe(w,w)==Unknown);
    CHECK(dtr.observe(Tandy,Junior)==Unknown);
    CHECK(dtr.observe(w,w)==Unknown&&dtr.observe(w,w)==Unknown&&dtr.observe(w,w)==w);
  }
  for(int y=0;y<=32767;y+=4096){
    Chord g;
    CHECK(g.poll(3,y,true,0)==None&&g.poll(3,y,true,4999)==None);
    CHECK(g.poll(3,y,true,5000)==(y<6000?Service:y>26767?Pack:None));
    CHECK(g.poll(3,y,true,15000)==None);
  }
  Chord g;
  CHECK(g.poll(3,0,true,0)==None&&g.poll(3,32000,true,4999)==None);
  CHECK(g.poll(3,32000,true,5000)==None&&g.poll(1,32000,true,10000)==None);
  CHECK(g.poll(3,16384,false,0xfffffff0)==None&&g.poll(3,16384,false,4984)==Service);
  CHECK(g.poll(3,32000,true,11000)==None&&g.poll(3,32000,true,17000)==None);
  CHECK(g.poll(0,0,true,18000)==None&&g.poll(3,32000,true,20000)==None&&g.poll(3,32000,true,25000)==Pack);
  return 0;
}
#ifndef __wasm__
int main(){return check();}
#endif
