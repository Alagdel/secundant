#pragma once
#include "Config.h"
#include "GameLogic.h"
#include "Network.h"

bool btnLastReading = HIGH;
bool btnStableState = HIGH;
unsigned long btnDebounceTime = 0;
unsigned long btnPressStartTime = 0;
bool longActionTriggered = false;

void initButton() {
  pinMode(PIN_BTN, INPUT_PULLUP);
}

void handleShortPress() {
  if (gameState == STATE_REGISTRATION) {
    if (myId == 0) broadcastCommand(CMD_REG_REQUEST);
    else if (myId == 1) broadcastCommand(CMD_START_GAME);
  } 
  else if (gameState == STATE_PLAYING && currentPlayerId == myId) {
    broadcastCommand(CMD_NEXT_TURN);
  }
}

void updateButton() {
  bool reading = digitalRead(PIN_BTN);
  unsigned long now = millis();

  if (reading != btnLastReading) {
    btnDebounceTime = now;
  }

  if ((now - btnDebounceTime) > DEBOUNCE_MS) {
    // Нажатие
    if (reading == LOW && btnStableState == HIGH) {
      btnStableState = LOW;
      btnPressStartTime = now;
      longActionTriggered = false;
    }
    // Отпускание
    else if (reading == HIGH && btnStableState == LOW) {
      btnStableState = HIGH;
      unsigned long holdDuration = now - btnPressStartTime;

      if (!longActionTriggered) {
        if (holdDuration <= SHORT_CLICK_MAX) {
          handleShortPress();
        } else {
          updateScreen(); // Отмена удержания — возвращаем нормальную индикацию
        }
      }
    }
  }

  // Удержание
  if (btnStableState == LOW && !longActionTriggered) {
    unsigned long holdDuration = now - btnPressStartTime;

    if (gameState == STATE_PLAYING && currentPlayerId == myId) {
      if (holdDuration >= PAS_HOLD_TIME) {
        longActionTriggered = true;
        broadcastCommand(CMD_PAS);
      } 
      else if (holdDuration > SHORT_CLICK_MAX) {
        showPasWarning(now);
      }
    } 
    else if (gameState == STATE_ROUND_OVER && myId == 1) {
      if (holdDuration >= NEW_ROUND_HOLD) {
        longActionTriggered = true;
        broadcastCommand(CMD_NEW_ROUND);
      }
    }
  }

  btnLastReading = reading;
}

