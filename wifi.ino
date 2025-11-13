// ======================================================
// wifi.ino — WiFi + Server API Communication
// ======================================================

#include <WiFi101.h>       // TinyScreen+ WiFi board uses WiFi101
#include <ArduinoHttpClient.h>

extern TinyScreen display;
extern void displayMode(String msg);

// Replace with your WiFi credentials
char ssid[] = "Galaxy";
char pass[] = "warmachine67";

WiFiClient wifiClient;
HttpClient httpClient = HttpClient(wifiClient, "192.168.167.13", 5000);  
// UPDATE IP ("xxx") TO YOUR PC’S LAN IP

// ======================================================
// INITIALIZE WIFI
// ======================================================
void initWiFi() {
    displayMode("Connecting...");

    // Required for TinyScreen+ WiFi TinyShield
    WiFi.setPins(8, 2, A3, -1);

    WiFi.begin(ssid, pass);
    int attempts = 0;

    while (WiFi.status() != WL_CONNECTED && attempts < 15) {
        delay(300);
        attempts++;
    }

    if (WiFi.status() == WL_CONNECTED) {
        displayMode("WiFi OK");
    } else {
        displayMode("WiFi FAIL");
    }
}

void disconnectWiFi() {
    WiFi.disconnect();
    displayMode("WiFi Off");
}

// ======================================================
// START RECORDING — POST /start_record
// ======================================================
bool sendStartRecord() {
    httpClient.beginRequest();
    httpClient.post("/start_record");
    httpClient.sendHeader("Content-Length", 0);
    httpClient.endRequest();

    int status = httpClient.responseStatusCode();
    return (status == 200);
}

// ======================================================
// STOP RECORD — POST /stop_record
// Returns: text + detected language
// ======================================================
bool sendStopRecord(String &outText, String &outLang) {
    httpClient.beginRequest();
    httpClient.post("/stop_record");
    httpClient.sendHeader("Content-Length", 0);
    httpClient.endRequest();

    int status = httpClient.responseStatusCode();
    if (status != 200) {
        outText = "";
        outLang = "";
        return false;
    }

    // Correct method call
    String response = httpClient.responseBody();

    // Parse JSON manually
    outText = extractJsonValue(response, "source_text");
    outLang = extractJsonValue(response, "source_language");

    return (outText.length() > 0);
}

// ======================================================
// Simple JSON extraction helper
// (Assumes {"key":"value"} format, not full JSON parsing)
// ======================================================
String extractJsonValue(String json, String key) {
    String search = "\"" + key + "\":";
    int idx = json.indexOf(search);
    if (idx == -1) return "";

    idx += search.length();

    // skip spaces and quotes
    while (idx < json.length() && (json[idx] == ' ' || json[idx] == '"')) {
        idx++;
    }

    // read until comma, quote, or closing brace
    String value = "";
    while (idx < json.length() && json[idx] != '"' && json[idx] != ',' && json[idx] != '}') {
        value += json[idx];
        idx++;
    }

    value.replace("\"", "");
    value.trim();
    return value;
}

// ======================================================
// TRANSLATE + TTS — POST /translate_and_tts
// Returns: translated text + audio filename
// ======================================================
bool sendTranslateAndTTS(String text, String target, String &translatedText, String &audioFile) {
    String postData = "text=" + urlencode(text) + "&target_language=" + urlencode(target);

    httpClient.beginRequest();
    httpClient.post("/translate_and_tts");
    httpClient.sendHeader("Content-Type", "application/x-www-form-urlencoded");
    httpClient.sendHeader("Content-Length", postData.length());
    httpClient.beginBody();
    httpClient.print(postData);
    httpClient.endRequest();

    int status = httpClient.responseStatusCode();
    if (status != 200) {
        translatedText = "";
        audioFile = "";
        return false;
    }

    String response = httpClient.responseBody();
    translatedText = extractJsonValue(response, "translated_text");
    audioFile      = extractJsonValue(response, "audio_file");

    return (translatedText.length() > 0 && audioFile.length() > 0);
}

// ======================================================
// DOWNLOAD AUDIO FILE — GET /get_audio/<name>
// Stores WAV into a dynamic buffer
// ======================================================
bool downloadAudio(String filename, uint8_t **buffer, size_t &bufSize) {
    String path = "/get_audio/" + filename;

    httpClient.get(path);

    int status = httpClient.responseStatusCode();
    if (status != 200) return false;

    bufSize = httpClient.contentLength();
    if (bufSize <= 0) return false;

    *buffer = (uint8_t*) malloc(bufSize);
    if (!(*buffer)) return false;

    size_t i = 0;
    while (httpClient.available()) {
        (*buffer)[i++] = httpClient.read();
    }

    return true;
}

// ======================================================
// URL encoding helper
// ======================================================
String urlencode(String s) {
    String out = "";
    char bufHex[4];
    for (int i = 0; i < s.length(); i++) {
        char c = s.charAt(i);
        if (isalnum(c)) {
            out += c;
        } else {
            sprintf(bufHex, "%%%02X", c);
            out += bufHex;
        }
    }
    return out;
}