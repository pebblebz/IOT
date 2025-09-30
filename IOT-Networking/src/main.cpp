// *********************************************************************
// COMP-10184 - IoT Programming
// Web Server + LittleFS tutorial
//

#include <Arduino.h>
#include <LittleFS.h>
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <Adafruit_AHTX0.h>

// WiFi credentials are in this file.  Change to suit your context!
#include "secrets.h"

// *********************************************************************
// constants
#define VERSION     "2.0"

// *********************************************************************
// data

// we need to use non-standard I2C pins..
#define I2C_SDA 13
#define I2C_CLK 14

// web server hosted internally to the IoT device.  Listen on TCP port 80,
// which is the default HTTP port.
AsyncWebServer    webServer(80);
Adafruit_AHTX0 aht; // DHT-20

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

  // set pins for I2C communications.. Used for DHT20 and ADXL345
  Wire.begin(I2C_SDA, I2C_CLK);
  // configure DHT-20
  if (!aht.begin()) {
  Serial.println("No DHT-20 detected. Check wiring..");
  while (1);
  }
  Serial.println("DHT20 found!");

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
  webServer.serveStatic("/styling.css", LittleFS, "/styling.css");

  // raw text and HTTP Response=200 (OK) response.
  webServer.on("/version", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/plain", VERSION);
  });

  webServer.on("/uptime", HTTP_GET, [](AsyncWebServerRequest *request){
    String upTime = String(millis() / 1000);

    request->send(200, "text/plain", upTime);
  });

  webServer.on("/humidity", HTTP_GET, [](AsyncWebServerRequest *request){
    sensors_event_t humidity, temp;
    // request DH20 sensor values
    aht.getEvent(&humidity, &temp);
    String humidityReading = String(humidity.relative_humidity);

    request->send(200, "text/plain", humidityReading);
  });

  webServer.on("/temp", HTTP_GET, [](AsyncWebServerRequest *request){
    sensors_event_t humidity, temp;
    // request DH20 sensor values
    aht.getEvent(&humidity, &temp);
    String temperature = String(temp.temperature);
    request->send(200, "text/plain", temperature);
    Serial.println(temperature);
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
