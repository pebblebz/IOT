Statement of Authorship:
I, Fiona Wilson 000877910 certify this material is my original work. I have not shared this file. No other person's work has been used without due acknowledgement

#include <Arduino.h>
#include "Freenove_WS2812_Lib_for_ESP32.h"

// pin to use for analog input
#define PIN_ANALOG 36
// number of LED's in strip
#define RGB_COUNT 1
// GPIO pin connected to W2812 LED Controller.
#define PIN_RGB_LED 16
// channel number
#define CHANNEL 0

// WS2812 object
Freenove_ESP32_WS2812 rgb_led = Freenove_ESP32_WS2812(RGB_COUNT, PIN_RGB_LED, CHANNEL,
TYPE_GRB);

void setup() {
  // configure the USB serial monitor
  Serial.begin(115200);
  // init RGB LED
  rgb_led.begin();
  // set initial brightness. Use 0-255 here.
  rgb_led.setBrightness(20);

}
void loop() {
  int iVal;

  
  // trigger A/D converter to digitize signal
  iVal = analogRead(PIN_ANALOG);

  float temp =  map(iVal, 0, 4095, 0, 50);
  int red;
  int green;
  int blue;

  if (temp < 25){
    red = 0;
    green = map(temp, 0, 25, 0, 255);
    blue = map(temp, 0, 25, 255, 0);
  }else if(temp == 25){
    red = 0;
    green = 255;
    blue = 0;
  }
  else {
    red = map(temp, 25, 50, 0, 255);
    green = map(temp, 25, 50, 255, 0);
    blue = 0;
  }

  Serial.println("Red: " + String(red) + " Blue: " + String(blue) + " Green: " + String(green));

  rgb_led.setLedColorData(0, red, green, blue);
  rgb_led.show();
  delay(5);
}
