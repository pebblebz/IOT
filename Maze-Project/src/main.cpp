#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_ADXL345_U.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <LittleFS.h>
#include <WiFi.h>
#include "secrets.h"

// we need to use non-standard I2C pins..
#define I2C_SDA 13
#define I2C_CLK 14

// ADXL345 Accelerometer sensor. assign a unique ID. Helpful if you are
// using more than sensor at a time.
Adafruit_ADXL345_Unified adxl = Adafruit_ADXL345_Unified(12345);
long lastTime = 0;

AsyncWebServer    webServer(80);

void setup() {
  // init serial monitor
  Serial.begin(115200);
  // set pins for I2C communications.. Used for DHT20 and ADXL345
  Wire.begin(I2C_SDA, I2C_CLK);

  if(!LittleFS.begin(true, "/littlefs")){
    Serial.println("Error initializing LittleFS!");
    while(1) delay(1);
  } 
  Serial.println("File System Initialized");

  // init adxl345
  if(!adxl.begin()){
    Serial.println("No ADXL345 detected. Check wiring..");
    while(1);
  }
  /* Set the range to whatever is appropriate for your project */
  adxl.setRange(ADXL345_RANGE_16_G);

  Serial.printf("\nConnecting to %s ", ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }

  // static pages
  webServer.serveStatic("/index.html", LittleFS, "/index.html");
  webServer.serveStatic("/styles.css", LittleFS, "/styles.css");
  webServer.serveStatic("/script.js", LittleFS, "/script.js");

  // unknown URL's (HTTP Response = 404)
  webServer.onNotFound([](AsyncWebServerRequest *request){
    Serial.println("URL not found: " + request->url());
    request->send(404, "text/plain", "The content you are looking for was not found.");
  
  });

  // redirect root request -> index.html
  webServer.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    Serial.println("Redirecting to /index.html");
    request->redirect("/index.html");
  });

  // start web server
  webServer.begin();

  // print our IP address.
  Serial.println("\nWeb server started, open: " + WiFi.localIP().toString() +  " in a web browser\n");

}

// ***************************************************************************
// get and return accelerometer values
String getRemoteDirection(){
  sensors_event_t accel;
  adxl.getEvent(&accel);
  
  if(accel.acceleration.x > 5)
    return "LEFT";
  else if(accel.acceleration.x < -5)
    return "RIGHT";
  
  if(accel.acceleration.y > 4)
    return "UP";
  else if(accel.acceleration.y < -7)
    return "DOWN";

  return "NONE";
}

void loop() {
  if(lastTime == 0 || millis() - lastTime > 1000){
    lastTime = millis();
    Serial.println(getRemoteDirection());
    // Do request here
  }
}
