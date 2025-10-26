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

String availableUtcOffsets[] = {"+01", "+02", "+03", "+03:30", "+04", "+04:30", "+05", "+05:30", "+05:45", "+06",
    "+06:30", "+06:30", "+07", "+08", "+08:45", "+09", "+09:30", "+10", "+10:30", "+11", "+12", "+12:45", "+13", "+13:45", "+14",
    "-01", "-02", "-02:30", "-03", "-03:30", "-04", "-04:30", "-05", "-06", "-07", "-08", "-09", "-09:30", "-10", "-11", "-12" };

BluetoothSerial BT;
Preferences myPrefs;
bool setUp = true;

String ssid;
String password;
String utcOffset;
bool dst;
String alarmTime;
bool alarmOn;
int displayBrightness;

void sendCommandInstructions(){
    // Send command info to bluetooth serial
    if(BT.connected()){
        
        BT.print("\nFor set up here are the commands: ");
        BT.print("\n\nSSID: \nCommand: ssid example-ssid");
        BT.print("\n\nWifi Password: \nCommand: pass example-pass");
        BT.print("\n\nUTC Offset:  \nCommand: utc +03 \nMust be a valid UTC value from +01 to -12");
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
        myPrefs.putString(SSID_KEY, "");
        myPrefs.putString(PASS_KEY, "");
        myPrefs.putString(UTC_KEY, "");
        myPrefs.putBool(DST_KEY, false);
        myPrefs.putString(ALARM_TIME_KEY, "");
        myPrefs.putBool(ALARM_ON_KEY, false);
        myPrefs.putInt(BRIGHTNESS_KEY, 1);

        myPrefs.putBool("init", true);

        myPrefs.end();
        myPrefs.begin(PREF_NAME, RO_MODE);

        BT.println("No Config data saved.");
        sendCommandInstructions();
    }
    
    Serial.println("Getting values from preferences: \n");

    ssid = myPrefs.getString(SSID_KEY);
    password = myPrefs.getString(PASS_KEY);
    utcOffset = myPrefs.getString(UTC_KEY);
    dst = myPrefs.getBool(DST_KEY);
    alarmTime = myPrefs.getString(ALARM_TIME_KEY);
    alarmOn = myPrefs.getBool(ALARM_ON_KEY);
    displayBrightness = myPrefs.getInt(BRIGHTNESS_KEY);

    if(BT.connected()){
        BT.println("SSID: " + ssid);
        BT.println("Password: " + password);
        BT.println("UTC Offset: " + utcOffset);
        BT.println("DST: " + String(dst));
        BT.println("Alarm Time: " + alarmTime);
        BT.println("Alarm On: " + String(alarmOn));
        BT.println("Brightness: " + String(displayBrightness));
    }

    myPrefs.end();
}

void setSSID(String command){
    String userSent = command.substring(4);
    userSent.trim();

    ssid = userSent;
    myPrefs.begin(PREF_NAME, RW_MODE);
    myPrefs.putString(SSID_KEY, ssid);
    myPrefs.end();

    BT.println("Successfully set SSID.");
    Serial.println(ssid);
}

void setPass(String command){
    String userSent = command.substring(4);
    userSent.trim();

    password = userSent;
    myPrefs.begin(PREF_NAME, RW_MODE);
    myPrefs.putString(PASS_KEY, password);
    myPrefs.end();

    BT.println("Successfully set Password.");
    Serial.println(password);
}

void setDST(String command){
    String userSent = command.substring(3);
    userSent.trim();
    bool validDst = false;

    if(userSent == "0" || userSent == "1")
        validDst = true;

    if(validDst){
        dst = userSent;

        myPrefs.begin(PREF_NAME, RW_MODE);
        myPrefs.putBool(DST_KEY, dst);
        myPrefs.end();

        BT.println("Successfully set DST.");
        Serial.println(dst);
    }else{
        BT.println("Invalid DST value. Try again.");
    }
}

