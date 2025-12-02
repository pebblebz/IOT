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

RTC_DATA_ATTR String lastUpdateTime = "";

// analog pin to sample
#define PIN_POT 36

// ***************************************************************************
// The MQTT topics that this device should publish/subscribe
#define AWS_IOT_PUBLISH_TOPIC "esp32/pub"
#define AWS_IOT_SUBSCRIBE_TOPIC "esp32/sub"

// network and MQTT clients
const char *ntpServer = "1.ca.pool.ntp.org";
WiFiClientSecure net = WiFiClientSecure();
MQTTClient client = MQTTClient(256);

// ***************************************************************************
// print reason why CPU came out of sleep state
void print_wakeup_reason()
{
  esp_sleep_wakeup_cause_t wakeup_reason;
  wakeup_reason = esp_sleep_get_wakeup_cause();
  switch (wakeup_reason)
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
    Serial.printf("Wakeup was not caused by deep sleep: %d\n", wakeup_reason);
    break;
  }
}

// ***************************************************************************
// apply UTC offset and DST
//
// @param timeinfo The time structure to convert
//
// @return The local time string in HH:MM format
String getLocalTimeString(struct tm timeinfo)
{
    time_t rawTime = mktime(&timeinfo);
    struct tm *local = localtime(&rawTime);

    char buffer[10];
    strftime(buffer, sizeof(buffer), "%H:%M:%S", local);
    return String(buffer);
}

// ***************************************************************************
// Fetch the current time from NTP server and apply UTC offset and DST
String fetchTime()
{
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo))
    {
      Serial.println("Failed to obtain time");
      return "";
    }
    return getLocalTimeString(timeinfo);
}

// ***********************************************************************
void publishMessage(String message)
{
  StaticJsonDocument<200> doc;

  // build up a json doc to publish...
  doc["time"] = millis();
  doc["message"] = message;

  // convert json doc to string..
  char jsonBuffer[512];
  serializeJson(doc, jsonBuffer);

  // publish to client..
  if (client.publish(AWS_IOT_PUBLISH_TOPIC, jsonBuffer)){
    Serial.printf("Published %s successfully!\n", jsonBuffer);
    lastUpdateTime = fetchTime();
  }else
    Serial.println("Publish failed!");
}

// ***********************************************************************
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

  // Configure WiFiClientSecure to use the AWS IoT device credentials
  net.setCACert(AWS_CERT_CA);
  net.setCertificate(AWS_CERT_CRT);
  net.setPrivateKey(AWS_CERT_PRIVATE);

  // Connect to the MQTT broker on the AWS endpoint we defined earlier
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

  // Subscribe to a topic
  client.subscribe(AWS_IOT_SUBSCRIBE_TOPIC);

  Serial.println("AWS IoT Connected!");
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

  // Connect AWS IoT
  configTime(0, 0, ntpServer);
  esp_sleep_enable_ext0_wakeup(PIN_BTN1, 1);

  if (digitalRead(PIN_BTN1)) {
    // Connect AWS IoT device
    connectAWS();
  
    // Send message
    publishMessage("You have mail");
  }

  print_wakeup_reason();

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

}