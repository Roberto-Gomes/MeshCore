#include <Arduino.h>
#include "target.h"

#ifdef HELTEC_V2_SLEEP_HOLD
// Deep sleep with the radio and OLED pins driven and held, so they don't float while the
// ESP32 sleeps: NSS and RESET high, TX LED low, OLED reset low. Vext (GPIO 21) is left alone:
// holding it high left the sensors on Vext without working I2C after each wake.
// GPIO 18 (NSS) and 16 (OLED reset) are not RTC pins, so the digital pad hold is used
// (gpio_hold_en + gpio_deep_sleep_hold_en) instead of rtc_gpio_hold_en().
// (With Vext also held high, the deep sleep current of a Heltec V2 sensor went from 2.5 mA to 0.83 mA;
// without Vext it has not been measured yet.)
void HeltecV2Board::enterDeepSleep(uint32_t secs) {
#ifdef DISPLAY_CLASS
  display.turnOff();
#endif
  radio_driver.powerOff();
  Serial.flush();
  delay(100);   // same as ESP32Board::enterDeepSleep()

  const struct { int pin; int level; } pins[] = {
    { P_LORA_NSS, HIGH }, { P_LORA_RESET, HIGH }, { P_LORA_TX_LED, LOW }, { PIN_OLED_RESET, LOW }
  };
  for (auto& p : pins) {
    digitalWrite(p.pin, p.level);   // level first, so the pin doesn't glitch when it becomes an output
    pinMode(p.pin, OUTPUT);
    digitalWrite(p.pin, p.level);
    gpio_hold_en((gpio_num_t)p.pin);
  }
  gpio_deep_sleep_hold_en();

  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  if (secs > 0) {
    esp_sleep_enable_timer_wakeup(secs * 1000000ULL);
  }
  esp_deep_sleep_start();
}
#endif
