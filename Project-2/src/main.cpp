#include <Arduino.h>
#include <Preferences.h>
#include <BluetoothSerial.h>

// Preferences constants
#define RW_MODE false
#define RO_MODE true
#define PREF_NAME "myPrefs"
#define SSID_KEY "SSID"
#define PASS_KEY "Password"
#define UTC_KEY "UTC"
#define DST_KEY "DTC"
#define ALARM_TIME_KEY "at"
#define ALARM_ON_KEY "ao"
#define BRIGHTNESS_KEY "db"

BluetoothSerial BT;
Preferences myPrefs;
bool setUp = true;

String ssid;
String password;
String UtcOffset;
bool dst;
String alarmTime;
bool alarmOn;
int displayBrightness;

void sendCommandInstructions(){
    // Send command info to bluetooth serial
    if(BT.connected()){
        
        BT.println("For set up here are the commands: ");
        BT.print("\n\nSSID: \nCommand: ssid example-ssid");
        BT.print("\n\nWifi Password: \nCommand: pass example-pass");
        BT.print("\n\nUTC Offset:  \nCommand: UTC +03 \nMust be a valid UTS value from +01 to -12");
        BT.print("\n\nDST: \nCommand: dst 0 \nWill only accept 0 or 1");
        BT.print("\n\nAlarm Time: \nCommand: at 13:12 \nWill only accept HH:MM format");
        BT.print("\n\nAlarm On: \nCommand: ao 0 \nWill only accept 0 or 1");
        BT.print("\n\nDisplay Brightness: \nCommand: db 6 \nWill only accept values 1 - 10");
    }else{
        Serial.println("Couldn't send commands");
    }
}

void getValuesFromFlash(){

    myPrefs.begin(PREF_NAME, RO_MODE);
    bool initialized = myPrefs.isKey("init");

    // Check to see if preferences have been initialized
    if(!initialized){ 
        Serial.println("Preferences not initialized");
        myPrefs.end();
        myPrefs.begin(PREF_NAME, RW_MODE);

        // Create empty versions of the key:value pairs
        myPrefs.putString(SSID_KEY, "Test");
        myPrefs.putString(PASS_KEY, "Test");
        myPrefs.putString(UTC_KEY, "Test");
        myPrefs.putBool(DST_KEY, false);
        myPrefs.putString(ALARM_TIME_KEY, "Test");
        myPrefs.putBool(ALARM_ON_KEY, false);
        myPrefs.putInt(BRIGHTNESS_KEY, 8);

        myPrefs.putBool("init", true);

        myPrefs.end();
        myPrefs.begin(PREF_NAME, RO_MODE);

        BT.println("No Config data saved.");
        sendCommandInstructions();
    }
    
    Serial.println("Getting values from preferences: \n");

    ssid = myPrefs.getString(SSID_KEY);
    password = myPrefs.getString(PASS_KEY);
    UtcOffset = myPrefs.getString(UTC_KEY);
    dst = myPrefs.getBool(DST_KEY);
    alarmTime = myPrefs.getString(ALARM_TIME_KEY);
    alarmOn = myPrefs.getBool(ALARM_ON_KEY);
    displayBrightness = myPrefs.getInt(BRIGHTNESS_KEY);

    if(BT.connected()){
        BT.println("SSID: " + ssid);
        BT.println("Password: " + password);
        BT.println("UTC Offset: " + UtcOffset);
        BT.println("DST: " + dst);
        BT.println("Alarm Time: " + alarmTime);
        BT.println("Alarm On: " + alarmOn);
        BT.println("Display Brightness: " + displayBrightness);
    }

    myPrefs.end();
}

void setup() {
    Serial.begin(115200);
    // init Bluetooth with a device name
    BT.begin("Pebblebs");
}

void setSSID(){}

void setPass(){}

void setLocalTimeOffset(){}

void setDST(){}

void setAlarmTime(){}

void setAlarmOn(){}

void setBrightness(){}

void loop() {
    if(BT.connected() && setUp){
        setUp = false;
        // myPrefs.begin(PREF_NAME, RW_MODE);
        // myPrefs.clear();
        Serial.println("Setting Up.... ");
        BT.println("Setting Up....");
        getValuesFromFlash();
        sendCommandInstructions();
    }else if (setUp){
        Serial.println("Running");
        delay(2000);
    }     

    // echo data from Bluetooth client to serial console...
    if ( BT.available() )
      Serial.write(BT.read());
}
