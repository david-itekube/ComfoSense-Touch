#ifndef DATE_I18N_H
#define DATE_I18N_H

#include <ctime>
#include <cstdio>
#include <cstring>

#ifndef DATE_LANG
#define DATE_LANG "fr"
#endif

static inline void formatLocalizedDate(const struct tm* timeinfo, char* out, size_t out_sz) {
    struct LangTable {
        const char* code;
        const char* days[7];
        const char* months[12];
    };

    // ASCII-only strings to match defaultsmall_1 font glyph range (32..126)
    static const LangTable tables[] = {
        { "fr", {"Dim","Lun","Mar","Mer","Jeu","Ven","Sam"}, {"Jan","Fev","Mar","Avr","Mai","Jun","Jul","Aou","Sep","Oct","Nov","Dec"} },
        { "en", {"Sun","Mon","Tue","Wed","Thu","Fri","Sat"}, {"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"} },
        { "nl", {"Zo","Ma","Di","Wo","Do","Vr","Za"},       {"Jan","Feb","Mrt","Apr","Mei","Jun","Jul","Aug","Sep","Okt","Nov","Dec"} },
        { "de", {"So","Mo","Di","Mi","Do","Fr","Sa"},       {"Jan","Feb","Mrz","Apr","Mai","Jun","Jul","Aug","Sep","Okt","Nov","Dez"} },
        { "es", {"Dom","Lun","Mar","Mie","Jue","Vie","Sab"}, {"Ene","Feb","Mar","Abr","May","Jun","Jul","Ago","Sep","Oct","Nov","Dic"} },
        { "it", {"Dom","Lun","Mar","Mer","Gio","Ven","Sab"}, {"Gen","Feb","Mar","Apr","Mag","Giu","Lug","Ago","Set","Ott","Nov","Dic"} }
    };

    const LangTable* selected = &tables[1]; // default: "en"
    for (size_t i = 0; i < sizeof(tables) / sizeof(tables[0]); i++) {
        if (std::strcmp(DATE_LANG, tables[i].code) == 0) {
            selected = &tables[i];
            break;
        }
    }

    int wday = (timeinfo->tm_wday >= 0 && timeinfo->tm_wday < 7) ? timeinfo->tm_wday : 0;
    int mon  = (timeinfo->tm_mon >= 0 && timeinfo->tm_mon < 12) ? timeinfo->tm_mon : 0;
    std::snprintf(out, out_sz, "%s %02d %s", selected->days[wday], timeinfo->tm_mday, selected->months[mon]);
}

static inline void formatLocalizedFilterText(int days, char* out, size_t out_sz) {
    struct FilterLang {
        const char* code;
        const char* word;
        const char* unit;
    };
    static const FilterLang langs[] = {
        { "fr", "Filtre", "j" },
        { "en", "Filter", "d" },
        { "nl", "Filter", "d" },
        { "de", "Filter", "T" },
        { "es", "Filtro", "d" },
        { "it", "Filtro", "g" }
    };
    const FilterLang* sel = &langs[0];
    for (size_t i = 0; i < sizeof(langs) / sizeof(langs[0]); i++) {
        if (std::strcmp(DATE_LANG, langs[i].code) == 0) {
            sel = &langs[i];
            break;
        }
    }
    std::snprintf(out, out_sz, "%s\n%d %s", sel->word, days, sel->unit);
}

enum UiTextKey {
    UI_SETTINGS = 0,
    UI_SENSORS,
    UI_HOME,
    UI_TEMPERATURES,
    UI_HUMIDITY,
    UI_FANS,
    UI_ENERGY
};

static inline const char* uiText(UiTextKey key) {
    struct UiLang { const char* code; const char* t[7]; };
    static const UiLang langs[] = {
        { "fr", { "REGLAGES", "CAPTEURS", "ACCUEIL", "TEMPERATURES", "HUMIDITE", "VENTILATEURS", "ENERGIE & ETAT" } },
        { "en", { "SETTINGS", "SENSORS",  "HOME",    "TEMPERATURES", "HUMIDITY", "FANS",         "ENERGY & STATE" } },
        { "nl", { "INSTELL.", "SENSOREN", "HOME",    "TEMPERATUREN", "VOCHTIGH.", "VENTILATOREN","ENERGIE & STAAT" } },
        { "de", { "EINSTELL.", "SENSOREN","START",   "TEMPERATUREN", "FEUCHTE",  "LUEFTER",      "ENERGIE & STATUS" } },
        { "es", { "AJUSTES",  "SENSORES", "INICIO",  "TEMPERATURAS", "HUMEDAD",  "VENTILADORES", "ENERGIA & ESTADO" } },
        { "it", { "IMPOST.",  "SENSORI",  "HOME",    "TEMPERATURE",  "UMIDITA",  "VENTOLE",      "ENERGIA & STATO" } }
    };
    const UiLang* sel = &langs[0];
    for (size_t i = 0; i < sizeof(langs) / sizeof(langs[0]); i++) {
        if (std::strcmp(DATE_LANG, langs[i].code) == 0) {
            sel = &langs[i];
            break;
        }
    }
    return (key >= 0 && key < 7) ? sel->t[key] : "";
}

#endif // DATE_I18N_H
