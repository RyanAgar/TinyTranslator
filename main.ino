// ======================================================
// main.ino  — MAIN CONTROLLER
// ======================================================

#include <Arduino.h>
#include <TinyScreen.h>
#include <SPI.h>
#include <SD.h>

// ===== DISPLAY OBJECT FOR TINYSCREEN+ =====
TinyScreen display = TinyScreen(TinyScreenPlus);  // auto-detect TinyScreen+

// ===== LANG STRUCT =====
struct LangItem { String code; String name; };

// ===== EXTERN FROM OTHER FILES =====
extern LangItem languages[];
extern int LANG_TOTAL;

extern void enterFavoriteSelectionMenu();
extern void menuShortPress();
extern void menuLongPress();

extern void displayMode(String m);
extern void displayRecording();
extern void displayText(String src, String tgt, String text);

// WiFi
void initWiFi();
void disconnectWiFi();
bool sendStartRecord();
bool sendStopRecord(String &outText, String &outLang);
bool sendTranslateAndTTS(String text, String target, String &translatedText, String &audioFile);
bool downloadAudio(String filename, uint8_t **buffer, size_t &len);

// Bluetooth
void initBluetooth();
void stopBluetooth();

// Motion
void initMotionSensor();
int detectOrientation();
bool detectShake();

// Audio
bool playAudio(uint8_t *buffer, size_t len);

// ======================================================
// GLOBALS
// ======================================================

#define BUTTON_PIN 3   // TinyScreen+ button (correct pin)

unsigned long pressStart = 0;
bool isHolding = false;

bool useWiFi = true;

String favLangs[3];
int favCount = 0;

String targetLang = "zh";   // default target

String lastSourceLang = "";
String lastOutputLang = "";
String lastTranslated = "";
String lastAudioFile = "";

uint8_t *audioBuffer = NULL;
size_t audioBufSize = 0;

// ======================================================
// SETUP
// ======================================================
void setup() {

    delay(300);

    display.begin();
    display.setFont(thinPixel7_10ptFontInfo);
    display.on();
    display.setBrightness(15);
    display.clearScreen();

    pinMode(BUTTON_PIN, INPUT_PULLUP);

    SD.begin();

    initMotionSensor();
    initWiFi();
    useWiFi = true;

    displayMode("WiFi Ready");
}

// ======================================================
// LOOP
// ======================================================
void loop() {

    bool pressed = (digitalRead(BUTTON_PIN) == LOW);

    if (pressed && !isHolding) {
        isHolding = true;
        pressStart = millis();
    }

    if (!pressed && isHolding) {
        unsigned long diff = millis() - pressStart;

        if (diff > 1200) {
            // long hold released → stop recording
            handleStopRecording();
        }
        else if (diff > 80) {
            // short press → open language menu
            enterFavoriteSelectionMenu();
        }

        isHolding = false;
    }

    if (pressed && isHolding) {
        // holding long → record
        if (millis() - pressStart > 1200) {
            handleLongHold();
        }
    }

    // motion events
    if (detectShake()) {
        if (audioBuffer && audioBufSize > 0)
            playAudio(audioBuffer, audioBufSize);
    }

    int orient = detectOrientation();
    if (orient == 1) {
        if (audioBuffer && audioBufSize > 0)
            playAudio(audioBuffer, audioBufSize);
    }
    else if (orient == 0) {
        displayText(lastSourceLang, lastOutputLang, lastTranslated);
    }
}

// ======================================================
// LONG HOLD → start recording
// ======================================================
void handleLongHold() {
    displayRecording();
    sendStartRecord();
}

// ======================================================
// RELEASE → stop recording
// ======================================================
void handleStopRecording() {

    String text, srcLang;

    if (!sendStopRecord(text, srcLang)) {
        displayMode("STT ERR");
        return;
    }

    lastSourceLang = srcLang;

    String outText, audioFile;
    if (!sendTranslateAndTTS(text, targetLang, outText, audioFile)) {
        displayMode("TRANS ERR");
        return;
    }

    lastTranslated = outText;
    lastOutputLang = targetLang;
    lastAudioFile = audioFile;

    if (audioBuffer) {
        free(audioBuffer);
        audioBuffer = NULL;
    }

    if (!downloadAudio(audioFile, &audioBuffer, audioBufSize)) {
        displayMode("AUDIO ERR");
        return;
    }

    displayText(lastSourceLang, lastOutputLang, lastTranslated);
}
