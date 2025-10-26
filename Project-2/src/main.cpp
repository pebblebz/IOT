// COMP-10184 - Mohawk College
// IoT Project - Alarm Clock
//
// DESCRIBE PROGRAM
//
// @author Fiona Wilson
// @id 000877910
//
// @author Phaedra Buzek
// @id 000907515
//
// Fiona and Phaedra created this work and have not shared it with anyone else.

#include <Arduino.h>
#include <Preferences.h>
#include <BluetoothSerial.h>
#include <TM1637Display.h>
#include <Wire.h>
#include <WiFi.h>
#include "time.h"

// ***************************************************************************
// GPIO definitions
#define PIN_CLK 33 // CLK pin connection to the display
#define PIN_DIO 25 // DIO pin connection to the display

#define PIN_BLUE_LED 2

// ***************************************************************************
// Preferences constants

// Preferences write mode
#define RW_MODE false
// Preferences read mode
#define RO_MODE true
// Preference name
#define PREF_NAME "myPrefs"

// Preference key constants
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

// Loading segment to show while connecting to WiFi
const uint8_t loadingSegment[] = {
    0b01000000, // -
    0b01000000, // -
    0b01000000, // -
    0b01000000, // -
};

// ***************************************************************************
// Global Variables
// UTC offsets supported in this program.
String availableUtcOffsets[] = {"+00", "+01", "+02", "+03", "+03:30", "+04", "+04:30", "+05", "+05:30", "+05:45", "+06", "+06:30", "+06:30", "+07", "+08", "+08:45", "+09", "+09:30", "+10", "+10:30", "+11", "+12", "+12:45", "+13", "+13:45", "+14", "-01", "-02", "-02:30", "-03", "-03:30", "-04", "-04:30", "-05", "-06", "-07", "-08", "-09", "-09:30", "-10", "-11", "-12"};

// Bluetooth
BluetoothSerial BT;
// Preference
Preferences myPrefs;
// Has the program done set up
bool setUp = true;

// Does the wifi need to be reconnected with new values
bool wifiCredentialsChanged;

String ssid, password, utcOffset, alarmTime, currentTime;
bool dst, alarmOn;
int displayBrightness;

// ***************************************************************************
// Wi-Fi and NTP
const char *ntpServer = "1.ca.pool.ntp.org";
unsigned long lastDisplayUpdate = 0;
unsigned long lastTimeSync = 0;
bool colonState = false;

// ***********************************************
// Sends the command info to the BT Terminal.
// Gives an example command and rles if relevant.
//
void sendCommandInstructions()
{
    // Send command info to bluetooth serial
    if (BT.connected())
    {

        BT.print("\nFor set up here are the commands: ");
        BT.print("\n\nSSID: \nCommand: ssid example-ssid");
        BT.print("\n\nWifi Password: \nCommand: pass example-pass");
        BT.print("\n\nUTC Offset:  \nCommand: utc +03 \nMust be a valid UTC value from +01 to -12");
        BT.print("\n\nDST: \nCommand: dst 0 \nWill only accept 0 or 1");
        BT.print("\n\nAlarm Time: \nCommand: at 13:12 \nWill only accept HH:MM format");
        BT.print("\n\nAlarm On: \nCommand: ao 0 \nWill only accept 0 or 1");
        BT.print("\n\nDisplay Brightness: \nCommand: db 6 \nWill only accept values 0 - 7");
    }
    else
    {
        Serial.println("Couldn't send commands");
    }
}

// ***********************************************
// Connects to WiFi using stored credentials.
void connectWiFi()
{
    tm.setSegments(loadingSegment); // show ---- while connecting
    WiFi.begin(ssid, password);
    Serial.print("Connecting to WiFi");

    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 15000)
    {
        Serial.print(".");
    }

    if (WiFi.status() == WL_CONNECTED)
    {
        Serial.println("WiFi connected");
    }
    else
    {
        Serial.println("WiFi failed");
        tm.setSegments(loadingSegment); // stay ---- if failed
    }
}

