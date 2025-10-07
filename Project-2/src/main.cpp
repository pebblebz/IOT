#include <Arduino.h>
#include <BluetoothSerial.h>

// Bluetooth serial connection
BluetoothSerial BT;
void setup() {
Serial.begin(115200);
// init Bluetooth with a device name
BT.begin("Pebblebs");
}
void loop() {
// echo serial console to Bluetooth client...
if ( Serial.available() )
BT.write(Serial.read());
// echo data from Bluetooth client to serial console...
if ( BT.available() )
Serial.write(BT.read());
}
