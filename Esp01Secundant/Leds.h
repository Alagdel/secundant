#pragma once
#include <Adafruit_NeoPixel.h>
#include "Config.h"

Adafruit_NeoPixel strip(NUM_LEDS, PIN_LED, NEO_GRB + NEO_KHZ800);

uint32_t getGroupColor(uint8_t group) {
  switch (group) {
    case 1: return strip.Color(160, 32, 240); // Фиолетовый
    case 2: return strip.Color(0, 220, 255);  // Голубой (Cyan)
    case 3: return strip.Color(255, 110, 0);  // Оранжевый
    case 4: return strip.Color(255, 20, 147); // Розовый
    default: return strip.Color(255, 255, 255);
  }
}

void initLeds() {
  strip.begin();
  strip.setBrightness(LED_BRIGHT);
  strip.show();
}

void setAllLeds(uint32_t color) {
  for (int i = 0; i < NUM_LEDS; i++) {
    strip.setPixelColor(i, color);
  }
  strip.show();
}

void blinkAllLeds(uint32_t color, int times, int delayMs) {
  for (int i = 0; i < times; i++) {
    setAllLeds(color);
    delay(delayMs);
    setAllLeds(0);
    delay(delayMs);
  }
}

void showPasWarning(unsigned long now) {
  // Мигаем красным на основном светодиоде, предупреждая о переходе в статус "Пас"
  bool blinkState = ((now / 100) % 2) == 0;
  strip.setPixelColor(0, blinkState ? strip.Color(231, 76, 60) : 0);
  strip.show();
}

void renderGameLeds(GameState state, uint8_t myId, uint8_t currentPlayerId, bool isMyActive, uint8_t groupId) {
  uint32_t statusColor = 0;

  if (state == STATE_REGISTRATION) {
    if (myId == 0) {
      statusColor = 0;                         // Погашен (не зарегистрирован)
    } else if (myId == 1) {
      statusColor = strip.Color(255, 110, 0);  // Оранжевый (Лидер / первый в очереди)
    } else {
      statusColor = strip.Color(255, 220, 0);  // Жёлтый (Зарегистрирован в очереди)
    }
  } 
  else if (state == STATE_PLAYING) {
    if (myId == 0) {
      statusColor = 0;                         // Погашен (не участвует в партии)
    } else if (currentPlayerId == myId) {
      statusColor = strip.Color(0, 204, 0); // Зелёный (Мой ход)
    } else if (!isMyActive) {
      statusColor = strip.Color(231, 0, 0);  // Красный (Спасовал)
    } else {
      statusColor = strip.Color(0, 0, 219); // Синий (Ожидание хода)
    }
  } 
  else if (state == STATE_ROUND_OVER) {
    statusColor = strip.Color(255, 255, 255);  // Белый (Раунд завершён)
  }

  // LED 0 — статус хода
  strip.setPixelColor(0, statusColor);

  // LED 1..2 — постоянный цвет группы (стола)
  uint32_t groupColor = getGroupColor(groupId);
  for (int i = 1; i < NUM_LEDS; i++) {
    strip.setPixelColor(i, groupColor);
  }
  strip.show();
}

