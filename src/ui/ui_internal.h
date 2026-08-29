#pragma once
// Contrat partagé par les fichiers de src/ui/. Toute page reçoit une tuile
// 240 × 320 transparente ; elle dessine entre UI_CONTENT_Y et UI_DOTS_Y.
#include <lvgl.h>
#include <time.h>
#include "weather_data.h"
#include "app.h"
#include "i18n/translations.h"

// ---- géométrie (portrait, ne jamais dépasser) ----
#define UI_W          240
#define UI_H          320
#define UI_TOP_H      22                 // barre du haut : heure, date, témoin
#define UI_CONTENT_Y  24                 // première ligne utile d'une tuile
#define UI_DOTS_Y     308                // indicateur de page (308–318)
#define UI_CONTENT_H  (UI_DOTS_Y - UI_CONTENT_Y - 2)   // 282 px utiles
#define UI_PAGE_COUNT 5
enum UiPage { UI_PAGE_HOME = 0, UI_PAGE_HOURLY, UI_PAGE_DAILY, UI_PAGE_DETAILS, UI_PAGE_ALERTS };

// ---- couleurs : style « militaire » (olive foncé, kaki, ambre) ----
#define UI_COL_BG_TOP     0x1c2419      // fond, haut
#define UI_COL_BG_BOTTOM  0x0e120c      // fond, bas
#define UI_COL_BOX        0x2c3826      // panneau
#define UI_COL_BOX_DARK   0x1f2a1b      // panneau, lignes de nuit
#define UI_COL_BORDER     0x66744a      // bordure fine des panneaux
#define UI_COL_TEXT       0xdfe3cc      // texte principal (kaki clair)
#define UI_COL_TEXT_SOFT  0xb8c199      // texte secondaire
#define UI_COL_TEXT_DIM   0x8b9670      // étiquettes, légendes
#define UI_COL_ACCENT     0xe9b32a      // ambre : température, heure, valeurs clés
#define UI_COL_OK         0x7fbf3f      // témoin vert
#define UI_COL_ALERT_YELLOW 0xf2c744
#define UI_COL_ALERT_ORANGE 0xf08a24
#define UI_COL_ALERT_RED    0xd8323c
#define UI_COL_ALERT_GREY   0x8a9bb0

// ---- polices Share Tech Mono / Black Ops One (hauteur de ligne : 12→14, 14→16, 16→18, 20→22, 42→42 px) ----
const lv_font_t* ui_font_12();
const lv_font_t* ui_font_14();
const lv_font_t* ui_font_16();
const lv_font_t* ui_font_20();
const lv_font_t* ui_font_42();

// ---- fabrique de widgets ----
lv_obj_t* ui_label(lv_obj_t* parent, const lv_font_t* font, uint32_t colour, const char* text);
lv_obj_t* ui_box(lv_obj_t* parent, int w, int h);              // rectangle bleu arrondi, sans bordure ni défilement
lv_obj_t* ui_page_title(lv_obj_t* tile, const char* text);     // titre en (10, UI_CONTENT_Y), police 12
lv_obj_t* ui_scroll_column(lv_obj_t* tile, int y, int h);      // colonne flex défilante verticalement, pleine largeur

// ---- formatage ----
void ui_temp_text(char* out, size_t n, float celsius, bool with_unit);   // "16°C", "16°", "--"
void ui_hour_text(char* out, size_t n, time_t utc);                       // heure locale selon 12/24 h ("7am", "07")
void ui_clock_text(char* out, size_t n, time_t utc);                      // "6:12" ou "06:12" (heure:minute locale)
const char* ui_weekday(int day_offset);                                   // "Aujourd'hui"/"Today" (offset 0, sauf FR) ou "Lun"
const char* ui_tendency_text(PressureTendency t);
void ui_wind_text(char* out, size_t n, int kmh);                          // "10 km/h" ou "6 mph" selon cfg.wind_mph ; "--" si < 0
int  ui_wind_value(int kmh);                                              // valeur convertie (km/h ou mph)
const char* ui_wind_unit();                                               // "km/h" / "mph"
void ui_aqhi_text(char* out, size_t n, const WeatherAqhi& a);            // "3 faible" ; "--" si invalide
uint32_t ui_alert_colour(AlertColour c);

// ---- données dérivées ----
bool ui_is_night_at(time_t utc);                        // hors [lever, coucher] locaux ; repli 20 h–6 h
const lv_img_dsc_t* ui_icon(int ec_code, bool is_night);   // 20 × 20
const lv_img_dsc_t* ui_image(int ec_code, bool is_night);  // 100 × 100

// ---- pages : création (une fois) et rafraîchissement ----
void ui_home_create(lv_obj_t* tile);     void ui_home_refresh(const WeatherData& d);
// Les pages autres que l'Accueil sont construites à l'entrée et détruites à la
// sortie (une seule page lourde en mémoire à la fois : il faut ~60 Ko de tas
// libre pour TLS + JSON à chaque lecture ECCC). refresh() est sans effet si la
// page n'est pas construite.
void ui_hourly_create(lv_obj_t* tile);   void ui_hourly_refresh(const WeatherData& d);   void ui_hourly_destroy();
void ui_daily_create(lv_obj_t* tile);    void ui_daily_refresh(const WeatherData& d);    void ui_daily_destroy();
void ui_details_create(lv_obj_t* tile);  void ui_details_refresh(const WeatherData& d);  void ui_details_destroy();
void ui_alerts_create(lv_obj_t* tile);   void ui_alerts_refresh(const WeatherData& d);   void ui_alerts_destroy();

// ---- fenêtres ----
void ui_settings_open();
void ui_location_open();
lv_obj_t* ui_keyboard();                 // clavier partagé (créé au besoin, caché)
void ui_go_to_page(int index);
void ui_activity();                      // à appeler à chaque toucher : relance le délai du défilement automatique
void ui_apply_auto_cycle();              // relit cfg.auto_cycle_idx
