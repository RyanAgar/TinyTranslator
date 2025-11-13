// ======================================================
// display.ino — Display rendering for TinyScreen+
// ======================================================

#include "TinyScreen.h"

extern TinyScreen display;

// Utility for clearing screen
void clearScreen() {
    display.clearScreen();
}

// ======================================================
// DRAW CENTERED TEXT (one line)
// ======================================================
void drawCentered(String text, int y = 20) {
    int16_t w = text.length() * 6;   // TinyScreen 6px per char
    int16_t x = (96 - w) / 2;
    display.setCursor(x, y);
    display.print(text);
}

// ======================================================
// TEXT WRAPPING FOR TRANSLATIONS
// 96px wide ≈ 16 characters per line
// ======================================================
void drawWrappedText(String text, int startY = 0) {
    int lineLength = 15;    // safe for TinyScreen
    int y = startY;

    for (int i = 0; i < text.length(); i += lineLength) {
        String line = text.substring(i, min(i + lineLength, text.length()));
        display.setCursor(0, y);
        display.print(line);
        y += 10;

        if (y > 60) break;  // avoid overflow
    }
}

// ======================================================
// SCREEN: MODE (WiFi, BT)
// ======================================================
void displayMode(String mode) {
    clearScreen();
    drawCentered(mode, 25);
}

// ======================================================
// SCREEN: CONNECTING / RECORDING
// ======================================================
void displayConnecting() {
    clearScreen();
    drawCentered("Connecting...", 25);
}

void displayRecording() {
    clearScreen();
    drawCentered("Recording...", 25);
}

// ======================================================
// SCREEN: TRANSLATED TEXT
//  - srcLang: "English (en)"
//  - tgtLang: "Chinese (zh)"
//  - text: translated text
// ======================================================
void displayText(String srcLang, String tgtLang, String text) {
    clearScreen();

    // Source
    display.setCursor(0, 0);
    display.print("From: ");
    display.print(srcLang);

    // Target
    display.setCursor(0, 10);
    display.print("To: ");
    display.print(tgtLang);

    // Text (wrapped)
    drawWrappedText(text, 24);
}

// ======================================================
// SCREEN: Selecting Language (from big list)
// ======================================================
void displaySelectingLanguage(String name) {
    clearScreen();
    display.setCursor(0, 10);
    display.print("Select Language:");

    drawCentered(name, 35);
}

// ======================================================
// SCREEN: Saved Languages Menu
// ======================================================
void displaySavedLangsMenu(String lang) {
    clearScreen();
    display.setCursor(0, 10);
    display.print("Saved Languages:");

    drawCentered(lang, 35);
}

// ======================================================
// SCREEN: Add New Language Menu
// ======================================================
void displayAddLanguage(String lang) {
    clearScreen();
    display.setCursor(0, 10);
    display.print("Add Language:");

    drawCentered(lang, 35);
}

// ======================================================
// SCREEN: Remove Language Menu
// ======================================================
void displayRemoveLanguage(String lang) {
    clearScreen();
    display.setCursor(0, 10);
    display.print("Remove:");

    drawCentered(lang, 35);
}