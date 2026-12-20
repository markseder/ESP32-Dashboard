// NM-EPD-420 v1.0 without LoRa. Sensor diagnostics only.
#include <Arduino.h>
#include <Wire.h>
#include <DHT.h>
#include <WiFi.h>
#include <WebServer.h>
#include <cmath>

constexpr int SDA_PIN=39, SCL_PIN=38, TEMP_EN=40, VEXT_EN=47, DATA_PIN=14, KEY=45;
constexpr uint8_t ADDR=0x38;
DHT dht(DATA_PIN,DHT22);
WebServer web(80);
bool online=false, bus=false;
uint32_t nextSample=0, lastKey=0;
char line[250]="Ожидание первого измерения";
struct Reading {
  uint32_t good=0, bad=0;
  char text[96]{};
  void save(const char *err,float t,float h,float maxT) {
    if (!err && (!std::isfinite(t)||!std::isfinite(h)||t < -40||t>maxT||h<0||h>100)) err="RANGE";
    if (err) {
      ++bad;
      snprintf(text,sizeof text,"ERR %s | ok=%lu err=%lu",err,(unsigned long)good,(unsigned long)bad);
    } else {
      ++good;
      snprintf(text,sizeof text,"%+.1f C   %.1f %% | ok=%lu err=%lu",t,h,(unsigned long)good,(unsigned long)bad);
    }
  }
} inRoom, outside;

bool command(uint8_t cmd,uint8_t param){
  Wire.beginTransmission(ADDR);
  Wire.write(cmd); Wire.write(param); Wire.write((uint8_t)0);
  return Wire.endTransmission()==0;
}
const char *readAHT(float &t,float &h){
  if(!bus) return "I2C_INIT";
  if(!command(0xAC,0x33)) return "NO_ACK";
  delay(85);
  for(int k=0;k<6;k++){
    uint8_t b[7];
    if(Wire.requestFrom(ADDR,(size_t)7)!=7) return "I2C_READ";
    for(auto &v:b) v=Wire.read();
    if(b[0]&0x80){delay(10);continue;}
    if(!(b[0]&8)){command(0xBE,8);return "CAL";}
    uint8_t crc=0xff;
    for(int i=0;i<6;i++){
      crc^=b[i];
      for(int j=0;j<8;j++) crc=(crc&128)?(crc<<1)^0x31:crc<<1;
    }
    if(crc!=b[6]) return "CRC";
    h=((b[1]<<12)|(b[2]<<4)|(b[3]>>4))*100.f/1048576;
    t=(((b[3]&15)<<16)|(b[4]<<8)|b[5])*200.f/1048576-50;
    return nullptr;
  }
  return "BUSY";
}
void sample(){
  float t=NAN,h=NAN;
  auto error=readAHT(t,h);
  inRoom.save(error,t,h,85);
  h=dht.readHumidity();
  t=dht.readTemperature();
  outside.save((std::isnan(t)||std::isnan(h))?"DATA":nullptr,t,h,80);
  snprintf(line,sizeof line,"%lus | AHT20: %s | DHT22: %s",(unsigned long)(millis()/1000),inRoom.text,outside.text);
  Serial.println(line);
}
void startAP(){
  if(!WiFi.softAP("NM420-Test","Weather420")){
    Serial.println("AP failed"); return;
  }
  web.on("/",[](){
    web.sendHeader("Cache-Control","no-store");
    String html=F("<!doctype html><html lang=ru><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'><meta http-equiv=refresh content=4><title>NM420</title><style>body{background:#102133;color:#eaf6ff;font:17px system-ui;margin:7% auto;padding:0 16px;max-width:580px}section{padding:18px;margin:14px 0;background:#1e3549;border-radius:14px}b{display:block;color:#80e5d5;font-size:21px;margin:10px 0}small{color:#a4bed2}</style><small>NM-EPD-420 / TEST 1.0</small><h2>Проверка датчиков</h2><section>В комнате · AHT20<b>");
    html+=inRoom.text;
    html+=F("</b></section><section>Внешний · DHT22<b>");
    html+=outside.text;
    html+=F("</b></section><small>С запуска ");
    html+=String(millis()/1000);
    html+=F(" с · ok — успешно · err — ошибки</small></html>");
    web.send(200,"text/html; charset=utf-8",html);
  });
  web.begin();online=true;Serial.println("NM420-Test http://192.168.4.1");
}
void setup(){
  Serial.begin(115200);
  pinMode(KEY,INPUT);
  pinMode(DATA_PIN,INPUT);
  for(int p:{TEMP_EN,VEXT_EN}){pinMode(p,OUTPUT);digitalWrite(p,HIGH);}
  delay(300);
  bus=Wire.begin(SDA_PIN,SCL_PIN,100000);
  if(bus) Wire.setTimeOut(50);
  dht.begin();
  nextSample=millis()+2200;
}
void loop(){
  uint32_t now=millis();
  if((int32_t)(now-nextSample)>=0){sample();nextSample=millis()+3000;}
  if(digitalRead(KEY)==HIGH) lastKey=now;
  else if(!online && now-lastKey>=700){startAP();lastKey=millis();}
  if(online) web.handleClient();
  delay(5);
}
