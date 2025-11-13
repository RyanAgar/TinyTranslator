// ======================================================
// storage.ino — Favorite Languages (SD Card Storage)
// ======================================================
//
// File saved on SD:
//     /fav_langs.txt
//
// Format:
// zh
// ja
// ko
//
// Up to 3 saved entries.
// ======================================================

#include <SD.h>

extern String favLangs[3];
extern int favCount;

// SD file name
#define LANG_FILE "/fav_langs.txt"

// ======================================================
// LOAD SAVED LANGUAGES FROM SD
// ======================================================
void loadSavedLanguages() {
    favCount = 0;

    if (!SD.begin()) {
        // No SD card — continue with empty list
        return;
    }

    if (!SD.exists(LANG_FILE)) {
        // No file yet
        return;
    }

    File f = SD.open(LANG_FILE, FILE_READ);
    if (!f) return;

    while (f.available() && favCount < 3) {
        String line = f.readStringUntil('\n');
        line.trim();
        if (line.length() > 0) {
            favLangs[favCount++] = line;
        }
    }

    f.close();
}

// ======================================================
// SAVE FAVORITES TO SD
// ======================================================
void saveSavedLanguages() {
    if (!SD.begin()) return;

    SD.remove(LANG_FILE);

    File f = SD.open(LANG_FILE, FILE_WRITE);
    if (!f) return;

    for (int i = 0; i < favCount; i++) {
        f.println(favLangs[i]);
    }

    f.close();
}

// ======================================================
// ADD NEW LANGUAGE TO FAVORITES
// returns true if added
// ======================================================
bool addFavoriteLanguage(String code) {
    // Already in list?
    for (int i = 0; i < favCount; i++) {
        if (favLangs[i] == code) {
            return false;  // duplicate
        }
    }

    // List full?
    if (favCount >= 3) {
        return false; 
    }

    favLangs[favCount++] = code;

    saveSavedLanguages();
    return true;
}

// ======================================================
// REMOVE FAVORITE LANGUAGE (by index)
// ======================================================
bool removeFavoriteLanguage(int index) {
    if (index < 0 || index >= favCount) return false;

    // Shift left
    for (int i = index; i < favCount - 1; i++) {
        favLangs[i] = favLangs[i + 1];
    }

    favCount--;

    saveSavedLanguages();
    return true;
}

// ======================================================
// CODE → HUMAN READABLE NAME (e.g., "zh" → "Chinese (zh)")
// main.ino already has the big language list
// This function copies the name lookup logic.
// ==========