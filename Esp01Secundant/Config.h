#pragma once
#include <Arduino.h>

// === ПИНЫ ESP-01 ===
#define PIN_LED      2  // GPIO2 -> DIN цепочки WS2812B
#define PIN_BTN      3  // GPIO3 (RX) -> Единственная кнопка (на GND)

// === НАСТРОЙКИ УСТРОЙСТВА ===
#define NUM_LEDS     3  // LED 0: Статус хода | LED 1..2: Цвет группы
#define LED_BRIGHT   20 // Яркость (0..255)
#define MAX_PLAYERS  12 // Максимум игроков в одной группе
#define MAX_GROUPS   4  // Количество групп (столов)

// === ТАЙМИНГИ КНОПКИ (мс) ===
const unsigned long DEBOUNCE_MS      = 35;
const unsigned long SHORT_CLICK_MAX  = 350;  // До 0.35с -> короткий клик ("Ход")
const unsigned long PAS_HOLD_TIME    = 900;  // 0.9с удержания -> "Пас"
const unsigned long NEW_ROUND_HOLD   = 1500; // 1.5с удержания Лидером -> Новый раунд

// === ПРОТОКОЛ СВЯЗИ ===
enum CommandType : uint8_t {
  CMD_REG_REQUEST = 1,
  CMD_START_GAME  = 2,
  CMD_NEXT_TURN   = 3,
  CMD_PAS         = 4,
  CMD_NEW_ROUND   = 5
};

struct __attribute__((packed)) MeshPacket {
  uint8_t group_id;
  uint8_t command;
  uint32_t msg_id;
};

// === СОСТОЯНИЯ ИГРЫ ===
enum GameState {
  STATE_REGISTRATION,
  STATE_PLAYING,
  STATE_ROUND_OVER
};

struct PeerInfo {
  uint8_t mac[6];
  uint32_t lastMsgId;
  bool isActive;
};

