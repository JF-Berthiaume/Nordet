# Aura EC — Plan A : restructuration, couche de données ECCC, mode nuit réglable

> Note (2026-08-28) : à la demande de J-F, la rédaction s'arrête aux tâches 1–3 ; les incréments suivants sont exécutés directement (voir l'historique git).

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Livrer un firmware Aura qui affiche l'écran actuel (température, ressenti, 7 jours, heures) à partir des données d'Environnement Canada, avec une couche de données isolée et testée sans matériel, et un mode nuit dont les heures et la luminosité sont réglables.

**Architecture:** Le sketch monolithique `weather.ino` devient `src/main.cpp` plus des modules à responsabilité unique. Les modules **purs** (`format`, `ec_parser`, `ec_icons`, `night_mode_rules`) ne dépendent ni d'Arduino ni de LVGL et sont testés sur le PC (`pio test -e native`). Les modules **matériels** (`ec_client`, `app_config`, `main.cpp`) sont vérifiés sur la carte (journal série + photo). Open-Meteo disparaît ; la structure `WeatherData` est le seul contrat entre données et affichage.

**Tech Stack:** PlatformIO 6 (env `cyd` = espressif32/esp32dev/Arduino ; env `native` = gcc + Unity), LVGL 9.2.2, TFT_eSPI 2.5.43, WiFiManager 2.0.17, ArduinoJson 7.4.1, API GeoMet d'ECCC (`api.weather.gc.ca`, HTTPS, JSON).

**Spec:** `docs/superpowers/specs/2026-08-28-aura-ec-refonte-design.md` (incréments 1, 2 et 3 du §9).

## Global Constraints

- Carte : ESP32-2432S028R, écran **portrait 240 × 320**, dalle **normale** (env `cyd`). 320 Ko de RAM sans PSRAM ; partition app 3 Mo (2,20 Mo utilisés au jalon 0).
- Bibliothèques épinglées : ArduinoJson 7.4.1, TFT_eSPI 2.5.43, WiFiManager 2.0.17, XPT2046_Touchscreen `#v1.4` (tag GitHub), lvgl 9.2.2. Ne pas monter de version.
- Source de données : uniquement `https://api.weather.gc.ca/collections/citypageweather-realtime` (décision D1). HTTPS avec `setInsecure()` (D7). Un seul appel par cycle.
- Langues des textes ECCC : `fr` si la langue de l'interface est `LANG_FR`, sinon `en` (D9). Les étiquettes d'interface restent dans les 7 langues de `translations.h`.
- **Jeu de caractères des polices** (`--symbols` des `lv_font_montserrat_latin_*.c`) : `°¿ÉÊÍÓÜßáäçèéíñóöúûü‐→Îàâéèêëîïôöùûüÿç`. Toute nouvelle chaîne affichée doit s'y limiter (pas de `Ç` majuscule, pas de `œ`, pas de lettres turques `ğİıŞş`, pas de guillemets « »). Vérifier avec `python3 tools/extract_unicode_chars.py <fichier>`.
- Mode nuit **conservé** (D4) : assombrissement automatique, réveil de 15 s au toucher, le premier toucher ne passe pas à l'interface.
- Valeur « absente » : `WD_NA` (−999.0f) pour les flottants, `-1` pour les entiers, chaîne vide pour les textes. L'interface affiche « — » ou masque.
- Chaque tâche : `pio test -e native` vert (quand des tests existent) **et** `pio run -e cyd` vert. Tâches matérielles : flasher (`pio run -e cyd -t upload --upload-port /dev/ttyUSB0`, avec `PLATFORMIO_UPLOAD_SPEED=460800`), lire 35 s de journal série, et demander une photo à J-F quand l'écran change.
- Git : `git add` fichier par fichier, jamais `-A`. Messages en français. Trailer `Co-Authored-By: Claude Fable 5 <noreply@anthropic.com>`. Aucun `push` sans l'accord de J-F. Branche de travail : `feat/plan-a-donnees-eccc` créée depuis `feat/platformio`.
- Port série : si `/dev/ttyUSB0` est absent, exécuter `"/mnt/c/Program Files/usbipd-win/usbipd.exe" attach --wsl --busid 1-3`. Lecture de flash (esptool) à 115200 bauds seulement.
- Ordre de sacrifice si un budget casse (§5 du devis) : unité de vent, défilement auto, page Conditions, cote air santé — aucun de ces éléments n'est dans le plan A ; ne rien sacrifier ici.

---

## Structure de fichiers (état visé à la fin du plan A)

