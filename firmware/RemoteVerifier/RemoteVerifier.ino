#define DECODE_DISTANCE_WIDTH
#define RAW_BUFFER_LENGTH 400
#define VERIFIER_ROLE
#include <IRremote.hpp>
#include "verification_link.h"

constexpr uint8_t RX_PIN=16;
Packet active={};
bool armed=false;
uint32_t armedAt=0;
void finish(uint8_t type,uint32_t actual) {
  Packet reply=active;
  reply.type=type; reply.actual=actual;
  armed=false;
  Serial.printf("RESULT=%s expected=0x%06lX received=0x%06lX\n",
    type==MATCH?"MATCH":type==MISMATCH?"MISMATCH":"NO_IR",
    (unsigned long)reply.expected,(unsigned long)actual);
  if(!sendPacket(reply)) Serial.println("Result send rejected");
}
void setup() {
  Serial.begin(115200);
  delay(1000);
  if (!startVerificationLink()) { Serial.println("ESP-NOW setup failed"); while(true) delay(1000); }
  IrReceiver.begin(RX_PIN,DISABLE_LED_FEEDBACK);
  Serial.println("IR VERIFIER READY");
}
void loop() {
  Packet p;
  if (!armed && xQueueReceive(inbox,&p,0)==pdTRUE && p.type==EXPECT) {
    active=p; armed=true; armedAt=millis();
    IrReceiver.resume(); // clear any stale buffered signal before READY
    p.type=READY;
    if(!sendPacket(p)) { armed=false; Serial.println("READY send rejected"); }
  }
  if (IrReceiver.decode()) {
    if (armed) {
      auto &d=IrReceiver.decodedIRData;
      bool valid=d.protocol==PULSE_DISTANCE && d.numberOfBits==24 &&
        !(d.flags & (IRDATA_FLAGS_IS_MSB_FIRST | IRDATA_FLAGS_WAS_OVERFLOW));
      uint32_t actual=valid ? uint32_t(d.decodedRawData) : 0;
      IrReceiver.printIRResultShort(&Serial);
      IrReceiver.resume();
      finish(valid && actual==active.expected?MATCH:MISMATCH,actual);
    } else IrReceiver.resume();
  }
  if(armed && millis()-armedAt>=1800) { IrReceiver.resume(); finish(NO_IR,0); }
  delay(2);
}
