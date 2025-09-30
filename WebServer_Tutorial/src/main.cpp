// *********************************************************************
// COMP-10184 - IoT Programming
// Web Server + LittleFS tutorial
//

#include <Arduino.h>
#include <LittleFS.h>
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>

// WiFi credentials are in this file.  Change to suit your context!
#include "secrets.h"

// *********************************************************************
// constants
#define VERSION     "2.0"

// *********************************************************************
// data

// web server hosted internally to the IoT device.  Listen on TCP port 80,
// which is the default HTTP port.
AsyncWebServer    webServer(80);


// *********************************************************************
// setup()
//
void setup() {
  String sStatus;

  // setup serial debug port
  Serial.begin(115200);
  
  Serial.println("\n\nCOMP-10184 - IoT Programming");
  Serial.println("Web Server Tutorial\n");

  // init filesystem
  if(!LittleFS.begin(true, "/littlefs")){
    Serial.println("Error initializing LittleFS!");
    while(1) delay(1);
  } 
  Serial.println("File System Initialized");

  // attempt to connect to WiFi network
  Serial.printf("\nConnecting to %s ", ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }

  // set up webserver handlers...
  
  // static pages
  webServer.serveStatic("/index.html", LittleFS, "/index.html");
  webServer.serveStatic("/cat.html", LittleFS, "/cat.html");
  webServer.serveStatic("/dog.html", LittleFS, "/dog.html");
  webServer.serveStatic("/cat.jpg", LittleFS, "/cat.jpg");
  webServer.serveStatic("/dog.jpg", LittleFS, "/dog.jpg");

  // raw text and HTTP Response=200 (OK) response.
  webServer.on("/version", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/plain", VERSION);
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
// loop ()
//
void loop() {
  // nothing to do here..
}
