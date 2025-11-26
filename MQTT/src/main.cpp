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
#include <Adafruit_AHTX0.h>
#include <WiFi.h>
#include "secrets.h"
#include <esp_sleep.h>
#include <Wire.h>
#include <string>
#include <PubSubClient.h>

#define PIN_BLUE_LED 2
#define US_TO_SECS 1000000UL
#define I2C_SDA 13
#define I2C_CLK 14

const char *mqtt_broker = "test.mosquitto.org";
const int mqtt_broker_port = 1883;
long lastTime = 0;

Adafruit_AHTX0 aht; // DHT-20
WiFiClient wifiClient;
PubSubClient client(wifiClient);

//****************************************************** 
// Ensure connection to internet. Connect using a random string.
// Subscribe to the brightness topic
void reconnect() {
  // Loop until we're reconnected
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    
    // Attempt to connect
    const char* macAddress = WiFi.macAddress().c_str();
    if (client.connect("duededwdwbhcdwqjwqnxs")) {
      Serial.println("connected");

      // ... and resubscribe
      client.subscribe("pebblebs/brightness");
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      // Wait 5 seconds before retrying
      delay(5000);
    }
  }
}


// ***************************************************************************
// Call back function called when the topic we subscribed to is changed.
// Sets the Blue LEDs brighntess depending on the incoming payload
void callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Message arrived [");
  Serial.print(topic);
  Serial.print("] ");
  String bright = "";
  for (int i=0;i<length;i++) {
    Serial.print((char)payload[i]);
    bright += (char)payload[i];
  }
  Serial.println();

  Serial.println(length);

  analogWrite(PIN_BLUE_LED, bright.toInt());
}

void setup() {
  // init serial monitor
  Serial.begin(115200);
  

  // set pins for I2C communications.. Used for DHT20 and ADXL345
  Wire.begin(I2C_SDA, I2C_CLK);
  pinMode(PIN_BLUE_LED, OUTPUT);

  // init DHT-20
  if (!aht.begin()) {
    Serial.println("No DHT-20 detected. Check wiring..");
    while (1);
  }

  // Connect to the wifi if not already connected
  if(WiFi.status() != WL_CONNECTED){
     Serial.printf("\nConnecting to %s ", ssid);
      WiFi.begin(ssid, password);
      while (WiFi.status() != WL_CONNECTED)
      {
        delay(500);
        Serial.print(".");
      }
  }
  Serial.println("Connected to Wifi.");
  client.setServer(mqtt_broker, 1883);
  client.setCallback(callback);

  Serial.println("\n\nFiona Wilson 000877910");
  Serial.println("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~");
}


void loop() {
  sensors_event_t humidity, temp;
  // request DH20 sensor values
  aht.getEvent(&humidity, &temp);

  // put your main code here, to run repeatedly:
  if (!client.connected()) {
    reconnect();
  }
  // Publish new humidity and temerature information every 5 seconds
  if(lastTime == 0 || millis() - lastTime > 5000){
    lastTime = millis();
    client.publish("pebblebs/temp", String(temp.temperature).c_str());
    client.publish("pebblebs/humidity", String(humidity.relative_humidity).c_str());
  }
  client.loop();
}
