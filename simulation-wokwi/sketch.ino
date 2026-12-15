// CAN Smart Cooling — Wokwi functional bench (CAN transport emulated)
// Two logical nodes, one Arduino Uno. BMP180 replaces LM75 on this bench.
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_BMP085.h>
#include <math.h>

constexpr uint8_t GREEN=5, YELLOW=6, RED=7, FAN=9;
constexpr uint8_t LOSS_SWITCH=2, SENSOR_SWITCH=3;
constexpr uint16_t CAN_ID=0x100;
constexpr uint32_t PERIOD=1000, TIMEOUT=3000;
struct Frame { uint16_t id; uint8_t dlc; uint8_t data[3]; };
enum State { WAITING, NORMAL, COOLING, OVERHEAT, SENSOR_FAULT, CAN_TIMEOUT };
Adafruit_BMP085 bmp;
bool sensorReady=false, fanOn=true, gotValid=false;
uint32_t lastTx=0, lastValid=0, startedAt=0;
State state=WAITING;

const char* label(State s) {
  switch(s) {
    case NORMAL: return "NORMAL";
    case COOLING: return "COOLING";
    case OVERHEAT: return "OVERHEAT";
    case SENSOR_FAULT: return "SENSOR_FAULT";
    case CAN_TIMEOUT: return "CAN_TIMEOUT";
    default: return "WAITING";
  }
}
void apply(State next, bool command) {
  bool changed=(next!=state || command!=fanOn);
  state=next; fanOn=command;
  digitalWrite(FAN,fanOn);
  digitalWrite(GREEN,state==NORMAL);
  digitalWrite(YELLOW,state==COOLING);
  digitalWrite(RED,state!=NORMAL && state!=COOLING);
  if(changed) {
    Serial.print(F("EVENT ")); Serial.print(label(state));
    Serial.print(F(" FAN=")); Serial.println(fanOn?"ON":"OFF");
  }
}
Frame encode(float temperature, bool valid) {
  int16_t q=valid ? (int16_t)lroundf(temperature*10.0f) : 0;
  uint16_t bits=(uint16_t)q;
  Frame f={CAN_ID,3,{(uint8_t)(bits&0xff),(uint8_t)(bits>>8),(uint8_t)(valid?1:0)}};
  return f;
}
void printFrame(const Frame& f) {
  // Same JSON contract as Enterprise dashboard, prefixed in this bench
  // so simulated data cannot be mistaken for real hardware telemetry.
  Serial.print(F("SIM {\"id\":\"0x100\",\"dlc\":3,\"data\":["));
  for(uint8_t i=0;i<3;i++){if(i)Serial.print(',');Serial.print(f.data[i]);}
  Serial.print(F("],\"fan\":"));Serial.print(fanOn?"true":"false");
  Serial.println(F("}"));
}
void receive(const Frame& f, uint32_t now) {
  if(f.id!=CAN_ID || f.dlc!=3 || f.data[2]>1) return;
  if(f.data[2]==0) {
    apply(SENSOR_FAULT,true);
  } else {
    uint16_t raw=(uint16_t)f.data[0] | ((uint16_t)f.data[1]<<8);
    int16_t q=(int16_t)raw;
    gotValid=true; lastValid=now;
    if(q>=400) apply(OVERHEAT,true);
    else if(q>=300) apply(COOLING,true);
    else if(q<=280) apply(NORMAL,false);
    else apply(fanOn?COOLING:NORMAL,fanOn);
    Serial.print(F("TEMP="));Serial.print(q/10.0f,1);
    Serial.print(F(" C STATE="));Serial.print(label(state));
    Serial.print(F(" FAN="));Serial.println(fanOn?"ON":"OFF");
  }
  printFrame(f);
}
void setup() {
  Serial.begin(9600);
  pinMode(LOSS_SWITCH,INPUT_PULLUP);
  pinMode(SENSOR_SWITCH,INPUT_PULLUP);
  pinMode(GREEN,OUTPUT);pinMode(YELLOW,OUTPUT);pinMode(RED,OUTPUT);pinMode(FAN,OUTPUT);
  Wire.begin();
  apply(WAITING,true);
  sensorReady=bmp.begin();
  startedAt=millis(); lastTx=startedAt-PERIOD;
  Serial.println(F("CAN SMART COOLING | WOKWI | CAN EMULATED"));
  Serial.println(F("Left switches = normal; right = fault. Blue LED = fan command."));
}
void loop() {
  uint32_t now=millis();
  if((uint32_t)(now-lastTx)>=PERIOD) {
    lastTx=now;
    // Loss switch interrupts the virtual channel; watchdog runs independently.
    if(digitalRead(LOSS_SWITCH)==LOW) {
      bool valid=sensorReady && digitalRead(SENSOR_SWITCH)==LOW;
      float t=valid?bmp.readTemperature():0.0f;
      valid=valid && isfinite(t) && t>=-40.0f && t<=85.0f;
      Frame f=encode(t,valid);
      receive(f,millis());
    }
  }
  now=millis();
  if(gotValid && (uint32_t)(now-lastValid)>TIMEOUT && state!=SENSOR_FAULT)
    apply(CAN_TIMEOUT,true);
  // When an invalid sensor is followed by silence, distinguish communication timeout.
  // A sensor fault remains visible until a valid measurement arrives, or link is cut.
  if(digitalRead(LOSS_SWITCH)==HIGH && 
     (!gotValid || (uint32_t)(now-lastValid)>TIMEOUT)) {
    if(gotValid || (uint32_t)(now-startedAt)>TIMEOUT) apply(CAN_TIMEOUT,true);
  }
  delay(10);
}
