// COMP-10184 - Mohawk College
// Maze Project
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

// ***************************************************************************
// devices and sensors

// ADXL345 Accelerometer sensor. assign a unique ID. Helpful if you are
// using more than sensor at a time.
Adafruit_ADXL345_Unified adxl = Adafruit_ADXL345_Unified(12345);


// *********************************************************************
// data
// Listen on TCP port 80, which is the default HTTP port.
AsyncWebServer    webServer(80);

// *********************************************************************
// constants
// Timing value
long lastTime = 0;
// Allow maze to reset
bool firstBoot = true;

// ***************************************************************************
// Get and return what direction the "remote" is pointing based on the accelerometer values.
// X - determines Left and Right
// Y - determines Up and Down
String getRemoteDirection(){
  sensors_event_t accel;
  adxl.getEvent(&accel);
  // display results
  Serial.printf("X = %.2f, Y = %.2f, Z = %.2f m/s^2\n", accel.acceleration.x,
  accel.acceleration.y, accel.acceleration.z);

  // If this is the first call after boot, reset client
  if (firstBoot) {
    firstBoot = false;
    return "RESET";
  }
  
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

// **********************************************************************
// Set up all the necessary components.
// FileSystem, WebServer, ADXL
// Connects to Wifi
// The web server's ip is printed once done
void setup() {
  // init serial monitor
  Serial.begin(115200);


  // set pins for I2C communications.. Used for ADXL345
  Wire.begin(I2C_SDA, I2C_CLK);

  // init adxl345
  if(!adxl.begin()){
    Serial.println("No ADXL345 detected. Check wiring..");
    while(1);
  }

  adxl.setRange(ADXL345_RANGE_16_G);


  // Connect to the internet specified in the secrets
  Serial.printf("\nConnecting to %s ", ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }

  // Initialize the file system
  if(!LittleFS.begin(true, "/littlefs")){
    Serial.println("Error initializing LittleFS!");
    while(1) delay(1);
  } 
  Serial.println("File System Initialized");

  // static pages
  webServer.serveStatic("/index.html", LittleFS, "/index.html");
  webServer.serveStatic("/styles.css", LittleFS, "/styles.css");
  webServer.serveStatic("/script.js", LittleFS, "/script.js");

  // End point to get the remotes position
  webServer.on("/get-remote", HTTP_GET, [](AsyncWebServerRequest *request){
    Serial.println("Getting position");
    request->send(200, "text/plain", getRemoteDirection());
  });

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


// *********************************************************************
// loop
void loop() {}
