// COMP-10184 - Mohawk College
// MQTT Lab
//
// @author Fiona Wilson
// @id 000877910
//
// @author Phaedra Buzek
// @id 000907515
//
// Statement of Authorship:
// We, Fiona Wilson 000877910 and Phaedra Buzek 000907515 certify this material is our original work. 
// We have not shared this file. No other person's work has been used without due acknowledgement

#include <Arduino.h>
#include <WiFi.h>
#include "secrets.h"
#include <esp_sleep.h>
#include <WiFiClientSecure.h>
#include <MQTTClient.h>
#include <ArduinoJson.h>

// ***************************************************************************
// GPIO definitions
#define PIN_BTN1 GPIO_NUM_35
// EXT1 Use a combination of the permissible GPIO pins specified as a bitmask.
// e.g. Pin 35 (Btn 1) = 2^35
#define PIN_BTN_MASK (0x800000000)

RTC_DATA_ATTR long lastUpdateTime = 0;

// analog pin to sample
#define PIN_POT                 36

// ***************************************************************************
// The MQTT topics that this device should publish/subscribe
#define AWS_IOT_PUBLISH_TOPIC   "esp32/pub"
#define AWS_IOT_SUBSCRIBE_TOPIC "esp32/sub"

// network and MQTT clients
WiFiClientSecure net = WiFiClientSecure();
MQTTClient client = MQTTClient(256);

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

// ***********************************************************************
void publishMessage()
{
  StaticJsonDocument<200> doc;
  
  // build up a json doc to publish...
  doc["time"] = millis();
  doc["potentiometer"] = analogRead(PIN_POT);
  
  // convert json doc to string..
  char jsonBuffer[512];
  serializeJson(doc, jsonBuffer); 
  
  // publish to client..
  if (client.publish(AWS_IOT_PUBLISH_TOPIC, jsonBuffer) )
    Serial.printf("Published %s successfully!\n", jsonBuffer);
  else
    Serial.println("Publish failed!");

}

// ***********************************************************************
void messageHandler(String &topic, String &payload) {
  Serial.println("incoming: " + topic + " - " + payload);

//  StaticJsonDocument<200> doc;
//  deserializeJson(doc, payload);
//  const char* message = doc["message"];
}

// ***********************************************************************
void connectAWS()
{
  // this is not necessary: WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  Serial.println("Connecting to Wi-Fi");

  while (WiFi.status() != WL_CONNECTED){
    delay(500);
    Serial.print(".");
  }

  // Configure WiFiClientSecure to use the AWS IoT device credentials
  net.setCACert(AWS_CERT_CA);
  net.setCertificate(AWS_CERT_CRT);
  net.setPrivateKey(AWS_CERT_PRIVATE);

  // Connect to the MQTT broker on the AWS endpoint we defined earlier
  client.begin(AWS_IOT_ENDPOINT, 8883, net);

  // Create a message handler
  client.onMessage(messageHandler);

  Serial.println("\nConnecting to AWS IOT...");

  while (!client.connect(THINGNAME)) {
    Serial.print(".");
    delay(100);
  }

  if(!client.connected()){
    Serial.println("AWS IoT Timeout!");
    return;
  }

  // Subscribe to a topic
  client.subscribe(AWS_IOT_SUBSCRIBE_TOPIC);

  Serial.println("AWS IoT Connected!");
}


// ***********************************************************************
void setup() {
  // init serial monitor
  Serial.begin(115200);

  // print_wakeup_reason();

  // esp_sleep_enable_ext0_wakeup(PIN_BTN1, 1);

  // // enter deep sleep state. When CPU wakes up, control starts over at setup()
  // Serial.println("Entering deep sleep in 2 seconds...");
  // delay(2000);
  // Serial.println("Zzz...");
  // // make sure all data written to serial monitor
  // Serial.flush();
  // // enter deep sleep state
  // esp_deep_sleep_start();

  // Connect AWS IoT device
  connectAWS();
}

void loop() {
  static int iLastTime = 0;

  // publish to AWS every 30 seconds.  
  if ( (millis() - iLastTime) > 30000) {
    publishMessage();
    iLastTime = millis();
  }

  // process MQTT messages
  client.loop();
}