```
platformio.ini                 + env native (tests), src_dir = src
include/lv_conf.h              inchangé dans ce plan
src/
  main.cpp                     ex-weather.ino : setup/loop, tactile, Wi-Fi, UI existante (create_ui, réglages, dialogue Ville), ui_refresh(WeatherData)
  format.{h,cpp}               PUR : day_of_week, format_hour, url_encode, parse_iso8601_utc, is_night_period_name, ec_pop_from_text, to_display_temp
  weather_data.h               PUR : struct WeatherData + weather_data_clear
  app_config.{h,cpp}           MATÉRIEL : struct AppConfig + config_load/config_save (Preferences/NVS)
  night_mode_rules.{h,cpp}     PUR : night_mode_is_time(hour, start, end)
  ec/ec_icons.{h,cpp}          PUR : enum AuraIcon + ec_icon_from_code(code, is_night)
  ec/ec_parser.{h,cpp}         PUR (ArduinoJson) : ec_build_filter, ec_parse
  ec/ec_client.{h,cpp}         MATÉRIEL : ec_fetch, ec_search (HTTPS + flux + filtre)
  i18n/translations.h          existant, + 3 étiquettes (mode nuit)
  assets/*.c                   icônes, images, polices (déplacées, inchangées)
tools/extract_unicode_chars.py déplacé
test/
  fixtures/ec_montreal_2026-08-28.json        réel (qc-147), été, sans alerte, émission du soir (commence par une nuit)
  fixtures/ec_nakusp_alerte_2026-08-28.json   réel (bc-38), 1 avertissement jaune qualité de l'air
  fixtures/ec_hiver_synthetique.json          écrit à la main (Tâche 6) : émission du matin, neige, refroidissement éolien, alerte rouge
  test_format/test_main.cpp
  test_ec_icons/test_main.cpp
  test_ec_parser/test_main.cpp
  test_night_mode/test_main.cpp
docs/reference/eccc_icons_*.csv              tables officielles ECCC (déjà copiées)
```

Responsabilités : `main.cpp` ne parle jamais à l'API (il appelle `ec_fetch`) et ne lit jamais NVS (il utilise `cfg`). `ec_parser` ne sait pas d'où vient le JSON. `ui_refresh` ne connaît que `WeatherData`.

---

### Task 1 : Restructurer l'arborescence (`.ino` → `src/main.cpp`), sans changement de comportement

**Files:**
- Move: `aura/weather.ino` → `src/main.cpp` ; `aura/translations.h` → `src/i18n/translations.h` ; `aura/icon_*.c`, `aura/image_*.c`, `aura/lv_font_*.c` → `src/assets/` ; `aura/extract_unicode_chars.py` → `tools/`
- Modify: `platformio.ini` (`src_dir = src`), `src/main.cpp` (include + prototypes)

**Interfaces:**
- Consumes: rien.
- Produces: l'arborescence `src/` que toutes les tâches suivantes supposent.

- [ ] **Step 1 : Créer la branche et déplacer les fichiers**

```bash
git checkout -b feat/plan-a-donnees-eccc feat/platformio
mkdir -p src/i18n src/assets tools
git mv aura/weather.ino src/main.cpp
git mv aura/translations.h src/i18n/translations.h
git mv aura/extract_unicode_chars.py tools/extract_unicode_chars.py
for f in aura/icon_*.c aura/image_*.c aura/lv_font_*.c; do git mv "$f" src/assets/; done
rmdir aura
```

- [ ] **Step 2 : Adapter `platformio.ini`**

Remplacer `src_dir = aura` par `src_dir = src` dans la section `[platformio]`.

