// COMP-10184 - Mohawk College
// Project Knock Control
//
// This program displays the temperature or humidty of the room on a digital display.
// 1 knock - temperature
// 2 knocks - humidity
//
// @author Fiona Wilson
// @id 000877910
//
// Statement of Authorship:
// I, Fiona Wilson 000877910 certify this material is my original work. 
// I have not shared this file. No other person's work has been used without due acknowledgement


#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_ADXL345_U.h>
#include <TM1637Display.h>
#include "Freenove_WS2812_Lib_for_ESP32.h"

// ***************************************************************************
// GPIO definitions
#define PIN_CLK 33 // CLK pin connection to the display
#define PIN_DIO 25 // DIO pin connection to the display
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

// Time of the previous knock in seconds
float fPreviousKnockTime = -1.0;

// Time of the most recent knock in seconds
float fLastKnockTime = -1.0;

// Current time in relation to when the program started in seconds
float fCurrentTime;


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
//
// Displays the temperature of the room on the digital display. 
// Discard the deicmal points and uses the last 2 digits of the display to indicate the
// measurement is in degrees celsius
//
void displayTemperature(){
  sensors_event_t humidity, temp;

  //Bit layout 0b0DPGFEDCBA
  aht.getEvent(&humidity, &temp);
  uint8_t degreeCelsius[] = {0b001100011, 0b000111001};
  tm.showNumberDec(temp.temperature, false, 2, 0);
  tm.setSegments(degreeCelsius, 2, 2);
  
  // print temp
  Serial.printf("Temperature = %.2f deg C\n", temp.temperature);
}


// ***************************************************************************
//
// Displays the humidity of the room on the digital display. 
// Discard the deicmal points and uses the last 2 digits of the display to indicate the
// measurement is in rH 
//
void displayHumidity(){
  sensors_event_t humidity, temp;
  aht.getEvent(&humidity, &temp);
  
  //Bit layout 0b0DPGFEDCBA
  uint8_t rh[] = {0b001010000, 0b001110110};
  tm.showNumberDec(humidity.relative_humidity, false, 2, 0);
  tm.setSegments(rh, 2, 2);

  // print humidity
  Serial.printf("Humidty = %.1f %%rH\n", humidity.relative_humidity);
}

// ***************************************************************************
// Get accelerometer values.
// If the z accel. is greater than gravity a knock is detected.
// Show temperature for a single knock and humidity for a double knock
//
void doADXL345() {
  sensors_event_t accel;
  
  // request ADXL345 Sensor values
  adxl.getEvent(&accel);
  float z = accel.acceleration.z;
  float readTime = millis() / 1000;

  // z acceleration being greater than gravity (approx. -10) indicates a knock
  if(z > -10){
    fPreviousKnockTime = fLastKnockTime;
    fLastKnockTime = millis() / 1000;
    
    //Handles the first knock event differently
    if(fPreviousKnockTime == -1){
      delay(1);
      if(fPreviousKnockTime > 1)
        displayHumidity();
      else
        displayTemperature();
    }else{
      //If knocks are more than a second a part it is not a double knock
      if(fLastKnockTime - fPreviousKnockTime > 1)
        displayTemperature();
      else
        displayHumidity();
    }
    

    Serial.printf("KNOCK TIME: %.2f \n", fLastKnockTime);
  }
}

// ***************************************************************************
void loop() {
  // Gets the current time
  fCurrentTime = millis() / 1000;
  
  //Knock logic
  doADXL345();
  
  //Clears the display if its been 5 seconds since a knock
  if(fCurrentTime - fLastKnockTime > 5)
    tm.clear();
}