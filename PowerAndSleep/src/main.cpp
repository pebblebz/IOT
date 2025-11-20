// COMP-10184 - Mohawk College
// Lab - Power and Sleep states
//
// @author Fiona Wilson
// @id 000877910
//
//
// Fiona wilson 000877910 created this work and have not shared it with anyone else.
// Example code from this weeks code example was used. 
// As well as some code from the WifiClientSecure examples from last weeks lab

#include <Arduino.h>
#include <WiFiClientSecure.h>
#include "secrets.h"
#include <esp_sleep.h>
#include <math.h>

#define PIN_POT 36
#define US_TO_SECS 1000000UL

WiFiClientSecure client;

const char*  server = "api.thingspeak.com";

// The api thingspeak root certificate
const char* test_root_ca= \
     "-----BEGIN CERTIFICATE-----\n" \
     "MIIDjjCCAnagAwIBAgIQAzrx5qcRqaC7KGSxHQn65TANBgkqhkiG9w0BAQsFADBh\n" \
     "MQswCQYDVQQGEwJVUzEVMBMGA1UEChMMRGlnaUNlcnQgSW5jMRkwFwYDVQQLExB3\n" \
     "d3cuZGlnaWNlcnQuY29tMSAwHgYDVQQDExdEaWdpQ2VydCBHbG9iYWwgUm9vdCBH\n" \
     "MjAeFw0xMzA4MDExMjAwMDBaFw0zODAxMTUxMjAwMDBaMGExCzAJBgNVBAYTAlVT\n" \
     "MRUwEwYDVQQKEwxEaWdpQ2VydCBJbmMxGTAXBgNVBAsTEHd3dy5kaWdpY2VydC5j\n" \
     "b20xIDAeBgNVBAMTF0RpZ2lDZXJ0IEdsb2JhbCBSb290IEcyMIIBIjANBgkqhkiG\n" \
     "9w0BAQEFAAOCAQ8AMIIBCgKCAQEAuzfNNNx7a8myaJCtSnX/RrohCgiN9RlUyfuI\n" \
     "2/Ou8jqJkTx65qsGGmvPrC3oXgkkRLpimn7Wo6h+4FR1IAWsULecYxpsMNzaHxmx\n" \
     "1x7e/dfgy5SDN67sH0NO3Xss0r0upS/kqbitOtSZpLYl6ZtrAGCSYP9PIUkY92eQ\n" \
     "q2EGnI/yuum06ZIya7XzV+hdG82MHauVBJVJ8zUtluNJbd134/tJS7SsVQepj5Wz\n" \
     "tCO7TG1F8PapspUwtP1MVYwnSlcUfIKdzXOS0xZKBgyMUNGPHgm+F6HmIcr9g+UQ\n" \
     "vIOlCsRnKPZzFBQ9RnbDhxSJITRNrw9FDKZJobq7nMWxM4MphQIDAQABo0IwQDAP\n" \
     "BgNVHRMBAf8EBTADAQH/MA4GA1UdDwEB/wQEAwIBhjAdBgNVHQ4EFgQUTiJUIBiV\n" \
     "5uNu5g/6+rkS7QYXjzkwDQYJKoZIhvcNAQELBQADggEBAGBnKJRvDkhj6zHd6mcY\n" \
     "1Yl9PMWLSn/pvtsrF9+wX3N3KjITOYFnQoQj8kVnNeyIv/iPsGEMNKSuIEyExtv4\n" \
     "NeF22d+mQrvHRAiGfzZ0JFrabA0UWTW98kndth/Jsw1HKj2ZL7tcu7XUIOGZX1NG\n" \
     "Fdtom/DzMNU+MeKNhJ7jitralj41E6Vf8PlwUHBHQRFXGU7Aj64GxJUTFy8bJZ91\n" \
     "8rGOmaFvE7FBcf6IKshPECBV1/MUReXgRPTqh5Uykw7+U0b6LJ3/iyK5S9kJRaTe\n" \
     "pLiaWN0bfVKfjllDiIGknibVb63dDcY3fe0Dkhvld1927jyNxF1WW6LZZm6zNTfl\n" \
     "MrY=\n" \
     "-----END CERTIFICATE-----\n";


// ***************************************************************************
// print reason why CPU came out of sleep state
// From the example code on MyCanvas.
void print_wakeup_reason(){
  esp_sleep_wakeup_cause_t wakeup_reason;
  wakeup_reason = esp_sleep_get_wakeup_cause();
  switch(wakeup_reason){
    case ESP_SLEEP_WAKEUP_EXT0: Serial.println("Wakeup caused by external signal using RTC_IO"); 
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

// ***************************************************************************
// print variable resistor value..
void doPot() {
  int iPot;
  // Get the analog value and convert it to temperature
  iPot = analogRead(PIN_POT);
  float voltage = iPot*1.0/4095.0 * 3.3;
  float temp = ceil(34.27 * log(voltage + 1));

  //Set the root certificate for the thingspeak back end
  client.setCACert(test_root_ca);

  // Try to connect to the server
  Serial.println("\nStarting connection to server...");
  if (!client.connect(server, 443))
    Serial.println("Connection failed!");
  else {
    Serial.println("Connected to server!");
    //Form the get request with the temperature info
    String apiCallBase = "GET https://api.thingspeak.com/update?api_key=683P6SH1DQLPIXPT&field1=";
    apiCallBase += temp;
    apiCallBase += " HTTP/1.0";

    //Send the request
    client.println(apiCallBase);
    client.println("Connection: close");
    client.println();
    Serial.println(apiCallBase);

    while (client.connected()) {
      String line = client.readStringUntil('\n');
      if (line == "\r") {
        break;
      }
    }

    // if there are incoming bytes available
    // from the server, read them and print them:
    while (client.available()) {
      char c = client.read();
      Serial.write(c);
    }

    client.stop();
    esp_deep_sleep_start();
  }
  
}

void setup() {
  // init serial monitor
  Serial.begin(115200);
  //Enable a sleep timer of 30 seconds
  esp_sleep_enable_timer_wakeup(30 * US_TO_SECS);
  print_wakeup_reason();

  // Connect to wifi if not already connected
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

  Serial.println("\n\nFiona Wilson 000877910");
  Serial.println("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~");
  //Send the thing speak request
  doPot();
}

void loop() {
  // put your main code here, to run repeatedly
  
}