- [ ] **Step 3 : Adapter `src/main.cpp` (un `.cpp` n'a plus de prototypes générés)**

Remplacer la ligne `#include "translations.h"` par `#include "i18n/translations.h"`.

Juste après le bloc de prototypes existant (après la ligne `void handle_temp_screen_wakeup_timeout(lv_timer_t *timer);`), ajouter les prototypes des fonctions utilisées avant leur définition :

```cpp
// Prototypes requis en .cpp (l'IDE Arduino les générait pour le .ino)
void do_geocode_query(const char *q);
void apModeCallback(WiFiManager *mgr);
void wifi_splash_screen();
void daily_cb(lv_event_t *e);
void hourly_cb(lv_event_t *e);
void create_location_dialog();
static void reset_confirm_yes_cb(lv_event_t *e);
static void reset_confirm_no_cb(lv_event_t *e);
void populate_results_dropdown();
```

- [ ] **Step 4 : Compiler**

Run: `~/.local/bin/pio run -e cyd 2>&1 | grep -E 'error|RAM:|Flash:|SUCCESS|FAILED'`
Expected: `SUCCESS`, Flash ≈ 69,7 % (± 0,1 %), aucune ligne `error`. Si `error: 'xxx' was not declared`, ajouter le prototype manquant au bloc du Step 3.

- [ ] **Step 5 : Flasher et vérifier le journal série**

Run:
```bash
PLATFORMIO_UPLOAD_SPEED=460800 ~/.local/bin/pio run -e cyd -t upload --upload-port /dev/ttyUSB0 2>&1 | grep -E 'Hash of data|SUCCESS|FAILED'
~/.local/pio-venv/bin/python - <<'PY'
import serial, time
s = serial.Serial('/dev/ttyUSB0', 115200, timeout=1); s.dtr = False; s.rts = False
t0 = time.time(); buf = b''
while time.time() - t0 < 35: buf += s.read(4096)
print(buf.decode('utf-8', 'replace'))
PY
```
Expected: `*wm:AutoConnect: SUCCESS`, `Updated weather from open-meteo: ...`, `Updating time from NTP`. L'écran est identique à celui d'origine (demander confirmation à J-F, pas de photo nécessaire).

- [ ] **Step 6 : Commit**

```bash
git add platformio.ini src/main.cpp src/i18n/translations.h tools/extract_unicode_chars.py src/assets/
git commit -m "Restructure : weather.ino devient src/main.cpp, assets et i18n déplacés

Aucun changement de comportement. Prototypes ajoutés pour la compilation
en .cpp (plus de génération automatique par l'IDE Arduino).

Co-Authored-By: Claude Fable 5 <noreply@anthropic.com>"
```

---

### Task 2 : Environnement de test natif + module `format` (pur)

**Files:**
- Create: `src/format.h`, `src/format.cpp`, `test/test_format/test_main.cpp`
- Modify: `platformio.ini` (env `native`, `build_src_filter`), `src/main.cpp` (retirer `day_of_week`, `hour_of_day`, `urlencode` ; adapter les 3 appels)

**Interfaces:**
- Consumes: `LocalizedStrings`, `Language` de `src/i18n/translations.h`.
- Produces:
  - `int day_of_week(int y, int m, int d);` — 0 = dimanche … 6 = samedi.
  - `void format_hour(int hour, bool use_24h, const LocalizedStrings* s, char* out, size_t n);` — comportement identique à l'ancien `hour_of_day` (24 h : `"07"` ; 12 h : `"7am"`, `"12am"`, `"Noon"`, `"1pm"` ; FR 12 h : `"1h"` ; hors 0–23 : `s->invalid_hour`).
  - `void url_encode(const char* in, char* out, size_t n);` — RFC 3986, non réservés inchangés, le reste en `%XX`.

- [ ] **Step 1 : Ajouter l'env `native` à `platformio.ini`**

Ajouter à la fin du fichier :

```ini
[env:native]
; Tests sur le PC (gcc). Ne compile que les modules purs listés ici.
platform = native
test_framework = unity
build_flags = -std=gnu++17 -DNATIVE_TEST -I src
build_src_filter = +<format.cpp>
lib_deps = bblanchon/ArduinoJson@7.4.1
```

Et dans `[env:cyd]`, ajouter explicitement `build_src_filter = +<*> -<.git/>` (pour que le filtre de `native` ne s'applique pas à la carte — les sections `[env:xxx]` n'héritent que de `[env]`, qui ne définit pas de filtre).

- [ ] **Step 2 : Écrire les tests (qui échouent)**

`test/test_format/test_main.cpp` :

```cpp
#include <unity.h>
#include <string.h>
#include "format.h"
#include "i18n/translations.h"

void setUp() {}
void tearDown() {}

// day_of_week : 0 = dimanche
void test_day_of_week_known_dates() {
  TEST_ASSERT_EQUAL_INT(5, day_of_week(2026, 8, 28));  // vendredi
  TEST_ASSERT_EQUAL_INT(0, day_of_week(2026, 8, 30));  // dimanche
  TEST_ASSERT_EQUAL_INT(4, day_of_week(2026, 1, 1));   // jeudi
  TEST_ASSERT_EQUAL_INT(1, day_of_week(2024, 2, 26));  // lundi (année bissextile)
}

void test_format_hour_24h() {
  char b[8];
  format_hour(7, true, get_strings(LANG_EN), b, sizeof b);  TEST_ASSERT_EQUAL_STRING("07", b);
  format_hour(13, true, get_strings(LANG_EN), b, sizeof b); TEST_ASSERT_EQUAL_STRING("13", b);
  format_hour(0, true, get_strings(LANG_FR), b, sizeof b);  TEST_ASSERT_EQUAL_STRING("00", b);
}

void test_format_hour_12h_english() {
  char b[8];
  const LocalizedStrings* en = get_strings(LANG_EN);
  format_hour(0, false, en, b, sizeof b);  TEST_ASSERT_EQUAL_STRING("12am", b);
  format_hour(7, false, en, b, sizeof b);  TEST_ASSERT_EQUAL_STRING("7am", b);
  format_hour(12, false, en, b, sizeof b); TEST_ASSERT_EQUAL_STRING("Noon", b);
  format_hour(13, false, en, b, sizeof b); TEST_ASSERT_EQUAL_STRING("1pm", b);
  format_hour(23, false, en, b, sizeof b); TEST_ASSERT_EQUAL_STRING("11pm", b);
}

void test_format_hour_12h_french_keeps_legacy_behaviour() {
  // Comportement d'origine conservé : am = pm = "h", donc 13 h → "1h"
  char b[8];
  const LocalizedStrings* fr = get_strings(LANG_FR);
  format_hour(13, false, fr, b, sizeof b); TEST_ASSERT_EQUAL_STRING("1h", b);
  format_hour(12, false, fr, b, sizeof b); TEST_ASSERT_EQUAL_STRING("Midi", b);
}

void test_format_hour_invalid() {
  char b[16];
  format_hour(24, false, get_strings(LANG_EN), b, sizeof b); TEST_ASSERT_EQUAL_STRING("Invalid hour", b);
  format_hour(-1, true, get_strings(LANG_EN), b, sizeof b);  TEST_ASSERT_EQUAL_STRING("Invalid hour", b);
}

void test_format_hour_truncates_safely() {
  char b[3];  // trop petit pour "12am"
  format_hour(0, false, get_strings(LANG_EN), b, sizeof b);
  TEST_ASSERT_EQUAL_STRING("12", b);
}

void test_url_encode() {
  char b[64];
  url_encode("Saint-Jean", b, sizeof b);   TEST_ASSERT_EQUAL_STRING("Saint-Jean", b);
  url_encode("Québec", b, sizeof b);       TEST_ASSERT_EQUAL_STRING("Qu%C3%A9bec", b);
  url_encode("Trois Rivieres", b, sizeof b); TEST_ASSERT_EQUAL_STRING("Trois%20Rivieres", b);
  url_encode("a.b_c~d", b, sizeof b);      TEST_ASSERT_EQUAL_STRING("a.b_c~d", b);
}

void test_url_encode_truncates_safely() {
  char b[6];
  url_encode("Québec", b, sizeof b);  // "Qu%C3" tient, "%A9" ne tient pas entièrement
  TEST_ASSERT_EQUAL_STRING("Qu%C3", b);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_day_of_week_known_dates);
  RUN_TEST(test_format_hour_24h);
  RUN_TEST(test_format_hour_12h_english);
  RUN_TEST(test_format_hour_12h_french_keeps_legacy_behaviour);
  RUN_TEST(test_format_hour_invalid);
  RUN_TEST(test_format_hour_truncates_safely);
  RUN_TEST(test_url_encode);
  RUN_TEST(test_url_encode_truncates_safely);
  return UNITY_END();
}
```

- [ ] **Step 3 : Lancer les tests pour les voir échouer**

Run: `~/.local/bin/pio test -e native -f test_format 2>&1 | tail -15`
Expected: échec de compilation (`format.h: No such file or directory`).

- [ ] **Step 4 : Écrire `src/format.h` et `src/format.cpp`**

`src/format.h` :

```cpp
#pragma once
#include <stddef.h>
#include "i18n/translations.h"

// Jour de la semaine, 0 = dimanche … 6 = samedi (algorithme de Sakamoto).
int day_of_week(int y, int m, int d);

// Heure formatée comme l'Aura d'origine. `out` reçoit toujours une chaîne
// terminée, tronquée si `n` est trop petit.
void format_hour(int hour, bool use_24h, const LocalizedStrings* s, char* out, size_t n);

// Encodage URL (RFC 3986). Un caractère encodé (%XX) n'est écrit que s'il
// tient en entier dans `out`.
void url_encode(const char* in, char* out, size_t n);
```

`src/format.cpp` :

```cpp
#include "format.h"
#include <stdio.h>
#include <string.h>

int day_of_week(int y, int m, int d) {
  static const int t[] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
  if (m < 3) y -= 1;
  return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}

void format_hour(int hour, bool use_24h, const LocalizedStrings* s, char* out, size_t n) {
  if (n == 0) return;
  if (hour < 0 || hour > 23) { snprintf(out, n, "%s", s->invalid_hour); return; }
  if (use_24h) { snprintf(out, n, "%02d", hour); return; }
  if (hour == 0)  { snprintf(out, n, "12%s", s->am); return; }
  if (hour == 12) { snprintf(out, n, "%s", s->noon); return; }
  snprintf(out, n, "%d%s", hour % 12, hour < 12 ? s->am : s->pm);
}

void url_encode(const char* in, char* out, size_t n) {
  if (n == 0) return;
  size_t o = 0;
  for (const unsigned char* p = (const unsigned char*)in; *p; ++p) {
    unsigned char c = *p;
    bool unreserved = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                      (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~';
    if (unreserved) {
      if (o + 1 >= n) break;
      out[o++] = (char)c;
    } else {
      if (o + 3 >= n) break;
      snprintf(out + o, n - o, "%%%02X", c);
      o += 3;
    }
  }
  out[o] = '\0';
}
```

- [ ] **Step 5 : Lancer les tests**

Run: `~/.local/bin/pio test -e native -f test_format 2>&1 | tail -15`
Expected: `8 Tests 0 Failures 0 Ignored` puis `SUCCESS`.

- [ ] **Step 6 : Utiliser le module dans `src/main.cpp`**

1. Ajouter `#include "format.h"` sous `#include "i18n/translations.h"`.
2. Supprimer les définitions de `int day_of_week(...)`, `String hour_of_day(int hour)` et `String urlencode(const String &str)`.
3. Dans `fetch_and_update_weather`, remplacer `String hour_name = hour_of_day(hour);` par :
   ```cpp
   char hour_name[16];
   format_hour(hour, use_24_hour, strings, hour_name, sizeof hour_name);
   ```
   et `lv_label_set_text(lbl_hourly[i], hour_name.c_str());` par `lv_label_set_text(lbl_hourly[i], hour_name);`.
4. Dans `do_geocode_query`, remplacer `+ urlencode(q) +` par :
   ```cpp
   char enc[128];
   url_encode(q, enc, sizeof enc);
   String url = String("https://geocoding-api.open-meteo.com/v1/search?name=") + enc + "&count=15";
   ```

- [ ] **Step 7 : Compiler pour la carte, flasher, vérifier**

Run: `~/.local/bin/pio run -e cyd 2>&1 | grep -E 'error|Flash:|SUCCESS|FAILED'` puis flasher et lire 35 s de série (commande du Task 1, Step 5).
Expected: `SUCCESS` ; journal identique au Task 1 ; les heures de la vue horaire s'affichent comme avant (J-F confirme en basculant la boîte du bas au toucher).

- [ ] **Step 8 : Commit**

```bash
git add platformio.ini src/format.h src/format.cpp test/test_format/test_main.cpp src/main.cpp
git commit -m "Tests natifs : env native + module format (heures, jour, encodage URL)

Co-Authored-By: Claude Fable 5 <noreply@anthropic.com>"
```

---

### Task 3 : `weather_data.h` et `ec_icons` (purs) — table officielle ECCC → icônes Aura

**Files:**
- Create: `src/weather_data.h`, `src/ec/ec_icons.h`, `src/ec/ec_icons.cpp`, `test/test_ec_icons/test_main.cpp`
- Modify: `platformio.ini` (`build_src_filter` de `native` : `+<ec/ec_icons.cpp>`)

**Interfaces:**
- Consumes: rien.
- Produces:
  - `struct WeatherData` et `void weather_data_clear(WeatherData&)` (voir code).
  - `enum AuraIcon` (26 valeurs + `AURA_ICON_COUNT`) et `AuraIcon ec_icon_from_code(int ec_code, bool is_night);`

- [ ] **Step 1 : Écrire `src/weather_data.h`**

```cpp
#pragma once
#include <stdint.h>
#include <time.h>

#define WD_DAILY_MAX  7
#define WD_HOURLY_MAX 24
#define WD_ALERT_MAX  3
#define WD_NA (-999.0f)                 // flottant « absent »
static inline bool wd_isna(float v) { return v <= -998.0f; }

enum PressureTendency { TEND_UNKNOWN = 0, TEND_RISING, TEND_FALLING, TEND_STEADY };
enum AlertColour { ALERT_NONE = 0, ALERT_GREY, ALERT_YELLOW, ALERT_ORANGE, ALERT_RED };

struct WeatherCurrent {
  float temp;                 // °C
  char  condition[40];        // texte ECCC dans la langue demandée
  int   iconCode;             // code ECCC 0–48, -1 si absent
  int   humidity;             // %, -1
  int   windKmh, gustKmh;     // -1
  char  windDir[5];           // "ONO", "" si absent
  int   bearing;              // degrés, -1
  float pressureKpa;
  PressureTendency tendency;
  float dewpoint, windChill, humidex;
  char  station[40];
  time_t obsTimeUtc;          // 0 si absent
};

struct WeatherToday {
  float high, low;            // WD_NA si la période correspondante manque
  int   uvIndex;              // -1
  char  uvCategory[16];
  int   pop;                  // %, -1
  float normalHigh, normalLow;
};

struct WeatherDay {
  int   dayOffset;            // 0 = aujourd'hui, 1 = demain…
  float high, low;
  int   iconCode;             // -1
  bool  iconIsNight;          // vrai si l'icône vient d'une période de nuit (pas de jour disponible)
  int   pop;                  // -1
  char  precipAmount[16];     // "5 mm", "10 cm", ""
  int   windMaxKmh;           // -1
  char  text[96];             // texte abrégé ECCC
};

struct WeatherHour {
  time_t timeUtc;             // 0 si absent
  float  temp;
  int    iconCode;
  int    pop;
  int    windKmh, gustKmh;
  char   windDir[5];
  float  feelsLike;           // humidex ou refroidissement éolien, WD_NA sinon
};

struct WeatherSun { time_t sunriseUtc, sunsetUtc; };

struct WeatherAlert {
  char type[24];              // "warning", "watch", "advisory", "statement"
  char description[160];
  AlertColour colour;
  time_t expiryUtc;
};

struct WeatherMeta {
  char siteId[16];
  char siteName[48];
  char region[48];
  time_t lastUpdatedUtc;
  uint32_t fetchedAtMs;
  bool ok;
  char error[64];
};

struct WeatherData {
  WeatherMeta    meta;
  WeatherCurrent current;
  WeatherToday   today;
  WeatherDay     daily[WD_DAILY_MAX];  int dailyCount;
  WeatherHour    hourly[WD_HOURLY_MAX]; int hourlyCount;
  WeatherSun     sun;
  WeatherAlert   alerts[WD_ALERT_MAX]; int alertCount;
};

// Met toutes les valeurs à « absent ».
static inline void weather_data_clear(WeatherData& d) {
  d = WeatherData{};
  d.current.temp = d.current.pressureKpa = d.current.dewpoint = d.current.windChill = d.current.humidex = WD_NA;
  d.current.iconCode = d.current.humidity = d.current.windKmh = d.current.gustKmh = d.current.bearing = -1;
  d.today.high = d.today.low = d.today.normalHigh = d.today.normalLow = WD_NA;
  d.today.uvIndex = d.today.pop = -1;
  for (int i = 0; i < WD_DAILY_MAX; i++) {
    d.daily[i].high = d.daily[i].low = WD_NA;
    d.daily[i].iconCode = d.daily[i].pop = d.daily[i].windMaxKmh = -1;
  }
  for (int i = 0; i < WD_HOURLY_MAX; i++) {
    d.hourly[i].temp = d.hourly[i].feelsLike = WD_NA;
    d.hourly[i].iconCode = d.hourly[i].pop = d.hourly[i].windKmh = d.hourly[i].gustKmh = -1;
  }
}
```

- [ ] **Step 2 : Écrire les tests d'icônes (qui échouent)**

`test/test_ec_icons/test_main.cpp` :

```cpp
#include <unity.h>
#include "ec/ec_icons.h"

void setUp() {}
void tearDown() {}

void test_day_codes() {
  TEST_ASSERT_EQUAL(ICON_SUNNY,               ec_icon_from_code(0, false));
  TEST_ASSERT_EQUAL(ICON_MOSTLY_SUNNY,        ec_icon_from_code(1, false));
  TEST_ASSERT_EQUAL(ICON_PARTLY_CLOUDY,       ec_icon_from_code(2, false));
  TEST_ASSERT_EQUAL(ICON_MOSTLY_CLOUDY_DAY,   ec_icon_from_code(3, false));
  TEST_ASSERT_EQUAL(ICON_SCATTERED_SHOWERS_DAY, ec_icon_from_code(6, false));
  TEST_ASSERT_EQUAL(ICON_FLURRIES,            ec_icon_from_code(8, false));
  TEST_ASSERT_EQUAL(ICON_ISOLATED_SCATTERED_TSTORMS_DAY, ec_icon_from_code(9, false));
}

void test_night_codes() {
  TEST_ASSERT_EQUAL(ICON_CLEAR_NIGHT,          ec_icon_from_code(30, true));
  TEST_ASSERT_EQUAL(ICON_MOSTLY_CLEAR_NIGHT,   ec_icon_from_code(31, true));
  TEST_ASSERT_EQUAL(ICON_PARTLY_CLOUDY_NIGHT,  ec_icon_from_code(32, true));
  TEST_ASSERT_EQUAL(ICON_MOSTLY_CLOUDY_NIGHT,  ec_icon_from_code(33, true));
  TEST_ASSERT_EQUAL(ICON_SCATTERED_SHOWERS_NIGHT, ec_icon_from_code(36, true));
  TEST_ASSERT_EQUAL(ICON_ISOLATED_SCATTERED_TSTORMS_NIGHT, ec_icon_from_code(39, true));
  // Un code de nuit reste une icône de nuit même si l'appelant dit « jour »
  TEST_ASSERT_EQUAL(ICON_CLEAR_NIGHT,          ec_icon_from_code(30, false));
}

void test_day_and_night_codes_follow_hint() {
  TEST_ASSERT_EQUAL(ICON_PARTLY_CLOUDY,       ec_icon_from_code(22, false));
  TEST_ASSERT_EQUAL(ICON_PARTLY_CLOUDY_NIGHT, ec_icon_from_code(22, true));
  TEST_ASSERT_EQUAL(ICON_CLOUDY,              ec_icon_from_code(10, false));
  TEST_ASSERT_EQUAL(ICON_CLOUDY,              ec_icon_from_code(10, true));
}

void test_precipitation_codes() {
  TEST_ASSERT_EQUAL(ICON_SHOWERS_RAIN,         ec_icon_from_code(12, false));
  TEST_ASSERT_EQUAL(ICON_HEAVY_RAIN,           ec_icon_from_code(13, false));
  TEST_ASSERT_EQUAL(ICON_SLEET_HAIL,           ec_icon_from_code(14, false));
  TEST_ASSERT_EQUAL(ICON_WINTRY_MIX_RAIN_SNOW, ec_icon_from_code(15, false));
  TEST_ASSERT_EQUAL(ICON_FLURRIES,             ec_icon_from_code(16, false));
  TEST_ASSERT_EQUAL(ICON_SNOW_SHOWERS_SNOW,    ec_icon_from_code(17, false));
  TEST_ASSERT_EQUAL(ICON_BLIZZARD,             ec_icon_from_code(18, false));
  TEST_ASSERT_EQUAL(ICON_STRONG_TSTORMS,       ec_icon_from_code(19, false));
  TEST_ASSERT_EQUAL(ICON_HAZE_FOG_DUST_SMOKE,  ec_icon_from_code(24, false));
  TEST_ASSERT_EQUAL(ICON_BLOWING_SNOW,         ec_icon_from_code(25, false));
  TEST_ASSERT_EQUAL(ICON_SLEET_HAIL,           ec_icon_from_code(27, false));
  TEST_ASSERT_EQUAL(ICON_DRIZZLE,              ec_icon_from_code(28, false));
  TEST_ASSERT_EQUAL(ICON_BLOWING_SNOW,         ec_icon_from_code(40, false));
  TEST_ASSERT_EQUAL(ICON_TORNADO,              ec_icon_from_code(42, false));
  TEST_ASSERT_EQUAL(ICON_HAZE_FOG_DUST_SMOKE,  ec_icon_from_code(44, false));
  TEST_ASSERT_EQUAL(ICON_STRONG_TSTORMS,       ec_icon_from_code(46, false));
}

void test_unknown_codes_fall_back_to_cloudy() {
  TEST_ASSERT_EQUAL(ICON_CLOUDY, ec_icon_from_code(-1, false));
  TEST_ASSERT_EQUAL(ICON_CLOUDY, ec_icon_from_code(29, false));   // « Not available »
  TEST_ASSERT_EQUAL(ICON_CLOUDY, ec_icon_from_code(99, true));
}

void test_every_official_code_maps_inside_enum() {
  for (int c = 0; c <= 48; c++) {
    TEST_ASSERT_TRUE(ec_icon_from_code(c, false) < AURA_ICON_COUNT);
    TEST_ASSERT_TRUE(ec_icon_from_code(c, true) < AURA_ICON_COUNT);
  }
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_day_codes);
  RUN_TEST(test_night_codes);
  RUN_TEST(test_day_and_night_codes_follow_hint);
  RUN_TEST(test_precipitation_codes);
  RUN_TEST(test_unknown_codes_fall_back_to_cloudy);
  RUN_TEST(test_every_official_code_maps_inside_enum);
  return UNITY_END();
}
```

- [ ] **Step 3 : Ajouter `+<ec/ec_icons.cpp>` au `build_src_filter` de `[env:native]`, lancer les tests**

Run: `~/.local/bin/pio test -e native -f test_ec_icons 2>&1 | tail -8`
Expected: échec de compilation (`ec/ec_icons.h` introuvable).

- [ ] **Step 4 : Écrire `src/ec/ec_icons.h` et `src/ec/ec_icons.cpp`**

`src/ec/ec_icons.h` :

```cpp
#pragma once

// Les 26 visuels d'Aura (un par paire image_*/icon_* dans src/assets/).
enum AuraIcon {
  ICON_SUNNY, ICON_MOSTLY_SUNNY, ICON_PARTLY_CLOUDY, ICON_MOSTLY_CLOUDY_DAY, ICON_CLOUDY,
  ICON_HAZE_FOG_DUST_SMOKE, ICON_DRIZZLE, ICON_SCATTERED_SHOWERS_DAY, ICON_SHOWERS_RAIN,
  ICON_HEAVY_RAIN, ICON_SLEET_HAIL, ICON_WINTRY_MIX_RAIN_SNOW, ICON_FLURRIES,
  ICON_SNOW_SHOWERS_SNOW, ICON_HEAVY_SNOW, ICON_BLOWING_SNOW, ICON_BLIZZARD,
  ICON_ISOLATED_SCATTERED_TSTORMS_DAY, ICON_STRONG_TSTORMS, ICON_TORNADO,
  ICON_CLEAR_NIGHT, ICON_MOSTLY_CLEAR_NIGHT, ICON_PARTLY_CLOUDY_NIGHT, ICON_MOSTLY_CLOUDY_NIGHT,
  ICON_SCATTERED_SHOWERS_NIGHT, ICON_ISOLATED_SCATTERED_TSTORMS_NIGHT,
  AURA_ICON_COUNT
};

// Code d'icône ECCC (0–48, tables docs/reference/eccc_icons_*.csv) → visuel Aura.
// `is_night` ne sert que pour les codes « jour et nuit » qui ont deux variantes chez Aura (22).
AuraIcon ec_icon_from_code(int ec_code, bool is_night);
```

`src/ec/ec_icons.cpp` :

```cpp
#include "ec_icons.h"

AuraIcon ec_icon_from_code(int c, bool is_night) {
  switch (c) {
    // --- jour seulement (00–09) ---
    case 0:  return ICON_SUNNY;
    case 1:  return ICON_MOSTLY_SUNNY;
    case 2:  return ICON_PARTLY_CLOUDY;
    case 3:  return ICON_MOSTLY_CLOUDY_DAY;
    case 4:  return ICON_MOSTLY_CLOUDY_DAY;          // ennuagement
    case 5:  return ICON_MOSTLY_SUNNY;               // dégagement
    case 6:  return ICON_SCATTERED_SHOWERS_DAY;
    case 7:  return ICON_WINTRY_MIX_RAIN_SNOW;       // averses de pluie ou flocons
    case 8:  return ICON_FLURRIES;
    case 9:  return ICON_ISOLATED_SCATTERED_TSTORMS_DAY;
    // --- jour et nuit (10–29, 40–48) ---
    case 10: return ICON_CLOUDY;
    case 11: return ICON_SHOWERS_RAIN;               // précipitations (obs)
    case 12: return ICON_SHOWERS_RAIN;
    case 13: return ICON_HEAVY_RAIN;
    case 14: return ICON_SLEET_HAIL;                 // pluie verglaçante
    case 15: return ICON_WINTRY_MIX_RAIN_SNOW;
    case 16: return ICON_FLURRIES;                   // neige faible
    case 17: return ICON_SNOW_SHOWERS_SNOW;
    case 18: return ICON_BLIZZARD;                   // blizzard (prév.) / neige forte (obs)
    case 19: return ICON_STRONG_TSTORMS;
    case 20: case 21: case 24: return ICON_HAZE_FOG_DUST_SMOKE;  // brouillard
    case 22: return is_night ? ICON_PARTLY_CLOUDY_NIGHT : ICON_PARTLY_CLOUDY;
    case 23: return ICON_HAZE_FOG_DUST_SMOKE;        // brume sèche
    case 25: return ICON_BLOWING_SNOW;               // poudrerie basse
    case 26: return ICON_FLURRIES;                   // cristaux de glace
    case 27: return ICON_SLEET_HAIL;                 // grésil, grêle
    case 28: return ICON_DRIZZLE;
    // --- nuit seulement (30–39) ---
    case 30: return ICON_CLEAR_NIGHT;
    case 31: return ICON_MOSTLY_CLEAR_NIGHT;
    case 32: return ICON_PARTLY_CLOUDY_NIGHT;
    case 33: return ICON_MOSTLY_CLOUDY_NIGHT;
    case 34: return ICON_MOSTLY_CLOUDY_NIGHT;        // ennuagement
    case 35: return ICON_MOSTLY_CLEAR_NIGHT;         // dégagement
    case 36: return ICON_SCATTERED_SHOWERS_NIGHT;
    case 37: return ICON_WINTRY_MIX_RAIN_SNOW;
    case 38: return ICON_FLURRIES;
    case 39: return ICON_ISOLATED_SCATTERED_TSTORMS_NIGHT;
    // --- phénomènes ---
    case 40: return ICON_BLOWING_SNOW;               // neige et poudrerie
    case 41: return ICON_TORNADO;                    // nuage en entonnoir
    case 42: return ICON_TORNADO;
    case 43: return is_night ? ICON_MOSTLY_CLOUDY_NIGHT : ICON_MOSTLY_CLOUDY_DAY;  // venteux
    case 44: case 45: return ICON_HAZE_FOG_DUST_SMOKE;  // fumée, poussière
    case 46: case 47: return ICON_STRONG_TSTORMS;    // orage avec grêle / poussière
    case 48: return ICON_TORNADO;                    // trombe marine
    default: return ICON_CLOUDY;                     // 29 « Not available », inconnu
  }
}
```

- [ ] **Step 5 : Lancer les tests**

Run: `~/.local/bin/pio test -e native 2>&1 | tail -6`
Expected: les deux suites (`test_format`, `test_ec_icons`) passent, `0 Failures`.

- [ ] **Step 6 : Compiler pour la carte (rien ne l'utilise encore, mais le fichier est dans `src/`)**

Run: `~/.local/bin/pio run -e cyd 2>&1 | grep -E 'error|SUCCESS|FAILED'`
Expected: `SUCCESS`.

- [ ] **Step 7 : Commit**

```bash
git add platformio.ini src/weather_data.h src/ec/ec_icons.h src/ec/ec_icons.cpp test/test_ec_icons/test_main.cpp
git commit -m "Modèle WeatherData et table codes d'icônes ECCC → visuels Aura

Table issue des CSV officiels (docs/reference/eccc_icons_*.csv).

Co-Authored-By: Claude Fable 5 <noreply@anthropic.com>"
```

---
