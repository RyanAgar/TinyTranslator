// ======================================================
// languages.ino — Master Language List
// ======================================================

#include <Arduino.h>

// ===== MASTER LIST OF LANGUAGES =====
LangItem languages[] = {
    {"en", "English"},
    {"zh", "Chinese"},
    {"ms", "Malay"},
    {"ja", "Japanese"},
    {"ko", "Korean"},
    {"fr", "French"},
    {"de", "German"},
    {"it", "Italian"},
    {"es", "Spanish"}
};

int LANG_TOTAL = sizeof(languages) / sizeof(languages[0]);

// ======================================================
// Convert "zh" → "Chinese"
// ======================================================
String codeToName(String code) {
    for (int i = 0; i < LANG_TOTAL; i++) {
        if (languages[i].code == code)
            return languages[i].name;
    }
    return "Unknown";
}