// ***********************************************
// Checks to see if the preferences have been initialized. If not create blank values in the necessary preferences.
//
// Always read the values from flash -> Send the command instructions. -> Show the user the current values.
//
void getValuesFromFlash()
{

    myPrefs.begin(PREF_NAME, RO_MODE);
    bool initialized = myPrefs.isKey("init");

    // Check to see if preferences have been initialized
    if (!initialized)
    {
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
    }

    Serial.println("Getting values from preferences: \n");

    ssid = myPrefs.getString(SSID_KEY);
    password = myPrefs.getString(PASS_KEY);
    utcOffset = myPrefs.getString(UTC_KEY);
    dst = myPrefs.getBool(DST_KEY);
    alarmTime = myPrefs.getString(ALARM_TIME_KEY);
    alarmOn = myPrefs.getBool(ALARM_ON_KEY);
    displayBrightness = myPrefs.getInt(BRIGHTNESS_KEY);

    sendCommandInstructions();

    BT.println("\nCurent Values:\n");
    if (BT.connected())
    {
        BT.println("SSID: " + ssid);
        BT.println("Password: " + password);
        BT.println("UTC Offset: " + utcOffset);
        BT.println("DST: " + String(dst));
        BT.println("Alarm Time: " + alarmTime);
        BT.println("Alarm On: " + String(alarmOn));
        BT.println("Brightness: " + String(displayBrightness));
    }

    myPrefs.end();

    tm.setBrightness(displayBrightness);
    connectWiFi();
}

// ***********************************************
// Sets a bool String in preferences.
// Starts the pref in write mode, set the value, and end preferences.
//
// @param key The key for the value being set in preferences
// @param value The value to set
void setKeyValuePair(const char *key, String value)
{
    myPrefs.begin(PREF_NAME, RW_MODE);
    myPrefs.putString(key, value);
    myPrefs.end();
}

// ***********************************************
// Sets a bool value in preferences.
// Starts the pref in write mode, set the value, and end preferences.
//
// @param key The key for the value being set in preferences
// @param value The value to set
void setKeyValuePair(const char *key, bool value)
{
    myPrefs.begin(PREF_NAME, RW_MODE);
    myPrefs.putBool(key, value);
    myPrefs.end();
}

// ***********************************************
// Sets an integer value in preferences.
// Starts the pref in write mode, set the value, and end preferences.
//
// @param key The key for the value being set in preferences
// @param value The value to set
void setKeyValuePair(const char *key, int value)
{
    myPrefs.begin(PREF_NAME, RW_MODE);
    myPrefs.putInt(key, value);
    myPrefs.end();
}

// ***********************************************
// The template to set the preferences value.
//
// Helps condense the code a bit.
//
// @param T
template <typename T>
void setPrefValue(char *key, T value) { setKeyValuePair(key, value); }

// ***********************************************
// Set the ssid value and set the new value in preferences.
//
// Allows any string value.
//
// If an incorrect value is sent. Send Error/Success message over BT Serial
//
// @param command The value the user puts after the command
void setSSID(String command)
{
    command.trim();
    ssid = command;
    setPrefValue(SSID_KEY, ssid);

    BT.println("Successfully set SSID.");
    wifiCredentialsChanged = true;
    Serial.println(ssid);
}

// ***********************************************
// Set the password value and set the new value in preferences.
//
// Allows any string value.
//
// If an incorrect value is sent. Send Error/Success message over BT Serial
//
// @param command The value the user puts after the command
void setPass(String command)
{
    command.trim();
    password = command;
    setPrefValue(PASS_KEY, password);

    BT.println("Successfully set Password.");
    wifiCredentialsChanged = true;
    Serial.println(password);
}

// ***********************************************
// Set the utc offset value and set the new value in preferences.
//
// Do not allow values unless they are a valid offset.
// Check based on supplied valid utc offsets
//
// If an incorrect value is sent. Send Error/Success message over BT Serial
//
// @param command The value the user puts after the command
void setLocalTimeOffset(String command)
{
    command.trim();
    bool validUtc = false;

    // Check if the value the user sent is in the array of accepted values.
    for (int i = 0; i < sizeof(availableUtcOffsets); i++)
    {
        if (availableUtcOffsets[i] == command)
        {
            validUtc = true;
            break;
        }
    }

    // If a valid utc offset set the values.
    if (validUtc)
    {
        utcOffset = command;
        setPrefValue(UTC_KEY, utcOffset);

        BT.println("Successfully set UTC Offset.");
        Serial.println(utcOffset);
    }
    else
    {
        BT.println("Invalid UTC value. Try again.");
    }
}

