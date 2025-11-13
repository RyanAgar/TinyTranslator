// ======================================================
// menu.ino — Language Selection Menus
// ======================================================

// struct LangItem defined in main.ino
extern LangItem languages[];
extern int LANG_TOTAL;

extern String favLangs[3];
extern int favCount;
extern String targetLang;

// display functions from display.ino
void displaySavedLangsMenu(String name);
void displayAddLanguage(String label);
void displayRemoveLanguage(String name);

// storage functions from storage.ino
bool addFavoriteLanguage(String code);
bool removeFavoriteLanguage(int index);
String codeToName(String code);

// ======================================================
// MENU STATE MACHINE
// ======================================================
enum MenuState {
    MENU_IDLE,
    MENU_SELECT_FAVORITE,   // choose existing favorite
    MENU_ADD_LANGUAGE,      // add new language
    MENU_REMOVE_LANGUAGE    // delete from favorites
};

MenuState menuState = MENU_IDLE;
int menuIndex = 0;

// ======================================================
// ENTER FAVORITES MENU
// ======================================================
void enterFavoriteSelectionMenu() {

    if (favCount == 0) {
        // No saved languages → go to add menu
        enterAddLanguageMenu();
        return;
    }

    menuState = MENU_SELECT_FAVORITE;
    menuIndex = 0;

    String code = favLangs[0];
    displaySavedLangsMenu(codeToName(code));
}

// ======================================================
// ENTER ADD LANGUAGE MENU
// ======================================================
void enterAddLanguageMenu() {

    menuState = MENU_ADD_LANGUAGE;
    menuIndex = 0;

    String label = languages[0].name + " (" + languages[0].code + ")";
    displayAddLanguage(label);
}

// ======================================================
// ENTER REMOVE FAVORITE MENU
// ======================================================
void enterRemoveLanguageMenu() {

    if (favCount == 0) {
        menuState = MENU_IDLE;
        return;
    }

    menuState = MENU_REMOVE_LANGUAGE;
    menuIndex = 0;

    displayRemoveLanguage(codeToName(favLangs[menuIndex]));
}

// ======================================================
// HANDLE SHORT PRESS (NEXT ITEM)
// ======================================================
void menuShortPress() {

    if (menuState == MENU_IDLE) return;

    menuIndex++;

    switch (menuState) {

    case MENU_SELECT_FAVORITE:
        if (menuIndex >= favCount) menuIndex = 0;
        displaySavedLangsMenu(codeToName(favLangs[menuIndex]));
        break;

    case MENU_ADD_LANGUAGE:
        if (menuIndex >= LANG_TOTAL) menuIndex = 0;
        displayAddLanguage(languages[menuIndex].name + " (" + languages[menuIndex].code + ")");
        break;

    case MENU_REMOVE_LANGUAGE:
        if (menuIndex >= favCount) menuIndex = 0;
        displayRemoveLanguage(codeToName(favLangs[menuIndex]));
        break;

    default:
        break;
    }
}

// ======================================================
// HANDLE LONG PRESS (SELECT / CONFIRM)
// ======================================================
void menuLongPress() {

    if (menuState == MENU_IDLE) return;

    switch (menuState) {

    // --------------------------------------------
    // SELECT TARGET LANGUAGE
    // --------------------------------------------
    case MENU_SELECT_FAVORITE:
        targetLang = favLangs[menuIndex];
        menuState = MENU_IDLE;
        return;

    // --------------------------------------------
    // ADD NEW FAVORITE
    // --------------------------------------------
    case MENU_ADD_LANGUAGE: {

        if (favCount >= 3) {
            // must remove one first
            enterRemoveLanguageMenu();
            return;
        }

        String code = languages[menuIndex].code;
        addFavoriteLanguage(code);

        enterFavoriteSelectionMenu();
        return;
    }

    // --------------------------------------------
    // REMOVE FAVORITE
    // --------------------------------------------
    case MENU_REMOVE_LANGUAGE:

        removeFavoriteLanguage(menuIndex);

        if (favCount == 0) {
            enterAddLanguageMenu();
            return;
        }

        if (menuIndex >= favCount) menuIndex = 0;

        displayRemoveLanguage(codeToName(favLangs[menuIndex]));
        return;

    default:
        break;
    }
}

// ======================================================
// EXIT MENU SYSTEM
// ======================================================
void exitMenu() {
    menuState = MENU_IDLE;
}
