#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <BleGamepad.h>
#include <WiFi.h>
#include <WebServer.h>
#include <esp_ota_ops.h>
#include <esp_sleep.h>
#include <esp_random.h>
#include <driver/gpio.h>
#include <driver/rtc_io.h>
#include "Controls.h"
#if !CONFIG_IDF_TARGET_ESP32C6
#error Select DFRobot FireBeetle 2 ESP32-C6
#endif
// Override the Arduino core's early confirmation of an OTA trial.
extern "C" bool verifyRollbackLater(){return true;}
using namespace tdj;
constexpr char VERSION[]="2.0.0-alpha.2";
constexpr char FAMILY[]="CoCoSynthesis-TDJ-C6-OTA-v2";
constexpr int FIRE=4,SECOND=5;
Preferences nv;
Config cfg;
BleGamepad pad("Tandy Deluxe Joystick","RetroMod");
BleGamepadConfiguration descriptor;

bool portal=false, trial=false;
uint32_t started,lastActive,lastBattery;
int anchorX,anchorY,fx,fy;
Chord combo;
Detector detector;
bool known=false;
uint32_t lastProbe;
constexpr int POT_RETURN=19;
static_assert(SDA==POT_RETURN,"Check FireBeetle pinout");
int keys(){return (!digitalRead(FIRE)) | ((!digitalRead(SECOND))<<1);}
int debounced(){
  static int candidate=0,stable=0;
  static uint32_t changed=0;
  int k=keys();
  if(candidate!=k){candidate=k;changed=millis();}
  if(millis()-changed>=15) stable=k;
  return stable;
}
void led(bool on){digitalWrite(LED_BUILTIN,on?HIGH:LOW);}
void blink(int n){while(n--){led(true);delay(90);led(false);delay(110);}}
int sampleAxis(int p){
  analogRead(p);
  int sum=0,lo=4095,hi=0;
  for(int i=0;i<10;i++){
    int v=analogRead(p);sum+=v;if(v<lo)lo=v;if(v>hi)hi=v;
  }
  return (sum-lo-hi+4)/8;
}
bool bias(bool jr){
  for(int i=2;i<=3;i++){
    (void)analogRead(i); // initialize ADC before enabling the weak pull
    if(gpio_set_pull_mode((gpio_num_t)i,jr?GPIO_PULLUP_ONLY:GPIO_FLOATING)!=ESP_OK) return false;
  }
  delay(5);return true;
}
Wiring probe(){
  int off[2],on[2],again[2];
  for(int *pair:{off,on,again}){
    if(!bias(pair==on))return Unknown;
    pair[0]=sampleAxis(2);pair[1]=sampleAxis(3);
  }
  Serial.printf("X %d/%d/%d Y %d/%d/%d (off/on/off)\n",off[0],on[0],again[0],off[1],on[1],again[1]);
  return detector.observe(classify(off[0],on[0],again[0]),classify(off[1],on[1],again[1]));
}
bool detect(){
  lastProbe=millis();
  Wiring w=probe();
  if(w==Unknown)return false;
  Config next=defaults(w==Junior);
  if(!bias(next.pcjr))return false;
  cfg=next;
  known=true;
  if(nv.putBytes("config",&cfg,sizeof(cfg))!=sizeof(cfg))Serial.println("Profile active only until restart");
  Serial.println(cfg.pcjr?"PCjr detected":"Tandy detected");
  return true;
}
int battery(){
  int mv=analogReadMilliVolts(0)*2;
  const int m[]={3200,3500,3700,4000,4200},v[]={1,10,50,75,100};
  if(mv<=3200)return 1;
  for(int i=1;i<5;i++) if(mv<=m[i]) return map(mv,m[i-1],m[i],v[i-1],v[i]);
  return 100;
}
void waitRelease(){
  uint32_t t=millis();
  while(millis()-t<60){if(keys())t=millis();delay(5);}
}
void sleepNow(){
  led(false);
  // A held key must not cause an immediate wake loop.
  waitRelease();
  gpio_set_pull_mode(GPIO_NUM_2,GPIO_FLOATING);
  gpio_set_pull_mode(GPIO_NUM_3,GPIO_FLOATING);
  pinMode(POT_RETURN,INPUT);
  for(int i=4;i<=5;i++){
    auto p=(gpio_num_t)i;
    ESP_ERROR_CHECK(rtc_gpio_init(p));
    ESP_ERROR_CHECK(rtc_gpio_set_direction(p,RTC_GPIO_MODE_INPUT_ONLY));
    ESP_ERROR_CHECK(rtc_gpio_pulldown_dis(p));
    ESP_ERROR_CHECK(rtc_gpio_pullup_en(p));
  }
  ESP_ERROR_CHECK(esp_sleep_enable_ext1_wakeup_io((1ULL<<FIRE)|(1ULL<<SECOND),ESP_EXT1_WAKEUP_ANY_LOW));
  esp_deep_sleep_start();
}
bool setLock(Lock l){return nv.putUChar("lock",uint8_t(l))==1;}
void gate(){
  auto mode=Lock(nv.getUChar("lock",Ready));
  if(mode==Ready)return;
  if(mode!=Off && mode!=Shipping)mode=Shipping;
  uint32_t t=millis();
  while(keys()!=3 && millis()-t<450)delay(10);
  if(keys()!=3)sleepNow();
  t=millis();
  while(!unlock(mode,keys(),millis()-t)){
    if(keys()!=3)sleepNow();
    led((millis()/200)%2);delay(10);
  }
  if(!setLock(Ready))sleepNow();
  blink(2);waitRelease();
}
void confirmImage(){
  if(trial){
    ESP_ERROR_CHECK(esp_ota_mark_app_valid_cancel_rollback());
    trial=false;
  }
}
#include "Service.h"
void beginJoystick(){
  Serial.begin(115200);
  pinMode(LED_BUILTIN,OUTPUT);led(false);
  if(esp_sleep_get_wakeup_cause()==ESP_SLEEP_WAKEUP_EXT1){
    rtc_gpio_deinit(GPIO_NUM_4);rtc_gpio_deinit(GPIO_NUM_5);
  }
  pinMode(FIRE,INPUT_PULLUP);pinMode(SECOND,INPUT_PULLUP);
  esp_ota_img_states_t state;
  trial=esp_ota_get_state_partition(esp_ota_get_running_partition(),&state)==ESP_OK && state==ESP_OTA_IMG_PENDING_VERIFY;
  if(!nv.begin("tdj",false)){delay(1500);ESP.restart();}
  gate();
  // GPIO19 is dedicated to the weakly biased PCjr pot return, never a power ground.
  pinMode(POT_RETURN,OUTPUT);digitalWrite(POT_RETURN,LOW);
  known=nv.getBytesLength("config")==sizeof(cfg)&&nv.getBytes("config",&cfg,sizeof(cfg))==sizeof(cfg)&&cfg.valid();
  analogReadResolution(12);
  if(!known){
    cfg=defaults(false);
    for(int i=0;i<3&&!known;i++)detect();
  }
  if(!bias(cfg.pcjr)){delay(1000);ESP.restart();}
  portal=nv.getBool("portal",false) && esp_reset_reason()==ESP_RST_SW && !trial;
  if(nv.isKey("portal") && !nv.remove("portal"))portal=false;
  // Recovery works even with axes disconnected or miscalibrated.
  if(!portal && !trial && keys()==3 && esp_reset_reason()!=ESP_RST_DEEPSLEEP){
    uint32_t down=millis();
    while(keys()==3 && millis()-down<5000){led((millis()/200)%2);delay(10);}
    portal=keys()==3;
  }
  if(portal){waitRelease();startPortal();return;}
  descriptor.setAutoReport(false);
  descriptor.setControllerType(CONTROLLER_TYPE_GAMEPAD);
  descriptor.setVid(0xe502);descriptor.setPid(0xabcd);descriptor.setHatSwitchCount(4);
  pad.begin(&descriptor);
  fx=anchorX=cfg.x.mapRaw(sampleAxis(2),cfg.pcjr);
  fy=anchorY=cfg.y.mapRaw(sampleAxis(3),cfg.pcjr);
  lastActive=started=millis();
}
int smooth(int v,int old){return abs(v-old)>384?v:(old*2+v+1)/3;}
void tickJoystick(){
  if(portal){serviceLoop();return;}
  uint32_t now=millis();
  int b=debounced();
  if(!known && !combo.held && now-lastProbe>=500 && detect()){
    fx=anchorX=cfg.x.mapRaw(sampleAxis(2),cfg.pcjr);
    fy=anchorY=cfg.y.mapRaw(sampleAxis(3),cfg.pcjr);
    lastActive=now;
  }
  if(known){
    fx=smooth(cfg.x.mapRaw(sampleAxis(2),cfg.pcjr),fx);
    fy=smooth(cfg.y.mapRaw(sampleAxis(3),cfg.pcjr),fy);
  }else{anchorX=anchorY=fx=fy=16384;}
  if(trial && now-started>=8000)confirmImage();
  Action a=combo.poll(trial?0:b,fy,known,now);
  led(combo.held?(now/160)%2:!known && (now%2000<150));
  if(a==Service){
    if(nv.putBool("portal",true)){blink(2);ESP.restart();}else blink(6);
    return;
  }
  if(a==Pack){
    if(setLock(Shipping)){blink(3);sleepNow();}else blink(6);
  }
  if(b||moved(fx,anchorX)||moved(fy,anchorY)){
    lastActive=now;anchorX=fx;anchorY=fy;
  }
  if(timedOut(now,lastActive)&&!keys())sleepNow();
  static bool wasConnected=false;
  bool connected=pad.isConnected();
  if(connected){
    if(!wasConnected || now-lastBattery>=60000){
      pad.setBatteryLevel(battery());lastBattery=now;
    }
    pad.setX(centered(fx,cfg.dead));pad.setY(centered(fy,cfg.dead));
    pad.setZ(0);pad.setRX(0);
    for(int i=0;i<2;i++){if(b&(1<<i))pad.press(i+1);else pad.release(i+1);}
    pad.sendReport();
  }
  wasConnected=connected;
  if(Serial.available()){
    int cmd=Serial.read();
    if(cmd=='?')printKey();
    if(cmd=='i')Serial.printf("%s X=%d Y=%d keys=%d battery=%d%%\n",known?(cfg.pcjr?"PCjr":"Tandy"):"Pending",fx,fy,b,battery());
    if(cmd=='s'&&!trial&&nv.putBool("portal",true))ESP.restart();
  }
  delay((keys()||combo.held)?10:period(now,lastActive));
}