// ***********************************************
// Set the dst on value and set the new value in preferences.
//
// Do not allow values unless they follow are 0 or 1
//
// If an incorrect value is sent. Send Error/Success message over BT Serial
//
// @param command The value the user puts after the command
void setDST(String command)
{
    command.trim();
    bool validDst = false;

    // Check for a correct value. 0 -> false, 1 -> true
    if (command == "0" || command == "1")
        validDst = true;

    if (validDst)
    {
        if(command == "0")
            dst = false;
        else if(command == "1")
            dst = true;

        setPrefValue(DST_KEY, dst);

        BT.println("Successfully set DST.");
        Serial.println(dst);
    }
    else
    {
        BT.println("Invalid DST value. Try again.");
    }
}

// ***********************************************
// Set the alarm on value and set the new value in preferences.
//
// Do not allow values unless they follow are 0 or 1
//
// If an incorrect value is sent. Send Error/Success message over BT Serial
//
// @param command The value the user puts after the command
void setAlarmOn(String command)
{
    command.trim();
    bool validAo = false;

    // Check for a correct value. 0 -> false, 1 -> true
    if (command == "0" || command == "1")
        validAo = true;

    if (validAo)
    {
        if(command == "0")
            alarmOn = false;
        else if(command == "1")
            alarmOn = true;
        
        setPrefValue(ALARM_ON_KEY, alarmOn);

        BT.println("Successfully set Alarm ON.");
        Serial.println(alarmOn);
    }
    else
    {
        BT.println("Invalid Alarm On value. Try again.");
    }
}

// ***********************************************
// Set the alarm time value and set the new value in preferences.
//
// Do not allow values unless they follow the HH:MM format.
// HH must be a value from 0-23
// MM must be a value from 0-59
//
// If an incorrect value is sent. Send Error/Success message over BT Serial
//
// @param command The command the user sent. Including at command start.
void setAlarmTime(String command)
{
    String userSent = command.substring(2);
    userSent.trim();
    bool validHour = false;
    bool validMinute = false;
    bool validInput = false;

    // Get HH, MM and semicolon
    String hourValue = userSent.substring(0, 2);
    String semiColon = userSent.substring(2, 3);
    String minuteValue = userSent.substring(3, 5);

    // Confirm the hour is an int between 0-23
    int hour = hourValue.toInt();
    if (hour >= 0 && hour <= 23)
        validHour = true;

    // Confirm the hour is an int between 0-59
    int minute = minuteValue.toInt();
    if (minute >= 0 && minute <= 59)
        validMinute = true;

    // Confirm the total length is 5 chars
    if(userSent.length() == 5)
        validInput = true;  
    
    // If hour and minute is valid and semicolon is in the correct spot -> Set new alarm time
    if (validMinute && validHour && semiColon == ":" && validInput)
    {
        alarmTime = userSent;
        setPrefValue(ALARM_TIME_KEY, alarmTime);

        BT.println("Successfully set Alarm Time Offset.");
        Serial.println(alarmTime);
    }
    else
    {
        BT.println("Invalid Alarm Time value. Try again.");

        if (!validHour)
            BT.println("Not a valid hour value.");

        if (!validMinute)
            BT.println("Not a valid minute value.");
    }
}

// ***********************************************
// Set the display brightness value and set the new value in preferences.
//
// Do not allow values outside the range 1-10.
// If an incorrect value is sent. Send Error/Success message over BT Serial
//
// @param command The value the user puts after the command
void setBrightness(String command)
{
    command.trim();

    bool validDb = false;
    int brightness = command.toInt();

    if (brightness >= 0 && brightness <= 7)
        validDb = true;

    if (validDb)
    {
        displayBrightness = command.toInt();
        setPrefValue(BRIGHTNESS_KEY, displayBrightness);

        // 4-DIGIT LED setup. brightness=0 (dim), 7=max
        tm.setBrightness(displayBrightness);

        BT.println("Successfully set Display Brightness.");
        Serial.println(displayBrightness);
    }
    else
        BT.println("Invalid display brightness value. Try again.");
}

