#pragma once
#include <stdint.h>
namespace tdj {
enum Lock : uint8_t { Ready, Off, Shipping };
enum Action { None, Pack, Service };
inline int percent(int mv){
  constexpr int m[]={3200,3500,3700,4000,4200},v[]={1,10,50,75,100};
  if(mv<3200)return 0;
  for(int i=1;i<5;i++)if(mv<=m[i])
    return v[i-1]+(mv-m[i-1])*(v[i]-v[i-1])/(m[i]-m[i-1]);
  return 100;
}
struct Axis {
  int low, mid, high; // physical left/up, center, right/down, in raw ADC counts
  bool valid() const {
    return low>=0 && high>=0 && low<=4095 && high<=4095 &&
      ((mid-low>=128 && high-mid>=128)||(low-mid>=128 && mid-high>=128));
  }
  int mapRaw(int v,bool pcjr) const {
    if(!valid()) return 16384;
    int sign=high>low?1:-1;
    int x=(v-low)*sign, span=(high-low)*sign, c=(mid-low)*sign;
    if(x<=0) return 0;
    if(x>=span) return 32767;
    // The inverse of a resistive divider is a fractional linear function.
    // Three measured positions determine the curve, including reversed axes.
    if(pcjr) {
      int64_t a=int64_t(x)*(span-c), b=int64_t(span-x)*c;
      return int((32767*a+(a+b)/2)/(a+b));
    }
    return x<=c ? x*16384/c : 16384+(x-c)*16383/(span-c);
  }
};
struct Config {
  uint32_t tag;
  Axis x,y;
  uint8_t pcjr,dead;
  bool valid() const {return tag==0x54444a02 && x.valid() && y.valid() && pcjr<=1 && dead<=10;}
};
inline Config defaults(bool jr) {
  Axis a=jr?Axis{0,2155,2824}:Axis{0,1650,3300};
  return {0x54444a02,a,a,uint8_t(jr),1};
}
inline int smooth(int v,int old){
  int delta=v-old;
  // Pass calibrated stops through exactly. Rounding a one-count
  // difference back to old would otherwise prevent convergence.
  if(v==0 || v==32767 || delta>384 || delta < -384 || (delta>=-1 && delta<=1))return v;
  return (old*2+v+1)/3;
}
inline int centered(int v,int percent) {
  int d=16384*percent/100;
  if(v<16384-d) return v*16384/(16384-d);
  if(v>16384+d) return 16384+(v-16384-d)*16383/(16383-d);
  return 16384;
}
enum Wiring { Unknown, Tandy, Junior };
// A grounded two-terminal axis cannot source voltage without bias.
// Reject rail, near-ground, drifting and mixed readings. Thresholds are bench candidates.
inline Wiring classify(int off,int on,int again){
  if(again-off>80 || off-again>80 || on<240 || on>=4000 || on+80<off) return Unknown;
  if(off<=80 && again<=80 && on<3700) return Junior;
  if(off>=240 && again>=240) return Tandy;
  return Unknown;
}
struct Detector {
  Wiring prior=Unknown;
  int streak=0;
  Wiring observe(Wiring x,Wiring y){
    Wiring w=x==y?x:Unknown;
    streak=w!=Unknown?(prior==w?streak+1:1):0;
    prior=w;
    return streak>=3?w:Unknown;
  }
};
struct Chord {
  uint32_t since=0;
  bool held=false,latched=false;
  Action pending=None;
  Action poll(int buttons,int y,bool known,uint32_t now){
    if(!buttons)latched=false;
    Action next=buttons!=3||latched?None:
      (!known||y<6000)?Service:y>26767?Pack:None;
    if(next!=pending){pending=next;since=now;}
    held=next!=None;
    if(!held||now-since<5000)return None;
    held=false;latched=true;
    return next;
  }
};
inline bool unlock(Lock lock,int keys,uint32_t held) {
  return lock==Ready || (keys==3 && held>=5000);
}
inline bool moved(int a,int b){return a-b>640||b-a>640;}
inline bool timedOut(uint32_t now,uint32_t last){return now-last>=300000;}
inline int period(uint32_t now,uint32_t last){return now-last>=60000?40:10;}
}
