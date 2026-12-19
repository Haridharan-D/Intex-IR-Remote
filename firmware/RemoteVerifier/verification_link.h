#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_random.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
// Local station MACs: replace these with both boards' actual addresses.
#ifdef VERIFIER_ROLE
static const uint8_t PEER[6]={0x00,0x00,0x00,0x00,0x00,0x00};
#else
static const uint8_t PEER[6]={0x00,0x00,0x00,0x00,0x00,0x00};
#endif
static constexpr uint8_t CHANNEL=1;
enum MessageType : uint8_t { EXPECT=1, READY=2, MATCH=3, MISMATCH=4, NO_IR=5 };
struct Packet {
  uint32_t id, expected, actual;
  uint8_t type, reserved[3];
};
static_assert(sizeof(Packet)==16,"Wire packet must be 16 bytes");
static QueueHandle_t inbox;
static void onPacket(const esp_now_recv_info_t *info,const uint8_t *data,int len) {
  if (!info || len!=sizeof(Packet) || memcmp(info->src_addr,PEER,6)) return;
  Packet p; memcpy(&p,data,sizeof(p)); xQueueSend(inbox,&p,0);
}
static bool sendPacket(const Packet &p) {
  return esp_now_send(PEER,reinterpret_cast<const uint8_t*>(&p),sizeof(p))==ESP_OK;
}
static bool startVerificationLink() {
  const uint8_t unset[6]={};
  if (!memcmp(PEER,unset,6)) { Serial.println("Configure PEER MAC first"); return false; }
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false);
  WiFi.disconnect();
  delay(100);
  Serial.print("STA MAC: "); Serial.println(WiFi.macAddress());
  if (esp_wifi_set_channel(CHANNEL,WIFI_SECOND_CHAN_NONE)!=ESP_OK) return false;
  inbox=xQueueCreate(8,sizeof(Packet));
  if (!inbox || esp_now_init()!=ESP_OK) return false;
  esp_now_peer_info_t peer={};
  memcpy(peer.peer_addr,PEER,6);
  peer.channel=CHANNEL; peer.ifidx=WIFI_IF_STA; peer.encrypt=false;
  return esp_now_add_peer(&peer)==ESP_OK && esp_now_register_recv_cb(onPacket)==ESP_OK;
}
#ifndef VERIFIER_ROLE
static bool waitPacket(uint32_t id,uint32_t code,bool ready,Packet &out,uint32_t timeout) {
  uint32_t start=millis();
  while (millis()-start<timeout) {
    Packet p;
    if(xQueueReceive(inbox,&p,pdMS_TO_TICKS(20))!=pdTRUE || p.id!=id || p.expected!=code) continue;
    if((ready && p.type==READY)||(!ready && (p.type==MATCH||p.type==MISMATCH||p.type==NO_IR))) {
      out=p; return true;
    }
  }
  return false;
}
static bool armVerifier(uint32_t code,uint32_t &id) {
  static uint32_t seq=0;
  if(seq==0) seq=esp_random(); // avoid old reply IDs across resets
  id=++seq;
  Packet p={id,code,0,EXPECT,{0,0,0}}, reply;
  return sendPacket(p) && waitPacket(id,code,true,reply,1500);
}
static void reportVerification(uint32_t id,uint32_t code) {
  Packet reply;
  if (!waitPacket(id,code,false,reply,2500)) Serial.println("VERIFICATION TIMEOUT");
  else if(reply.type==MATCH) Serial.printf("MATCH: 0x%06lX\n",(unsigned long)reply.actual);
  else if(reply.type==MISMATCH) Serial.printf("MISMATCH: 0x%06lX\n",(unsigned long)reply.actual);
  else Serial.println("NO DECODABLE IR");
}
#endif