// ***************************************************************************
// apply UTC offset and DST
//
// @param timeinfo The time structure to convert
//
// @return The local time string in HH:MM format
String getLocalTimeString(struct tm timeinfo)
{
    int offsetHours = utcOffset.toInt();
    if (dst)
        offsetHours += 1;
    time_t rawTime = mktime(&timeinfo) + (offsetHours * 3600);
    struct tm *local = localtime(&rawTime);

    char buffer[6];
    strftime(buffer, sizeof(buffer), "%H:%M", local);
    return String(buffer);
}

// ***************************************************************************
// Fetch the current time from NTP server and apply UTC offset and DST
void fetchTime()
{
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo))
    {
        Serial.println("Failed to obtain time");
        currentTime = "----";
        return;
    }
    currentTime = getLocalTimeString(timeinfo);
}

// ***************************************************************************
// Update the 4-digit display every second
void updateDisplay()
{
    if (currentTime.length() != 5)
        return;

    unsigned long now = millis();

    if (now - lastDisplayUpdate >= 1000)
    {
        colonState = !colonState;
        lastDisplayUpdate = now;
    }

    int displayTime = currentTime.substring(0, 2).toInt() * 100 + currentTime.substring(3, 5).toInt();
    tm.showNumberDecEx(displayTime, colonState ? 0b01000000 : 0, true);
}

// ***************************************************************************
// Alarm check
// If alarm is on and current time matches alarm time -> Blink blue LED for 1 minute
void checkAlarm()
{
    static unsigned long alarmStart = 0;

    if (!alarmOn)
    {
        digitalWrite(PIN_BLUE_LED, LOW);
        return;
    }

    if (currentTime == alarmTime)
    {
        if (alarmStart == 0)
            alarmStart = millis();
        if (millis() - alarmStart < 60000)
        {
            digitalWrite(PIN_BLUE_LED, millis() % 1000 < 500 ? HIGH : LOW);
        }
        else
        {
            digitalWrite(PIN_BLUE_LED, LOW);
            alarmStart = 0; // Reset alarmStart after the alarm duration
        }
    }
    else
    {
        alarmStart = 0;
        digitalWrite(PIN_BLUE_LED, LOW);
    }
}


// ***************************************************************************
void setup()
{
    Serial.begin(115200);

    // set GPIO's
    pinMode(PIN_BLUE_LED, OUTPUT);

    // init Bluetooth with a device name
    BT.begin("Pebblebs");

    // 4-DIGIT LED setup. brightness=0 (dim), 7=max
    tm.setBrightness(7);
    // clear display
    tm.clear();
    tm.setSegments(loadingSegment); // show ---- while connecting

    configTime(0, 0, ntpServer);
}


// ***************************************************************************
void loop()
{
    // If this is the first connection get values from flash.
    if (BT.connected() && setUp)
    {
        setUp = false;
        BT.println("Setting Up....");
        getValuesFromFlash();
    }
    // else if (setUp)
    // {
    //     Serial.println("Running");
    //     delay(2000);
    // }

    // Update time every minute
    fetchTime();
    updateDisplay();
    checkAlarm();

    // Listen for commands from the Bluetooth terminal...
    // If a recognized command call set up function
    if (BT.available())
    {

        String userCommand = BT.readString();

        bool ssidComand = userCommand.startsWith("ssid");
        if (ssidComand)
            setSSID(userCommand.substring(4));

        bool passComand = userCommand.startsWith("pass");
        if (passComand)
            setPass(userCommand.substring(4));

        bool utcCommand = userCommand.startsWith("utc");
        if (utcCommand)
            setLocalTimeOffset(userCommand.substring(3));

        bool dstCommand = userCommand.startsWith("dst");
        if (dstCommand)
            setDST(userCommand.substring(3));

        bool atCommand = userCommand.startsWith("at");
        if (atCommand)
            setAlarmTime(userCommand);

        bool aoCommand = userCommand.startsWith("ao");
        if (aoCommand)
            setAlarmOn(userCommand.substring(2));

        bool dbCommand = userCommand.startsWith("db");
        if (dbCommand)
            setBrightness(userCommand.substring(2));
    }

    // If wifi credentials have changed reconnect to wifi.
    if (wifiCredentialsChanged)
    {
        currentTime = "----";
        connectWiFi();
        wifiCredentialsChanged = false;
    }
}
