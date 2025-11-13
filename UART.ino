// ======================================================
// UART.ino — USB Serial Debug Interface
// ======================================================
//
// Notes:
// - Uses Serial (USB) for debugging.
// - Does NOT use Serial1 (reserved for Bluetooth).
// - Safe to leave connected while running WiFi and Audio.
//
// ======================================================

#include <Arduino.h>

extern TinyScreen display;

// ======================================================
// INITIALIZE UART (USB Serial)
// ======================================================
void initUART() {
    Serial.begin(115200);
    delay(300);

    Serial.println();
    Serial.println("====================================");
    Serial.println(" TinyTranslator — UART Debug Ready  ");
    Serial.println("====================================");
}

// ======================================================
// SIMPLE PRINT HELPERS
// ======================================================
void uartPrint(String s) {
    Serial.print(s);
}

void uartPrintln(String s) {
    Serial.println(s);
}

// ======================================================
// OPTIONAL: PROCESS UART COMMANDS (USB)
// Disabled unless you want advanced features.
// ======================================================
void pollUART() {
    if (!Serial.available()) return;

    String cmd = Serial.readStringUntil('\n');
    cmd.trim();

    // --------------------------------------------
    // Debug commands
    // --------------------------------------------
    if (cmd == "STATUS") {
        Serial.println("[STATUS] Device running");
    }
    else if (cmd == "WIFI") {
        Serial.println("[STATUS] WiFi Mode Active");
    }
    else if (cmd == "BT") {
        Serial.println("[STATUS] Bluetooth Mode Active");
    }
    else if (cmd == "LANG?") {
        extern String targetLang;
        Serial.println("[LANG] Target: " + targetLang);
    }
    else if (cmd == "HELP") {
        Serial.println("Commands:");
        Serial.println("STATUS");
        Serial.println("WIFI");
        Serial.println("BT");
        Serial.println("LANG?");
    }
    else {
        Serial.println("Unknown command. Type HELP.");
    }
}