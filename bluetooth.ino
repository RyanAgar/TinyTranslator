// ======================================================
// bluetooth.ino — Bluetooth Mode Handling
// ======================================================
//
// This file implements a SAFE minimal Bluetooth interface.
// It only initializes or disables the BLE module.
//
// We DO NOT send audio or translation data over BLE.
// BLE is only used as a communication fallback mode.
//
// ======================================================

#include <Arduino.h>

extern TinyScreen display;
void displayMode(String msg);

// ------------------------------------------------------
// UART pins for BLE module
// Adjust if needed for your shield
// ------------------------------------------------------
#define BT_RX 0   // RX pin (from BLE TX)
#define BT_TX 1   // TX pin (to BLE RX)

HardwareSerial &BTSerial = Serial1;

// ======================================================
// ENABLE BLUETOOTH MODE
// ======================================================
void initBluetooth() {
    // Initialize BLE UART
    BTSerial.begin(9600);

    // Send initialization AT commands if needed
    BTSerial.println("AT");
    delay(200);
    BTSerial.println("AT+NAME=TinyTranslator");
    delay(200);
    BTSerial.println("AT+BAUD4");  // 9600 baud for HM-10 style modules

    displayMode("BT Ready");
}

// ======================================================
// DISABLE / SHUT DOWN BLUETOOTH
// ======================================================
void stopBluetooth() {
    BTSerial.end();
    displayMode("BT Off");
}

// ======================================================
// OPTIONAL: CHECK FOR BT MESSAGES (not needed now)
// Call this from loop() IF you want to process incoming BLE text.
//
// Disabled by default.
// ======================================================
void pollBluetooth() {
    if (BTSerial.available()) {
        String incoming = BTSerial.readStringUntil('\n');
        incoming.trim();

        // Debug print to TinyScreen if needed
        // displayMode("BT: " + incoming);
    }
}