#pragma once
#include "Controls.h"
namespace tdj {
struct Range {
  int lo=4095,hi=0;
  void add(int sample){
    if(sample<lo)lo=sample;
    if(sample>hi)hi=sample;
  }
  int span() const {return hi-lo;}
};
struct AxisStats {
  Range window,travel;
  uint8_t seen[512]={};
  int codes=0;
  // One bit per 12-bit ADC code, including both rails.
  void add(int sample){
    window.add(sample);
    travel.add(sample);
    uint8_t &bucket=seen[sample>>3],bit=1u<<(sample&7);
    if(!(bucket&bit)){bucket|=bit;++codes;}
  }
};
inline const char *profileName(Wiring w){
  return w==Junior?"PCjr":w==Tandy?"Tandy":"Pending";
}
}
