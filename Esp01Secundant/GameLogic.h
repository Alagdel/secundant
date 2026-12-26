#pragma once
#include "Config.h"
#include "Leds.h"

uint8_t myGroupId = 1;
uint8_t myMac[6];
uint8_t myId = 0;
GameState gameState = STATE_REGISTRATION;
uint8_t currentPlayerId = 1;

PeerInfo players[MAX_PLAYERS];
uint8_t registeredCount = 0;
uint32_t myMsgCounter = 0;

bool isSameMac(const uint8_t* mac1, const uint8_t* mac2) {
  return memcmp(mac1, mac2, 6) == 0;
}

int findPlayerIndex(const uint8_t* mac) {
  for (int i = 0; i < registeredCount; i++) {
    if (isSameMac(players[i].mac, mac)) return i;
  }
  return -1;
}

void updateScreen() {
  bool amIActive = (myId > 0) ? players[myId - 1].isActive : false;
  renderGameLeds(gameState, myId, currentPlayerId, amIActive, myGroupId);
}

void moveToNextPlayer() {
  if (registeredCount == 0) return;
  uint8_t next = currentPlayerId;

  for (uint8_t i = 0; i < registeredCount; i++) {
    next = (next % registeredCount) + 1;
    if (players[next - 1].isActive) {
      currentPlayerId = next;
      return;
    }
  }
  gameState = STATE_ROUND_OVER;
}

void processIncomingPacket(const uint8_t* senderMac, const MeshPacket& packet) {
  if (packet.group_id != myGroupId) return;

  int pIdx = findPlayerIndex(senderMac);

  // Защита от дубликатов
  if (pIdx != -1) {
    if (packet.msg_id <= players[pIdx].lastMsgId) return;
    players[pIdx].lastMsgId = packet.msg_id;
  }

  // Фаза регистрации
  if (gameState == STATE_REGISTRATION) {
    if (packet.command == CMD_REG_REQUEST) {
      if (pIdx == -1 && registeredCount < MAX_PLAYERS) {
        memcpy(players[registeredCount].mac, senderMac, 6);
        players[registeredCount].lastMsgId = packet.msg_id;
        players[registeredCount].isActive = true;
        registeredCount++;
        if (isSameMac(senderMac, myMac)) myId = registeredCount;
      }
    } 
    else if (packet.command == CMD_START_GAME && pIdx == 0 && registeredCount > 0) {
      gameState = STATE_PLAYING;
      currentPlayerId = 1;
      for (uint8_t i = 0; i < registeredCount; i++) players[i].isActive = true;
      
      // Все устройства группы дружно моргают цветом группы при старте партии
      blinkAllLeds(getGroupColor(myGroupId), 2, 120);
    }
  }
  // Фаза игры
  else if (gameState == STATE_PLAYING && pIdx != -1) {
    uint8_t senderId = pIdx + 1;
    if (senderId == currentPlayerId) {
      if (packet.command == CMD_NEXT_TURN) {
        moveToNextPlayer();
      } 
      else if (packet.command == CMD_PAS) {
        players[pIdx].isActive = false;
        moveToNextPlayer();
      }
    }
  }
  // Новый раунд (запускает Лидер ID 1)
  else if (gameState == STATE_ROUND_OVER && pIdx == 0) {
    if (packet.command == CMD_NEW_ROUND) {
      gameState = STATE_PLAYING;
      currentPlayerId = 1;
      for (uint8_t i = 0; i < registeredCount; i++) players[i].isActive = true;
      
      // Вспышка цветом группы при начале нового круга
      blinkAllLeds(getGroupColor(myGroupId), 2, 120);
    }
  }

  updateScreen();
}

