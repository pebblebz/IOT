// ***************************************************************************
// COMP-10184 - IoT Programming
// Mohawk College
//
// Sample code for all devices/sensors in the 2025 Lab Kit
//
#include <Arduino.h>
#include <Wire.h>
#include <ctime>
#include <Adafruit_AHTX0.h>
#include <Adafruit_ADXL345_U.h>
#include <TM1637Display.h>
#include "Freenove_WS2812_Lib_for_ESP32.h"
// ***************************************************************************
// GPIO definitions
#define PIN_TOUCH7 27
#define PIN_CLK 33 // CLK pin connection to the display
#define PIN_DIO 25 // DIO pin connection to the display
#define PIN_RGB_LED 16 // RGB LED
// we need to use non-standard I2C pins..
#define I2C_SDA 13
#define I2C_CLK 14
// ***************************************************************************
// devices and sensors...
Adafruit_AHTX0 aht; // DHT-20
// Accelerometer sensor. assign a unique ID. Helpful if you are using
// more than sensor at a time.
Adafruit_ADXL345_Unified adxl = Adafruit_ADXL345_Unified(12345);
// 4-digit display
TM1637Display tm(PIN_CLK, PIN_DIO);

time_t timestamp;
float previousKnockTime = -1.0;
float lastKnockTime = -1.0;
float currentTime;
// ***************************************************************************
void setup() {
  // init serial monitor
  Serial.begin(115200);
  // set pins for I2C communications.. Used for DHT20 and ADXL345
  Wire.begin(I2C_SDA, I2C_CLK);
  // configure DHT-20
  if (!aht.begin()) {
    Serial.println("No DHT-20 detected. Check wiring..");
    while (1);
  }
  Serial.println("DHT20 found!");
  // init adxl345
  if(!adxl.begin()){
    Serial.println("No ADXL345 detected. Check wiring..");
    while(1);
  }
  /* Set the range to whatever is appropriate for your project */
  adxl.setRange(ADXL345_RANGE_16_G);
  tm.setBrightness(2);
  // clear display
  tm.clear();
}
// ***************************************************************************
// print DHT-20 values..
void doDHT20() {
  sensors_event_t humidity, temp;
  // request DH20 sensor values
  aht.getEvent(&humidity, &temp);
  // print temp/humidity
  Serial.printf("Temperature = %.2f deg C, Humidty = %.1f %%rH\n", temp.temperature,
  humidity.relative_humidity);
}
// ***************************************************************************
void displayTemperature(){
  sensors_event_t humidity, temp;
  // request DH20 sensor values
  aht.getEvent(&humidity, &temp);
  tm.showNumberDecEx(temp.temperature * 100, 0b01000000, true, 4, 0);
  // print temp/humidity
  Serial.printf("Temperature = %.2f deg C, Humidty = %.1f %%rH\n", temp.temperature,
  humidity.relative_humidity);
}
// ***************************************************************************
void displayHumidity(){
  sensors_event_t humidity, temp;
  // request DH20 sensor values
  aht.getEvent(&humidity, &temp);
  tm.showNumberDec(humidity.relative_humidity, false, 4);
  // print temp/humidity
  Serial.printf("Temperature = %.2f deg C, Humidty = %.1f %%rH\n", temp.temperature,
  humidity.relative_humidity);
}
// ***************************************************************************
// get and print accelerometer values
void doADXL345() {
  sensors_event_t accel;
  
  // request ADXL345 Sensor values
  adxl.getEvent(&accel);
  float z = accel.acceleration.z;
  float readTime = time(&timestamp);

  if(z > -10){
    previousKnockTime = lastKnockTime;
    lastKnockTime = time(&timestamp);
    
    if(lastKnockTime - previousKnockTime > 1)
      displayTemperature();
    else
      displayHumidity();

    Serial.printf("KNOCK TIME: %.2f \n", lastKnockTime);

    // // display results
    // Serial.printf("X = %.2f, Y = %.2f, Z = %.2f m/s^2\n", accel.acceleration.x,
    // accel.acceleration.y, accel.acceleration.z);
  }
}
// ***************************************************************************
// display test
void doTM1637() {
  static int i;
  tm.showNumberDec(i, true, 4, 0);
  ++i;
}

// ***************************************************************************
void loop() {
  currentTime = time(&timestamp);
  if(currentTime - lastKnockTime > 5)
    tm.clear();
  doADXL345();
}