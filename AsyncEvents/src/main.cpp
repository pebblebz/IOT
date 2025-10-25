// Statement of Authorship:
// I, Fiona Wilson 000877910 certify this material is my original work. 
// I have not shared this file. No other person's work has been used without due acknowledgement


#include <Arduino.h>
#include <WiFi.h>
#include "secrets.h"
#include "ThingSpeak.h"

#define PIN_BTN1 35
#define PIN_BTN2 34
#define PIN_BLUE_LED 2

WiFiClient  client;

volatile bool armDoorAlarm;
long doorAlarmSt = -1;
bool doorArmed;

volatile bool armWindowAlarm;
long windowAlarmSt = -1;
bool windowArmed;


unsigned long myChannelNumber = SECRET_CH_ID;
const char * myWriteAPIKey = SECRET_WRITE_APIKEY;

void IRAM_ATTR isr_btn1() { armDoorAlarm = true; }
void IRAM_ATTR isr_btn2() { armWindowAlarm = true; }

// BLUE LED
void doBlueLEDOn() {
  digitalWrite(PIN_BLUE_LED, HIGH);
}

void doBlueLEDOff(){
 digitalWrite(PIN_BLUE_LED, LOW);
}

void setup() {
  // init serial monitor
  Serial.begin(115200);

  // set GPIO's
  pinMode(PIN_BTN1, INPUT_PULLDOWN);
  pinMode(PIN_BTN2, INPUT_PULLDOWN);
  pinMode(PIN_BLUE_LED, OUTPUT);

  attachInterrupt(digitalPinToInterrupt(PIN_BTN1), isr_btn1, RISING);
  attachInterrupt(digitalPinToInterrupt(PIN_BTN2), isr_btn2, RISING);
  

  // attempt to connect to WiFi network
  Serial.printf("\nConnecting to %s ", ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }
  Serial.println("Connected to Wifi.");

  Serial.println("\n\nFiona Wilson 000877910");
  Serial.println("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~");

  WiFi.mode(WIFI_STA);   
  ThingSpeak.begin(client);  // Initialize ThingSpeak
}

void loop() {

  // Connect or reconnect to WiFi
  if(WiFi.status() != WL_CONNECTED){
    Serial.print("Attempting to connect to Wifi");
    while(WiFi.status() != WL_CONNECTED){
      WiFi.begin(ssid, password);  // Connect to WPA/WPA2 network. Change this line if using open or WEP network
      Serial.print(".");
      delay(5000);     
    } 
    Serial.println("\nConnected.");
  }

  if(armWindowAlarm){
    armWindowAlarm = false;

    if(windowAlarmSt == -1){
      windowAlarmSt = millis();

      // Arm Alarm
      int x = ThingSpeak.writeField(myChannelNumber, 2, 1, myWriteAPIKey);
      if(x == 200){
        Serial.println("Window Alarm Armed.");
        doBlueLEDOn();
        windowArmed = true;
      }else{
        Serial.println("Window Alarm Arm Fails.");
        Serial.println("HTTP error code " + String(x));
      }
    }else{
      Serial.println("Event ignored.");
    }
  }

  if(armDoorAlarm){
    armDoorAlarm = false;

    if(doorAlarmSt == -1){
      doorAlarmSt = millis();

      // Arm Alarm
      int x = ThingSpeak.writeField(myChannelNumber, 1, 1, myWriteAPIKey);
      if(x == 200){
        Serial.println("Door Alarm Armed.");
        doBlueLEDOn();
        doorArmed = true;
      }else{
        Serial.println("Door Alarm Arm Fails.");
        Serial.println("HTTP error code " + String(x));
      }
    }else{
      Serial.println("Event ignored.");
    }
  }

  if((windowAlarmSt != -1) && (millis() - windowAlarmSt >= 16000) && windowArmed){
    // Disarm Alarm
    int x = ThingSpeak.writeField(myChannelNumber, 2, 0, myWriteAPIKey);
    if(x == 200){
      doBlueLEDOff();
      Serial.println("Window Alarm Disarmed.");
      windowArmed = false;
    }else{
      Serial.println("Window Alarm Disarm Fails.");
      Serial.println("HTTP error code " + String(x));
    }
  }else if((windowAlarmSt != -1) && (millis() - windowAlarmSt >= 32000) && !windowArmed){
    windowAlarmSt = -1;
    
  }

  if((doorAlarmSt != -1) && (millis() - doorAlarmSt >= 16000) && doorArmed){
    // Disarm Alarm
    int x = ThingSpeak.writeField(myChannelNumber, 1, 0, myWriteAPIKey);
    if(x == 200){
      doBlueLEDOff();
      Serial.println("Door Alarm Disarmed.");
      doorArmed = false;
    }else{
      Serial.println("Door Alarm Disarm Fails.");
      Serial.println("HTTP error code " + String(x));
    }
  }else if((doorAlarmSt != -1) && (millis() - doorAlarmSt >= 32000) && !doorArmed){
    doorAlarmSt = -1;
    
  }
}