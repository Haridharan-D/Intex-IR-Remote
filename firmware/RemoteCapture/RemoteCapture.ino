#define RAW_BUFFER_LENGTH 400
#define DECODE_DISTANCE_WIDTH
#include <IRremote.hpp>

constexpr uint8_t RX_PIN = 16;
const char* buttons[] = {
  "POWER","USB","TV","1","2","3","4","5","6","7","8","9",
  "SOURCE","0","YOUTUBE","VOL_UP","MUTE","CH_UP","VOL_DOWN","INFO","CH_DOWN",
  "APP","HOME","EYESAFE","SETTINGS","UP","LEFT","OK","RIGHT","BACK","DOWN",
  "EXIT","ZOOM_MINUS","ZOOM_PLUS","HISTORY","SLEEP","PRE_CH","FAV","LIST",
  "RED","GREEN","YELLOW","BLUE","MENU","P_EFFECT","S_EFFECT","PREVIOUS",
  "PLAY","PAUSE","NEXT","REWIND","STOP","FAST_FORWARD"
};
constexpr size_t total = sizeof(buttons)/sizeof(buttons[0]);
size_t current = 0;
unsigned frames = 0;
String input;
void prompt() {
  Serial.printf("\nBUTTON %u / %u: %s\n", unsigned(current+1), unsigned(total), buttons[current]);
  Serial.println("Press twice separately. N = next, R = recapture, G <button> = jump.");
}
void command(String s) {
  s.trim(); s.toUpperCase();
  if (s=="N") {
    if (current+1>=total) { Serial.println("ALL 53 BUTTONS COMPLETED"); return; }
    ++current; frames=0; prompt();
  } else if (s=="R") {
    frames=0; prompt();
  } else if (s.startsWith("G ")) {
    String name=s.substring(2); name.trim();
    for (size_t i=0;i<total;i++) {
      if (name==buttons[i]) { current=i; frames=0; prompt(); return; }
    }
    Serial.println("Unknown button");
  }
}
void setup() {
  Serial.begin(115200);
  delay(1000);
  IrReceiver.begin(RX_PIN, DISABLE_LED_FEEDBACK);
  Serial.println("INTEX REMOTE CAPTURE SYSTEM");
  prompt();
}
void loop() {
  while (Serial.available()) {
    char c=Serial.read();
    if (c=='\r'||c=='\n') { if (input.length()) command(input); input=""; }
    else if (input.length()<48) input+=c;
  }
  if (IrReceiver.decode()) {
    Serial.println("--------------------------------");
    Serial.printf("BUTTON: %s | FRAME: %u\n",buttons[current],++frames);
    IrReceiver.printIRResultShort(&Serial);
    if (IrReceiver.decodedIRData.flags & IRDATA_FLAGS_WAS_OVERFLOW)
      Serial.println("BUFFER OVERFLOW - RECAPTURE");
    else {
      IrReceiver.printIRSendUsage(&Serial);
      Serial.println("RAW TIMINGS:");
      IrReceiver.printIRResultRawFormatted(&Serial,true);
    }
    Serial.println("--------------------------------");
    IrReceiver.resume();
  }
}
