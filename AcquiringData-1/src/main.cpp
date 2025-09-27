// Mohawk College - COMP-10184
//
// Basic GPIO Pin Configuration
//
#include <Arduino.h>
// these are numerical contants #define them this way instead
// of hard-coding these values into your program
#define PIN_LED 2
#define PIN_BUTTON 14

int led_setting = 0;
int light_intensity = 0;
boolean btn_on = false;
boolean inc = false;

void setup() {
  // put your setup code here, to run once:
  // intialize serial USB monitor
  Serial.begin(115200);
  // configure GPIO pins
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BUTTON, INPUT_PULLDOWN);
}
void loop() {
  // put your main code here, to run repeatedly:
  int btn = digitalRead(PIN_BUTTON);

  if(btn == 1 && !btn_on){
    btn_on = true;
    led_setting++;
    Serial.println(led_setting % 4);
    
  }
    
  if(btn == 0 && btn_on)
    btn_on = false;

  switch (led_setting % 4){
      case 3:
      // bright
      light_intensity = 255;
      break;
      case 2:
      // medium
      light_intensity = 50;
      break;
      case 1:
      // dim
      light_intensity = 5;
      break;
      case 0:
      // off
      light_intensity = 0;
      break;
    }

  analogWrite(PIN_LED, light_intensity);
  delay(1);
}