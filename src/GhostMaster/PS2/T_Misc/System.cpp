// System.cpp -- the console's language, and the folder with the texts and voices of that language

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

char language_dir[64] = "";
language_e language = LANGUAGE_UNKNOWN;

/*
================
system_get_language

Returns the language set in the console's menu; English for Japanese and for the languages the game doesn't have.
================
*/
language_e system_get_language()
{
    language_e lang;

    lang = (language_e) sceScfGetLanguage();

    switch (lang) {
        case LANGUAGE_ENGLISH:
        case LANGUAGE_FRENCH:
        case LANGUAGE_SPANISH:
        case LANGUAGE_GERMAN:
        case LANGUAGE_ITALIAN:
            break;

        default:
            lang = LANGUAGE_ENGLISH;
            break;
    }

    return lang;
}

/*
================
setup_language

Sets language and language_dir from the console's setting.
================
*/
void setup_language()
{
    language = system_get_language();

    language_dir[0] = 0;

    switch (language) {
        case LANGUAGE_ENGLISH:
            strcpy(language_dir, "ENGLISH\\");
            break;

        case LANGUAGE_FRENCH:
            strcpy(language_dir, "FRENCH\\");
            break;

        case LANGUAGE_SPANISH:
            strcpy(language_dir, "SPANISH\\");
            break;

        case LANGUAGE_GERMAN:
            strcpy(language_dir, "GERMAN\\");
            break;

        case LANGUAGE_ITALIAN:
            strcpy(language_dir, "ITALIAN\\");
            break;
    }
}
