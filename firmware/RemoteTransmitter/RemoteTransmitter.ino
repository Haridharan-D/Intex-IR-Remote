// Set to 1 after the standalone IR replay test passes; upload RemoteVerifier first.
#define ENABLE_ESPNOW_VERIFICATION 0
#include <Arduino.h>
#include <IRremote.hpp>
#include "remote_codes.h"
#if ENABLE_ESPNOW_VERIFICATION
#include "verification_link.h"
#endif

constexpr uint8_t TX_PIN=4;
constexpr uint16_t REPEAT_PERIOD_MS=65;
// One additional frame was seen in the capture. Adjust after testing the TV.
constexpr uint8_t REPEATS=1;
String line;
bool overflow=false;

void listCommands() {
  for (const auto &entry : REMOTE_CODES) {
    Serial.printf("%-15s %s\n", entry.name, entry.enabled ? "READY_TO_TEST" : "RECAPTURE");
  }
}
void handleCommand(String command) {
  command.trim(); command.toUpperCase();
  if (!command.length()) return;
  if (command=="HELP" || command=="COMMANDS" || command=="?") { listCommands(); return; }
  if (command=="T") command="POWER";
  for (const auto &entry : REMOTE_CODES) {
    if (command!=entry.name) continue;
    if (!entry.enabled) {
      Serial.println("RECAPTURE REQUIRED - no IR sent");
      return;
    }
    Serial.printf("COMMAND=%s EXPECTED=0x%06lX\n",entry.name,(unsigned long)entry.value);
#if ENABLE_ESPNOW_VERIFICATION
    uint32_t id;
    if (!armVerifier(entry.value,id)) { Serial.println("ESP-NOW READY TIMEOUT - no IR sent"); return; }
    delay(30);
#endif
    IrSender.sendPulseDistanceWidth(entry.carrier,entry.headerMark,entry.headerSpace,
      entry.oneMark,entry.oneSpace,entry.zeroMark,entry.zeroSpace,entry.value,24,
      PROTOCOL_IS_LSB_FIRST,REPEAT_PERIOD_MS,REPEATS);
    Serial.println("IR FRAME(S) SENT");
#if ENABLE_ESPNOW_VERIFICATION
    reportVerification(id,entry.value);
#endif
    return;
  }
  Serial.println("Unknown command. Type HELP.");
}
void setup() {
  Serial.begin(115200);
  delay(1000);
  IrSender.begin(TX_PIN);
#if ENABLE_ESPNOW_VERIFICATION
  if (!startVerificationLink()) { Serial.println("ESP-NOW setup failed"); while(true) delay(1000); }
#endif
  Serial.println("INTEX IR TRANSMITTER READY");
  Serial.println("Enter a button name, T for POWER, HELP for command list.");
}
void loop() {
  while (Serial.available()) {
    char c=Serial.read();
    if (c=='\r'||c=='\n') {
      if (overflow) Serial.println("Command too long");
      else if(line.length()) handleCommand(line);
      line=""; overflow=false;
    } else if (line.length()<48 && !overflow) line+=c;
    else overflow=true;
  }
  delay(2);
}
