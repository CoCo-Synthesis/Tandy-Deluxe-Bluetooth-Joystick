#pragma once
#include "Portal.h"
WebServer web(80);
String token;
uint32_t opened;
bool reboot=false;
String randomKey(){
  char s[25];
  snprintf(s,sizeof(s),"%08lx%08lx%08lx",(unsigned long)esp_random(),(unsigned long)esp_random(),(unsigned long)esp_random());
  return String(s);
}
String getKey(){
  String s=nv.getString("key","");
  if(s.length()==24)return s;
  s=randomKey();
  if(nv.putString("key",s)!=24)return "";
  return s;
}
void printKey(){Serial.printf("TDJ %s   Setup key: %s\n",VERSION,getKey().c_str());}
void reply(int code,const char* msg){web.send(code,"text/plain",msg);}
void calibrate(){
  Config next=cfg;
  int *fields[]={&next.x.low,&next.x.mid,&next.x.high,&next.y.low,&next.y.mid,&next.y.high};
  for(int i=0;i<7;i++){
    String s=web.arg(String(i));
    if(s.isEmpty()||s.length()>4||strspn(s.c_str(),"0123456789")!=s.length())return reply(400,"Missing or invalid calibration");
    if(i==6){if(s.toInt()>10)return reply(400,"Dead zone must be 0 to 10 percent");next.dead=s.toInt();}
    else *fields[i]=s.toInt();
  }
  if(!next.valid())return reply(400,"Check wiring and repeat. Both axes need distinct endpoints and center.");
  if(nv.putBytes("config",&next,sizeof(next))!=sizeof(next))return reply(500,"Save failed");
  cfg=next;reply(200,"Saved. Returning to Bluetooth.");reboot=true;
}
esp_ota_handle_t handle=0;
const esp_partition_t *target=nullptr;
size_t written=0,matched=0;
bool active=false,complete=false,familyOK=false;
uint32_t lastWrite;
void cancelUpload(){
  if(active)esp_ota_abort(handle);
  active=complete=false;
}
void receive(){
  HTTPUpload &u=web.upload();
  lastWrite=millis();
  if(u.status==UPLOAD_FILE_START){
    cancelUpload();written=matched=0;familyOK=false;
    target=esp_ota_get_next_update_partition(nullptr);
    if(u.filename.endsWith(".merged.bin") || u.filename.endsWith(".bootloader.bin") || u.name!="image" || !target || target==esp_ota_get_running_partition() || !u.filename.endsWith(".bin"))return;
    active=esp_ota_begin(target,OTA_WITH_SEQUENTIAL_WRITES,&handle)==ESP_OK;
  }else if(u.status==UPLOAD_FILE_WRITE && active){
    if(written+u.currentSize>target->size || (!written && u.currentSize && u.buf[0]!=0xe9))return cancelUpload();
    for(size_t i=0;i<u.currentSize && !familyOK;i++){
      if(u.buf[i]==FAMILY[matched])matched++;
      else matched=(u.buf[i]==FAMILY[0]);
      familyOK=matched==sizeof(FAMILY)-1;
    }
    if(esp_ota_write(handle,u.buf,u.currentSize)!=ESP_OK)return cancelUpload();
    written+=u.currentSize;
  }else if(u.status==UPLOAD_FILE_END && active){
    complete=written==u.totalSize && written>0 && familyOK;
    if(!complete)cancelUpload();
  }else if(u.status==UPLOAD_FILE_ABORTED)cancelUpload();
}
void install(){
  if(!active||!complete){cancelUpload();return reply(400,"Invalid or incomplete TDJ application. Original firmware retained.");}
  active=complete=false;
  esp_app_desc_t appDesc{};
  if(esp_ota_end(handle)!=ESP_OK || esp_ota_get_partition_description(target,&appDesc)!=ESP_OK ||
     esp_ota_set_boot_partition(target)!=ESP_OK)
    return reply(400,"Image validation failed. Original firmware retained.");
  reply(200,"Update accepted. Rebooting into Bluetooth mode.");reboot=true;
}
void startPortal(){
  String pass=getKey();
  // The Arduino MAC value stores the vendor prefix in the low three bytes.
  char ssid[32]; snprintf(ssid,sizeof(ssid),"CoCo-Joystick-%06lX",(unsigned long)((ESP.getEfuseMac()>>24)&0xffffff));
  if(pass.isEmpty()||!WiFi.softAP(ssid,pass.c_str(),1,0,1)){delay(500);ESP.restart();}
  token="/"+randomKey()+"/";
  web.on("/",HTTP_GET,[](){
    String page=PAGE;page.replace("@PROFILE@",known?(cfg.pcjr?"PCjr":"Tandy"):"Unknown. Select wiring below or retry with the stick centered.");page.replace("@PATH@",token);page.replace("@VERSION@",VERSION);
    page.replace("@MODE@",String(cfg.pcjr));page.replace("@DEAD@",String(cfg.dead));
    web.sendHeader("Cache-Control","no-store");web.sendHeader("X-Frame-Options","DENY");
    web.send(200,"text/html",page);
  });
  web.on(token+"raw",HTTP_GET,[](){
    char buf[90];int x=sampleAxis(2),y=sampleAxis(3);
    snprintf(buf,sizeof(buf),"[%d,%d,%d,%d,%d,%d]",x,y,cfg.x.mapRaw(x,cfg.pcjr),cfg.y.mapRaw(y,cfg.pcjr),keys(),battery());
    web.sendHeader("Cache-Control","no-store");web.send(200,"application/json",buf);
  });
  web.on(token+"mode",HTTP_POST,[](){
    String mode=web.arg("jr");
    if(mode!="0"&&mode!="1")return reply(400,"Bad profile");
    if(!bias(mode=="1"))return reply(500,"Could not set axis bias");
    cfg=defaults(mode=="1");reply(200,"Preview only. Calibrate and save to keep this profile.");
  });
  web.on(token+"detect",HTTP_POST,[](){
    if(active)return reply(409,"Update in progress");
    if(nv.isKey("config")&&!nv.remove("config"))return reply(500,"Cannot clear profile");
    reply(200,"Calibration cleared. Restarting with automatic detection.");reboot=true;
  });
  web.on(token+"save",HTTP_POST,calibrate);
  web.on(token+"exit",HTTP_POST,[](){reply(200,"Restarting");reboot=true;});
  web.on(token+"flash",HTTP_POST,install,receive);
  web.begin();opened=millis();
}
void serviceLoop(){
  if(Serial.available()&& Serial.read()=='?')printKey();
  web.handleClient();
  if(active && millis()-lastWrite>30000)cancelUpload();
  if(reboot||(!active && millis()-opened>=600000)){
    delay(400);web.stop();WiFi.softAPdisconnect(true);ESP.restart();
  }
  led((millis()/500)%2);delay(2);
}
