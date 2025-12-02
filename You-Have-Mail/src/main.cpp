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
#include <WiFiUdp.h>
#include <NTPClient.h>

// ***************************************************************************
// GPIO definitions
#define PIN_BTN1 GPIO_NUM_35
// EXT1 Use a combination of the permissible GPIO pins specified as a bitmask.
// e.g. Pin 35 (Btn 1) = 2^35
#define PIN_BTN_MASK (0x800000000)

// ***************************************************************************
// Update Time - Save to 
RTC_DATA_ATTR unsigned long lastUpdateTime = 0;

// ***************************************************************************
// The MQTT topics that this device should publish
#define AWS_IOT_PUBLISH_TOPIC "esp32/pub"

// Network and MQTT clients
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP);
WiFiClientSecure net = WiFiClientSecure();
MQTTClient client = MQTTClient(256);

// ***************************************************************************
// Fetch the current time from NTP server
unsigned long fetchTime()
{
  timeClient.update();
  return timeClient.getEpochTime();
}

// ***************************************************************************
// Compare current time to lastUpdateTime
boolean compareTimes()
{
  unsigned long currentTime = fetchTime();

  // First update
  if (lastUpdateTime == 0)
    return true;
  else
  {
    // If time > 60 seconds
    if (currentTime - lastUpdateTime > 60)
      return true;
    else
      return false;
  }
}
// ***********************************************************************
// Publish message to AWS
void publishMessage(String message)
{
  StaticJsonDocument<200> doc;

  // build up a json doc to publish
  doc["epoch_time"] = fetchTime();
  doc["message"] = message;

  // convert json doc to string
  char jsonBuffer[512];
  serializeJson(doc, jsonBuffer);
  
  
  // publish to client
  if (client.publish(AWS_IOT_PUBLISH_TOPIC, jsonBuffer)){
    Serial.printf("Published %s successfully!\n", jsonBuffer);
    lastUpdateTime = fetchTime();

  }else
    Serial.println("Publish failed!");
}

// ***********************************************************************
// Connect to WIFI, then connect to AWS client
void connectAWS()
{
  // this is not necessary: WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  Serial.println("Connecting to Wi-Fi");

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }
  
  // Start NTP timeClient
  timeClient.begin();

  // Check if valid time to send to AWS
  // Should not send if < 60 seconds
  boolean shouldSend = compareTimes();

  if (shouldSend)
  {
    // Configure WiFiClientSecure to use the AWS IoT device credentials
    net.setCACert(AWS_CERT_CA);
    net.setCertificate(AWS_CERT_CRT);
    net.setPrivateKey(AWS_CERT_PRIVATE);

    // Connect to the MQTT broker on the AWS endpoint
    client.begin(AWS_IOT_ENDPOINT, 8883, net);

    Serial.println("\nConnecting to AWS IOT...");

    while (!client.connect(THINGNAME))
    {
      Serial.print(".");
      delay(100);
    }

    if (!client.connected())
    {
      Serial.println("AWS IoT Timeout!");
      return;
    }

    Serial.println("AWS IoT Connected!");
  }
  else
  {
    Serial.println("Spam. Wait at most 1 minute.");
  }
}

// ***********************************************************************
void setup()
{
  // init serial monitor
  Serial.begin(115200);
  Serial.println("Fiona Wilson - 000877910");
  Serial.println("Phaedra Buzek - 000907515");

  // Set button input
  pinMode(PIN_BTN1, INPUT);

  esp_sleep_enable_ext0_wakeup(PIN_BTN1, 1);

  // Connect AWS IoT
  if (digitalRead(PIN_BTN1))
  {
    // Connect AWS IoT device
    connectAWS();
    // Send message
    publishMessage("You have mail.");
  }

  // enter deep sleep state. When CPU wakes up, control starts over at setup()
  Serial.println("Entering deep sleep in 2 seconds...");
  delay(2000);
  Serial.println("Zzz...");

  // make sure all data written to serial monitor
  Serial.flush();

  // enter deep sleep state
  esp_deep_sleep_start();
}

// ***********************************************************************
void loop()
{
   timeClient.update();
}