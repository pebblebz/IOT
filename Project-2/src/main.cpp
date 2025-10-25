#include <Arduino.h>
#include <Preferences.h>
#include <BluetoothSerial.h>
#include <TM1637Display.h>
#include <Wire.h>

// ***************************************************************************
// GPIO definitions
#define PIN_CLK 33 // CLK pin connection to the display
#define PIN_DIO 25 // DIO pin connection to the display

#define PIN_BLUE_LED 2

// ***************************************************************************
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

// ***************************************************************************
// 4-digit display (TM1637)
TM1637Display tm(PIN_CLK, PIN_DIO);

// ***************************************************************************
// Global Variables
BluetoothSerial BT;
Preferences myPrefs;
bool setUp = true;

String ssid;
String password;
String UtcOffset;
bool dst;

String alarmTime;
bool alarmOn;
String currentTime;

int displayBrightness;

// ***************************************************************************
void getValuesFromFlash()
{

    myPrefs.begin(PREF_NAME, RO_MODE);
    bool initialized = myPrefs.isKey("init");

    // Check to see if preferences have been initialized
    if (!initialized)
    {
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

        // Send command info to bluetooth serial
        BT.write(Serial.println("No Config data saved."));
        BT.write(Serial.println("The following values must be set: "));
        BT.write(Serial.print("\n\nSSID: \n\tCommand: ssid example-ssid"));
        BT.write(Serial.print("\n\nWifi Password: \n\tCommand: pass example-pass"));
        BT.write(Serial.print("\n\nUTC Offset:  \n\tCommand: UTC +03 \n\t Rules: Must be a valid UTS value from +01 to -12"));
        BT.write(Serial.print("\n\nDST: \n\tCommand: dst 0 \n\tRules: Will only accept 0 or 1"));
        BT.write(Serial.print("\n\nAlarm Time: \n\tCommand: at 13:12 \n\tRules: Will only accept HH:MM format"));
        BT.write(Serial.print("\n\nAlarm On: \n\tCommand: ao 0 \n\tRules: Will only accept 0 or 1"));
        BT.write(Serial.print("\n\nDisplay Brightness: \n\tCommand: db 6 \n\tRules: Will only accept values 1 - 10"));
    }

    ssid = myPrefs.getString(SSID_KEY);
    password = myPrefs.getString(PASS_KEY);
    UtcOffset = myPrefs.getString(UTC_KEY);
    dst = myPrefs.getBool(DST_KEY);
    alarmTime = myPrefs.getString(ALARM_TIME_KEY);
    alarmOn = myPrefs.getBool(ALARM_ON_KEY);
    displayBrightness = myPrefs.getInt(BRIGHTNESS_KEY);

    myPrefs.end();
}

// ***************************************************************************
void setup()
{
    Serial.begin(115200);

    pinMode(PIN_BLUE_LED, OUTPUT);

    // init Bluetooth with a device name
    BT.begin("Pebblebs");

    // 4-DIGIT LED setup. brightness=0 (dim), 7=max
    tm.setBrightness(7);
    // clear display
    tm.clear();
}

// ***************************************************************************
void setSSID() {}

void setPass() {}

void setDST() {}

void setAlarmTime() {}

void setAlarmOn() {}

void setBrightness(int level)
{
    if (level < 0)
        level = 0;
    if (level > 7)
        level = 7;

    // 4-DIGIT LED setup. brightness=0 (dim), 7=max
    tm.setBrightness(level);
}

// apply UTC offset and DST
String setLocalTimeOffset(struct tm timeinfo)
{
    int offsetHours = UtcOffset.toInt();
    if (dst)
        offsetHours += 1;
    time_t rawTime = mktime(&timeinfo) + (offsetHours * 3600);
    struct tm *local = localtime(&rawTime);

    char buffer[6];
    strftime(buffer, sizeof(buffer), "%H:%M", local);
    return String(buffer);
}

void fetchTime()
{
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo))
    {
        Serial.println("Failed to obtain time");
        currentTime = "----";
        return;
    }
    currentTime = setLocalTimeOffset(timeinfo);
}

void updateDisplay()
{
    static unsigned long lastToggle = 0;
    static bool colon = false;
    unsigned long now = millis();

    if (now - lastToggle >= 1000)
    {
        colon = !colon;
        lastToggle = now;
    }

    int displayTime = currentTime.substring(0, 2).toInt() * 100 + currentTime.substring(3, 5).toInt();
    tm.showNumberDecEx(displayTime, colon ? 0b01000000 : 0, true);
}

// alarm handler
void checkAlarm()
{
    if (!alarmOn)
        return;
    if (currentTime == alarmTime)
    {
        digitalWrite(PIN_BLUE_LED, millis() / 500 % 2); // flash every 500ms
    }
    else
    {
        digitalWrite(PIN_BLUE_LED, LOW);
    }
}

// ***************************************************************************
void loop()
{
    if (BT.available() && setUp)
    {
        setUp = false;
        Serial.print("Setting Up.... ");
        getValuesFromFlash();
    }
    else
    {
        Serial.println("Running");
        delay(2000);
    }

    // // echo serial console to Bluetooth client...
    // if ( Serial.available() )
    //     BT.write(Serial.read());

    // // echo data from Bluetooth client to serial console...
    // if ( BT.available() )
    //     Serial.write(BT.read());

    fetchTime();
    updateDisplay();
    checkAlarm();
}