void setLocalTimeOffset(String command){
    String userSent = command.substring(3);
    userSent.trim();
    bool validUtc = false;

    for(int i = 0; i < availableUtcOffsets->length(); i++ ){
        if(availableUtcOffsets[i] == userSent){
            validUtc = true;
            break;
        }
    }

    if(validUtc){
        utcOffset = userSent;

        myPrefs.begin(PREF_NAME, RW_MODE);
        myPrefs.putString(UTC_KEY, utcOffset);
        myPrefs.end();

        BT.println("Successfully set UTC Offset.");
        Serial.println(utcOffset);
    }else{
        BT.println("Invalid UTC value. Try again.");
    }
}

void setAlarmOn(String command){
    String userSent = command.substring(2);
    userSent.trim();
    bool validAo = false;

    if(userSent == "0" || userSent == "1")
        validAo = true;

    if(validAo){
        alarmOn = userSent;

        myPrefs.begin(PREF_NAME, RW_MODE);
        myPrefs.putBool(ALARM_ON_KEY, alarmOn);
        myPrefs.end();

        BT.println("Successfully set Alarm ON.");
        Serial.println(alarmOn);
    }else{
        BT.println("Invalid Alarm On value. Try again.");
    }
}

void setup() {
    Serial.begin(115200);
    // init Bluetooth with a device name
    BT.begin("Pebblebs");
}

void setAlarmTime(String command){
    String userSent = command.substring(2);
    userSent.trim();
    bool validHour = false;
    bool validMinute = false;

    String hourValue = userSent.substring(0, 2);
    String semiColon = userSent.substring(2,3);
    String minuteValue = userSent.substring(3,5);

    if(hourValue.length() == 2){
        int hour = hourValue.toInt();
        if(hour >= 1 && hour <= 24)
            validHour = true;
    }

    if(minuteValue.length() == 2){
        int minute = minuteValue.toInt();
        if(minute >= 0 && minute <= 59)
            validMinute = true;
    }

    if(validMinute && validHour && semiColon == ":"){
        alarmTime = userSent;

        myPrefs.begin(PREF_NAME, RW_MODE);
        myPrefs.putString(ALARM_TIME_KEY, alarmTime);
        myPrefs.end();

        BT.println("Successfully set Alarm Time Offset.");
        Serial.println(alarmTime);
    }else{
        BT.println("Invalid Alarm Time value. Try again.");

        if(!validHour)
            BT.println("Not a valid hour value.");

        if(!validMinute)
            BT.println("Not a valid minute value.");
    }
}

void setBrightness(String command){
    String userSent = command.substring(2);
    userSent.trim();
    bool validDb = false;

    int brightness = userSent.toInt();

    if(brightness >= 1 && brightness <= 10)
        validDb = true;

    if(validDb){
        displayBrightness = userSent.toInt();

        myPrefs.begin(PREF_NAME, RW_MODE);
        myPrefs.putInt(BRIGHTNESS_KEY, displayBrightness);
        myPrefs.end();

        BT.println("Successfully set Display Brightness.");
        Serial.println(displayBrightness);
    }else{
        BT.println("Invalid display brightness value. Try again.");
    }
}

void loop() {
    if(BT.connected() && setUp){
        setUp = false;
        BT.println("Setting Up....");
        getValuesFromFlash();
        sendCommandInstructions();
    }else if (setUp){
        Serial.println("Running");
        delay(2000);
    }     

    // echo data from Bluetooth client to serial console...
    if ( BT.available() ){
        String userCommand = BT.readString();
        
        bool ssidComand = userCommand.startsWith("ssid");
        if(ssidComand)
            setSSID(String(userCommand));

        bool passComand = userCommand.startsWith("pass");
        if(passComand)
            setPass(userCommand);

        bool utcCommand = userCommand.startsWith("utc");
        if(utcCommand)
            setLocalTimeOffset(userCommand);

        bool dstCommand = userCommand.startsWith("dst");
        if(dstCommand)
            setDST(userCommand);

        bool atCommand = userCommand.startsWith("at");
        if(atCommand)
            setAlarmTime(userCommand);

        bool aoCommand = userCommand.startsWith("ao");
        if(aoCommand)
            setAlarmOn(userCommand);

        bool dbCommand = userCommand.startsWith("db");
        if(dbCommand)
            setBrightness(userCommand);
    }
}
