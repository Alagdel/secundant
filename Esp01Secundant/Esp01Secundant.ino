#include <EEPROM.h>
#include "Config.h"
#include "Leds.h"
#include "GameLogic.h"
#include "Network.h"
#include "Button.h"

void setupGroupAtBoot() {
  EEPROM.begin(16);
  myGroupId = EEPROM.read(0);
  if (myGroupId < 1 || myGroupId > MAX_GROUPS) myGroupId = 1;

  delay(50);
  // Если при включении зажата кнопка на GPIO3 — входим в выбор группы
  if (digitalRead(PIN_BTN) == LOW) {
    unsigned long lastStep = millis();
    setAllLeds(getGroupColor(myGroupId));

    while (digitalRead(PIN_BTN) == LOW) {
      if (millis() - lastStep >= 1500) {
        lastStep = millis();
        myGroupId = (myGroupId % MAX_GROUPS) + 1;
        setAllLeds(getGroupColor(myGroupId));
      }
      delay(10);
    }

    EEPROM.write(0, myGroupId);
    EEPROM.commit();
    blinkAllLeds(getGroupColor(myGroupId), 3, 150);
  } else {
    blinkAllLeds(getGroupColor(myGroupId), 2, 150);
  }
}

void setup() {
  initButton();
  initLeds();
  setupGroupAtBoot();
  initNetwork();
  updateScreen();
}

void loop() {
  updateButton();
}

