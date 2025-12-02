// COMP-10184 - Mohawk College
// MQTT Lab
//
// @author Fiona Wilson
// @id 000877910
//
// Statement of Authorship:
// I, Fiona Wilson 000877910 certify this material is my original work. 
// I have not shared this file. No other person's work has been used without due acknowledgement

#include <Arduino.h>
#include <WiFi.h>
#include "secrets.h"
#include <esp_sleep.h>

// ***************************************************************************
// GPIO definitions
#define PIN_BTN1 GPIO_NUM_35
// EXT1 Use a combination of the permissible GPIO pins specified as a bitmask.
// e.g. Pin 35 (Btn 1) = 2^35
#define PIN_BTN_MASK (0x800000000)

RTC_DATA_ATTR long lastUpdateTime = 0;

// ***************************************************************************
// print reason why CPU came out of sleep state
void print_wakeup_reason(){
  esp_sleep_wakeup_cause_t wakeup_reason;
  wakeup_reason = esp_sleep_get_wakeup_cause();
  switch(wakeup_reason)
  {
    case ESP_SLEEP_WAKEUP_EXT0: 
      Serial.println("Wakeup caused by external signal using RTC_IO"); 
      break;
    case ESP_SLEEP_WAKEUP_EXT1: 
      Serial.println("Wakeup caused by external signal using RTC_CNTL"); 
      break;
    case ESP_SLEEP_WAKEUP_TIMER: 
      Serial.println("Wakeup caused by timer");
      break;
    case ESP_SLEEP_WAKEUP_TOUCHPAD: 
      Serial.println("Wakeup caused by touchpad");
      break;
    case ESP_SLEEP_WAKEUP_ULP: 
      Serial.println("Wakeup caused by ULP program");
      break;
    default: 
      Serial.printf("Wakeup was not caused by deep sleep: %d\n",wakeup_reason); 
      break;
  }
}



void setup() {
  // init serial monitor
  Serial.begin(115200);

  print_wakeup_reason();

  esp_sleep_enable_ext0_wakeup(PIN_BTN1, 1);

  // enter deep sleep state. When CPU wakes up, control starts over at setup()
  Serial.println("Entering deep sleep in 2 seconds...");
  delay(2000);
  Serial.println("Zzz...");
  // make sure all data written to serial monitor
  Serial.flush();
  // enter deep sleep state
  esp_deep_sleep_start();

}

void loop() {
  // put your main code here, to run repeatedly:
}