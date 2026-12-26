#pragma once
#include <ESP8266WiFi.h>
#include <espnow.h>
#include "Config.h"
#include "GameLogic.h"

uint8_t broadcastAddress[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

void onEspNowRecv(uint8_t *senderMac, uint8_t *incomingData, uint8_t len) {
  if (len != sizeof(MeshPacket)) return;
  MeshPacket packet;
  memcpy(&packet, incomingData, sizeof(MeshPacket));
  processIncomingPacket(senderMac, packet);
}

void initNetwork() {
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  WiFi.macAddress(myMac);

  if (esp_now_init() != 0) {
    while (true) blinkAllLeds(strip.Color(255, 0, 0), 1, 200);
  }

  esp_now_set_self_role(ESP_NOW_ROLE_COMBO);
  esp_now_register_recv_cb(onEspNowRecv);
  esp_now_add_peer(broadcastAddress, ESP_NOW_ROLE_COMBO, 1, NULL, 0);
}

void broadcastCommand(uint8_t cmd) {
  myMsgCounter++;
  MeshPacket packet = {myGroupId, cmd, myMsgCounter};

  // Локальная обработка (т.к. ESP-NOW не ловит собственный broadcast)
  processIncomingPacket(myMac, packet);

  // 4 дубля в эфир для надёжности
  for (int i = 0; i < 4; i++) {
    esp_now_send(broadcastAddress, (uint8_t*)&packet, sizeof(packet));
    delay(8);
  }
}

