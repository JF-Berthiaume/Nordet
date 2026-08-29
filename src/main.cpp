// Aura EC — afficheur météo sur ESP32-2432S028R (CYD), données d'Environnement Canada.
// Ce fichier tient l'orchestration (matériel, Wi-Fi, minuteries) et l'interface LVGL.
// Les données passent exclusivement par WeatherData (ec_client → ui_refresh).
#include <Arduino.h>
#include <WiFiManager.h>
#include <WiFi.h>
#include <time.h>
#include <math.h>
#include <lvgl.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include "esp_system.h"

#include "i18n/translations.h"
#include "format.h"
#include "weather_data.h"
#include "app_config.h"
#include "night_mode_rules.h"
#include "ec/ec_icons.h"
#include "ec/ec_client.h"

#define XPT2046_IRQ 36   // T_IRQ
#define XPT2046_MOSI 32  // T_DIN
#define XPT2046_MISO 39  // T_OUT
#define XPT2046_CLK 25   // T_CLK
#define XPT2046_CS 33    // T_CS
#define LCD_BACKLIGHT_PIN 21
#define SCREEN_WIDTH 240
#define SCREEN_HEIGHT 320
#define DRAW_BUF_SIZE (SCREEN_WIDTH * SCREEN_HEIGHT / 10 * (LV_COLOR_DEPTH / 8))

#define UPDATE_INTERVAL 600000UL  // 10 minutes
#define NIGHT_WAKE_MS 15000       // réveil temporaire de l'écran au toucher, la nuit

LV_FONT_DECLARE(lv_font_montserrat_latin_12);
LV_FONT_DECLARE(lv_font_montserrat_latin_14);
LV_FONT_DECLARE(lv_font_montserrat_latin_16);
LV_FONT_DECLARE(lv_font_montserrat_latin_20);
LV_FONT_DECLARE(lv_font_montserrat_latin_42);

static const lv_font_t* get_font_12() { return &lv_font_montserrat_latin_12; }
static const lv_font_t* get_font_14() { return &lv_font_montserrat_latin_14; }
static const lv_font_t* get_font_16() { return &lv_font_montserrat_latin_16; }
static const lv_font_t* get_font_42() { return &lv_font_montserrat_latin_42; }

// ---------------------------------------------------------------- état global
static AppConfig cfg;
static WeatherData wx;                 // dernières données valides (jamais effacées par un échec)
static EcSite sites[EC_SEARCH_MAX];    // résultats de la recherche de ville
static int site_count = 0;

SPIClass touchscreenSPI = SPIClass(VSPI);
XPT2046_Touchscreen touchscreen(XPT2046_CS, XPT2046_IRQ);
uint32_t draw_buf[DRAW_BUF_SIZE / 4];

// Mode nuit (conservé de l'Aura d'origine, heures et luminosité désormais dans cfg)
static bool night_mode_active = false;
static bool temp_screen_wakeup_active = false;
static lv_timer_t *temp_screen_wakeup_timer = nullptr;

// Interface
static lv_obj_t *lbl_today_temp;
static lv_obj_t *lbl_today_feels_like;
static lv_obj_t *img_today_icon;
static lv_obj_t *lbl_forecast;
static lv_obj_t *box_daily;
static lv_obj_t *box_hourly;
static lv_obj_t *lbl_daily_day[7];
static lv_obj_t *lbl_daily_high[7];
static lv_obj_t *lbl_daily_low[7];
static lv_obj_t *img_daily[7];
static lv_obj_t *lbl_hourly[7];
static lv_obj_t *lbl_precipitation_probability[7];
static lv_obj_t *lbl_hourly_temp[7];
static lv_obj_t *img_hourly[7];
static lv_obj_t *lbl_loc;
static lv_obj_t *loc_ta;
static lv_obj_t *results_dd;
static lv_obj_t *btn_close_loc;
static lv_obj_t *btn_close_obj;
static lv_obj_t *kb;
static lv_obj_t *settings_win = nullptr;
static lv_obj_t *location_win = nullptr;
static lv_obj_t *unit_switch;
static lv_obj_t *clock_24hr_switch;
static lv_obj_t *night_mode_switch;
static lv_obj_t *language_dropdown;
static lv_obj_t *tz_dropdown;
static lv_obj_t *night_start_dd;
static lv_obj_t *night_end_dd;
static lv_obj_t *lbl_clock;

// Visuels
LV_IMG_DECLARE(icon_blizzard);  LV_IMG_DECLARE(icon_blowing_snow);  LV_IMG_DECLARE(icon_clear_night);
LV_IMG_DECLARE(icon_cloudy);    LV_IMG_DECLARE(icon_drizzle);       LV_IMG_DECLARE(icon_flurries);
LV_IMG_DECLARE(icon_haze_fog_dust_smoke);  LV_IMG_DECLARE(icon_heavy_rain);  LV_IMG_DECLARE(icon_heavy_snow);
LV_IMG_DECLARE(icon_isolated_scattered_tstorms_day);  LV_IMG_DECLARE(icon_isolated_scattered_tstorms_night);
LV_IMG_DECLARE(icon_mostly_clear_night);  LV_IMG_DECLARE(icon_mostly_cloudy_day);  LV_IMG_DECLARE(icon_mostly_cloudy_night);
LV_IMG_DECLARE(icon_mostly_sunny);  LV_IMG_DECLARE(icon_partly_cloudy);  LV_IMG_DECLARE(icon_partly_cloudy_night);
LV_IMG_DECLARE(icon_scattered_showers_day);  LV_IMG_DECLARE(icon_scattered_showers_night);  LV_IMG_DECLARE(icon_showers_rain);
LV_IMG_DECLARE(icon_sleet_hail);  LV_IMG_DECLARE(icon_snow_showers_snow);  LV_IMG_DECLARE(icon_strong_tstorms);
LV_IMG_DECLARE(icon_sunny);  LV_IMG_DECLARE(icon_tornado);  LV_IMG_DECLARE(icon_wintry_mix_rain_snow);

LV_IMG_DECLARE(image_blizzard);  LV_IMG_DECLARE(image_blowing_snow);  LV_IMG_DECLARE(image_clear_night);
LV_IMG_DECLARE(image_cloudy);    LV_IMG_DECLARE(image_drizzle);       LV_IMG_DECLARE(image_flurries);
LV_IMG_DECLARE(image_haze_fog_dust_smoke);  LV_IMG_DECLARE(image_heavy_rain);  LV_IMG_DECLARE(image_heavy_snow);
LV_IMG_DECLARE(image_isolated_scattered_tstorms_day);  LV_IMG_DECLARE(image_isolated_scattered_tstorms_night);
LV_IMG_DECLARE(image_mostly_clear_night);  LV_IMG_DECLARE(image_mostly_cloudy_day);  LV_IMG_DECLARE(image_mostly_cloudy_night);
LV_IMG_DECLARE(image_mostly_sunny);  LV_IMG_DECLARE(image_partly_cloudy);  LV_IMG_DECLARE(image_partly_cloudy_night);
LV_IMG_DECLARE(image_scattered_showers_day);  LV_IMG_DECLARE(image_scattered_showers_night);  LV_IMG_DECLARE(image_showers_rain);
LV_IMG_DECLARE(image_sleet_hail);  LV_IMG_DECLARE(image_snow_showers_snow);  LV_IMG_DECLARE(image_strong_tstorms);
LV_IMG_DECLARE(image_sunny);  LV_IMG_DECLARE(image_tornado);  LV_IMG_DECLARE(image_wintry_mix_rain_snow);

// Indexées par AuraIcon (même ordre que l'enum).
static const lv_img_dsc_t* const IMAGES[AURA_ICON_COUNT] = {
  &image_sunny, &image_mostly_sunny, &image_partly_cloudy, &image_mostly_cloudy_day, &image_cloudy,
  &image_haze_fog_dust_smoke, &image_drizzle, &image_scattered_showers_day, &image_showers_rain,
  &image_heavy_rain, &image_sleet_hail, &image_wintry_mix_rain_snow, &image_flurries,
  &image_snow_showers_snow, &image_heavy_snow, &image_blowing_snow, &image_blizzard,
  &image_isolated_scattered_tstorms_day, &image_strong_tstorms, &image_tornado,
  &image_clear_night, &image_mostly_clear_night, &image_partly_cloudy_night, &image_mostly_cloudy_night,
  &image_scattered_showers_night, &image_isolated_scattered_tstorms_night,
};
static const lv_img_dsc_t* const ICONS[AURA_ICON_COUNT] = {
  &icon_sunny, &icon_mostly_sunny, &icon_partly_cloudy, &icon_mostly_cloudy_day, &icon_cloudy,
  &icon_haze_fog_dust_smoke, &icon_drizzle, &icon_scattered_showers_day, &icon_showers_rain,
  &icon_heavy_rain, &icon_sleet_hail, &icon_wintry_mix_rain_snow, &icon_flurries,
  &icon_snow_showers_snow, &icon_heavy_snow, &icon_blowing_snow, &icon_blizzard,
  &icon_isolated_scattered_tstorms_day, &icon_strong_tstorms, &icon_tornado,
  &icon_clear_night, &icon_mostly_clear_night, &icon_partly_cloudy_night, &icon_mostly_cloudy_night,
  &icon_scattered_showers_night, &icon_isolated_scattered_tstorms_night,
};

// ---------------------------------------------------------------- prototypes
static void create_ui();
static void ui_refresh(const WeatherData& d);
static void refresh_weather();
static void create_settings_window();
static void create_location_dialog();
static void populate_results_dropdown();
static void do_site_search(const char *q);
static void settings_event_handler(lv_event_t *e);
static void screen_event_cb(lv_event_t *e);
static void daily_cb(lv_event_t *e);
static void hourly_cb(lv_event_t *e);
static void apModeCallback(WiFiManager *mgr);
static void wifi_splash_screen();
static void reset_confirm_yes_cb(lv_event_t *e);
static void reset_confirm_no_cb(lv_event_t *e);
static bool night_mode_should_be_active();
static void activate_night_mode();
static void deactivate_night_mode();
static void check_for_night_mode();
static void handle_temp_screen_wakeup_timeout(lv_timer_t *timer);

// ---------------------------------------------------------------- utilitaires
static void apply_timezone() {
  configTzTime(TZ_TABLE[cfg.tz_index].posix, "pool.ntp.org", "time.nist.gov");
  Serial.printf("Fuseau : %s (%s)\n", TZ_TABLE[cfg.tz_index].label, TZ_TABLE[cfg.tz_index].posix);
}

// Secondes locales depuis minuit pour un instant UTC (selon le fuseau configuré).
static int local_seconds_of_day(time_t t) {
  struct tm lt;
  localtime_r(&t, &lt);
  return lt.tm_hour * 3600 + lt.tm_min * 60 + lt.tm_sec;
}

// Nuit à l'instant `t` : hors [lever, coucher] du jour courant ; repli 20 h – 6 h.
static bool is_night_at(time_t t) {
  if (wx.sun.sunriseUtc > 0 && wx.sun.sunsetUtc > 0) {
    int s = local_seconds_of_day(t);
    return s < local_seconds_of_day(wx.sun.sunriseUtc) || s >= local_seconds_of_day(wx.sun.sunsetUtc);
  }
  int h = local_seconds_of_day(t) / 3600;
  return h < 6 || h >= 20;
}

static void set_temp_label(lv_obj_t* lbl, float celsius, bool with_unit) {
  const LocalizedStrings* strings = get_strings(cfg.language);
  float v = to_display_temp(celsius, cfg.use_fahrenheit);
  char unit = cfg.use_fahrenheit ? 'F' : 'C';
  if (wd_isna(v)) lv_label_set_text(lbl, with_unit ? strings->temp_placeholder : "--");
  else if (with_unit) lv_label_set_text_fmt(lbl, "%.0f°%c", (double)v, unit);
  else lv_label_set_text_fmt(lbl, "%.0f°", (double)v);
}

// ---------------------------------------------------------------- tactile
static void touchscreen_read(lv_indev_t *indev, lv_indev_data_t *data) {
  if (touchscreen.tirqTouched() && touchscreen.touched()) {
    TS_Point p = touchscreen.getPoint();
    int x = map(p.x, 200, 3700, 1, SCREEN_WIDTH);
    int y = map(p.y, 240, 3800, 1, SCREEN_HEIGHT);

    if (night_mode_active) {
      // Réveil temporaire de l'écran ; le toucher de réveil n'atteint pas l'interface.
      analogWrite(LCD_BACKLIGHT_PIN, cfg.brightness);
      if (temp_screen_wakeup_timer) lv_timer_del(temp_screen_wakeup_timer);
      temp_screen_wakeup_timer = lv_timer_create(handle_temp_screen_wakeup_timeout, NIGHT_WAKE_MS, NULL);
      lv_timer_set_repeat_count(temp_screen_wakeup_timer, 1);
      if (!temp_screen_wakeup_active) {
        temp_screen_wakeup_active = true;
        Serial.println("Nuit : écran réveillé pour 15 s");
        data->state = LV_INDEV_STATE_RELEASED;
        return;
      }
    }
    data->state = LV_INDEV_STATE_PRESSED;
    data->point.x = x;
    data->point.y = y;
  } else {
    data->state = LV_INDEV_STATE_RELEASED;
  }
}

// ---------------------------------------------------------------- horloge
static void update_clock(lv_timer_t *timer) {
  struct tm timeinfo;
  check_for_night_mode();
  if (!getLocalTime(&timeinfo, 0)) return;
  const LocalizedStrings* strings = get_strings(cfg.language);
  char buf[16];
  if (cfg.use_24_hour) {
    snprintf(buf, sizeof(buf), "%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);
  } else {
    int hour = timeinfo.tm_hour % 12;
    if (hour == 0) hour = 12;
    const char *ampm = (timeinfo.tm_hour < 12) ? strings->am : strings->pm;
    snprintf(buf, sizeof(buf), "%d:%02d%s", hour, timeinfo.tm_min, ampm);
  }
  lv_label_set_text(lbl_clock, buf);
}

// ---------------------------------------------------------------- démarrage
static void migrate_legacy_location() {
  // Ancien réglage Open-Meteo « Ville, Province » → site ECCC, une seule fois.
  if (cfg.site_id[0] != '\0' || cfg.legacy_location[0] == '\0') return;
  char q[64];
  snprintf(q, sizeof q, "%s", cfg.legacy_location);
  char* comma = strchr(q, ',');
  if (comma) *comma = '\0';
  Serial.printf("Migration du lieu « %s » vers un site ECCC…\n", q);
  int n = ec_search(q, cfg.language, sites, EC_SEARCH_MAX);
  if (n > 0) {
    snprintf(cfg.site_id, sizeof cfg.site_id, "%s", sites[0].id);
    snprintf(cfg.site_name, sizeof cfg.site_name, "%s", sites[0].name);
    config_save(cfg);
    Serial.printf("Site ECCC : %s (%s)\n", cfg.site_name, cfg.site_id);
  } else {
    Serial.println("Migration impossible : aucun site trouvé");
  }
}

void setup() {
  Serial.begin(115200);
  delay(100);

  TFT_eSPI tft = TFT_eSPI();
  tft.init();
  pinMode(LCD_BACKLIGHT_PIN, OUTPUT);

  lv_init();

  touchscreenSPI.begin(XPT2046_CLK, XPT2046_MISO, XPT2046_MOSI, XPT2046_CS);
  touchscreen.begin(touchscreenSPI);
  touchscreen.setRotation(0);

  lv_display_t *disp = lv_tft_espi_create(SCREEN_WIDTH, SCREEN_HEIGHT, draw_buf, sizeof(draw_buf));
  (void)disp;
  lv_indev_t *indev = lv_indev_create();
  lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(indev, touchscreen_read);

  config_load(cfg);
  weather_data_clear(wx);
  analogWrite(LCD_BACKLIGHT_PIN, cfg.brightness);
  Serial.printf("Config : site=%s (%s) lang=%d nuit=%d %02d-%02d lum=%u/%u tz=%d\n",
                cfg.site_id, cfg.site_name, (int)cfg.language, (int)cfg.use_night_mode,
                cfg.night_start_hour, cfg.night_end_hour, cfg.night_brightness, cfg.brightness, cfg.tz_index);

  WiFiManager wm;
  wm.setAPCallback(apModeCallback);
  wm.autoConnect(DEFAULT_CAPTIVE_SSID);

  apply_timezone();
  lv_timer_create(update_clock, 1000, NULL);

  lv_obj_clean(lv_scr_act());
  create_ui();
  migrate_legacy_location();
  if (cfg.site_id[0] == '\0') {
    create_location_dialog();
  } else {
    refresh_weather();
  }
}

static void flush_wifi_splashscreen(uint32_t ms = 200) {
  uint32_t start = millis();
  while (millis() - start < ms) {
    lv_timer_handler();
    delay(5);
  }
}

static void apModeCallback(WiFiManager *mgr) {
  wifi_splash_screen();
  flush_wifi_splashscreen();
}

void loop() {
  lv_timer_handler();
  static uint32_t last = millis();
  if (millis() - last >= UPDATE_INTERVAL) {
    refresh_weather();
    last = millis();
  }
  lv_tick_inc(5);
  delay(5);
}

// ---------------------------------------------------------------- données
static void refresh_weather() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi perdu, reconnexion…");
    WiFi.disconnect();
    WiFiManager wm;
    wm.autoConnect(DEFAULT_CAPTIVE_SSID);
    delay(1000);
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("Wi-Fi toujours indisponible");
      return;
    }
    Serial.println("Wi-Fi rétabli");
  }
  if (cfg.site_id[0] == '\0') {
    Serial.println("Aucun site ECCC configuré");
    return;
  }
  if (ec_fetch(cfg.site_id, cfg.language, wx)) {
    Serial.printf("ECCC OK : %s, %.1f °C, %s, %d jours, %d heures, %d alerte(s)\n",
                  wx.meta.siteName, (double)wx.current.temp, wx.current.condition,
                  wx.dailyCount, wx.hourlyCount, wx.alertCount);
    ui_refresh(wx);
  } else {
    Serial.printf("ECCC échec : %s (anciennes données conservées)\n", wx.meta.error);
  }
}

// ---------------------------------------------------------------- interface
static void wifi_splash_screen() {
  lv_obj_t *scr = lv_scr_act();
  lv_obj_clean(scr);
  lv_obj_set_style_bg_color(scr, lv_color_hex(0x4c8cb9), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_bg_grad_color(scr, lv_color_hex(0xa6cdec), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_bg_grad_dir(scr, LV_GRAD_DIR_VER, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);

  const LocalizedStrings* strings = get_strings(cfg.language);
  lv_obj_t *lbl = lv_label_create(scr);
  lv_label_set_text(lbl, strings->wifi_config);
  lv_obj_set_style_text_font(lbl, get_font_14(), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_center(lbl);
  lv_scr_load(scr);
}

static void create_ui() {
  lv_obj_t *scr = lv_scr_act();
  lv_obj_set_style_bg_color(scr, lv_color_hex(0x4c8cb9), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_bg_grad_color(scr, lv_color_hex(0xa6cdec), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_bg_grad_dir(scr, LV_GRAD_DIR_VER, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);

  lv_obj_add_event_cb(scr, screen_event_cb, LV_EVENT_CLICKED, NULL);

  img_today_icon = lv_img_create(scr);
  lv_img_set_src(img_today_icon, &image_partly_cloudy);
  lv_obj_align(img_today_icon, LV_ALIGN_TOP_MID, -64, 4);

  static lv_style_t default_label_style;
  lv_style_init(&default_label_style);
  lv_style_set_text_color(&default_label_style, lv_color_hex(0xFFFFFF));
  lv_style_set_text_opa(&default_label_style, LV_OPA_COVER);

  const LocalizedStrings* strings = get_strings(cfg.language);

  lbl_today_temp = lv_label_create(scr);
  lv_label_set_text(lbl_today_temp, strings->temp_placeholder);
  lv_obj_set_style_text_font(lbl_today_temp, get_font_42(), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_align(lbl_today_temp, LV_ALIGN_TOP_MID, 45, 25);
  lv_obj_add_style(lbl_today_temp, &default_label_style, LV_PART_MAIN | LV_STATE_DEFAULT);

  lbl_today_feels_like = lv_label_create(scr);
  lv_label_set_text(lbl_today_feels_like, strings->feels_like_temp);
  lv_obj_set_style_text_font(lbl_today_feels_like, get_font_14(), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_color(lbl_today_feels_like, lv_color_hex(0xe4ffff), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_align(lbl_today_feels_like, LV_ALIGN_TOP_MID, 45, 75);

  lbl_forecast = lv_label_create(scr);
  lv_label_set_text(lbl_forecast, strings->seven_day_forecast);
  lv_obj_set_style_text_font(lbl_forecast, get_font_12(), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_color(lbl_forecast, lv_color_hex(0xe4ffff), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_align(lbl_forecast, LV_ALIGN_TOP_LEFT, 20, 110);

  box_daily = lv_obj_create(scr);
  lv_obj_set_size(box_daily, 220, 180);
  lv_obj_align(box_daily, LV_ALIGN_TOP_LEFT, 10, 135);
  lv_obj_set_style_bg_color(box_daily, lv_color_hex(0x5e9bc8), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_bg_opa(box_daily, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_radius(box_daily, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_border_width(box_daily, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_clear_flag(box_daily, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_scrollbar_mode(box_daily, LV_SCROLLBAR_MODE_OFF);
  lv_obj_set_style_pad_all(box_daily, 10, LV_PART_MAIN);
  lv_obj_set_style_pad_gap(box_daily, 0, LV_PART_MAIN);
  lv_obj_add_event_cb(box_daily, daily_cb, LV_EVENT_CLICKED, NULL);

  for (int i = 0; i < 7; i++) {
    lbl_daily_day[i] = lv_label_create(box_daily);
    lbl_daily_high[i] = lv_label_create(box_daily);
    lbl_daily_low[i] = lv_label_create(box_daily);
    img_daily[i] = lv_img_create(box_daily);

    lv_obj_add_style(lbl_daily_day[i], &default_label_style, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(lbl_daily_day[i], get_font_16(), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_align(lbl_daily_day[i], LV_ALIGN_TOP_LEFT, 2, i * 24);
    lv_label_set_text(lbl_daily_day[i], "");

    lv_obj_add_style(lbl_daily_high[i], &default_label_style, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(lbl_daily_high[i], get_font_16(), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_align(lbl_daily_high[i], LV_ALIGN_TOP_RIGHT, 0, i * 24);
    lv_label_set_text(lbl_daily_high[i], "");

    lv_label_set_text(lbl_daily_low[i], "");
    lv_obj_set_style_text_color(lbl_daily_low[i], lv_color_hex(0xb9ecff), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(lbl_daily_low[i], get_font_16(), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_align(lbl_daily_low[i], LV_ALIGN_TOP_RIGHT, -50, i * 24);

    lv_img_set_src(img_daily[i], &icon_partly_cloudy);
    lv_obj_align(img_daily[i], LV_ALIGN_TOP_LEFT, 72, i * 24);
    lv_obj_add_flag(img_daily[i], LV_OBJ_FLAG_HIDDEN);
  }

  box_hourly = lv_obj_create(scr);
  lv_obj_set_size(box_hourly, 220, 180);
  lv_obj_align(box_hourly, LV_ALIGN_TOP_LEFT, 10, 135);
  lv_obj_set_style_bg_color(box_hourly, lv_color_hex(0x5e9bc8), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_bg_opa(box_hourly, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_radius(box_hourly, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_border_width(box_hourly, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_clear_flag(box_hourly, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_scrollbar_mode(box_hourly, LV_SCROLLBAR_MODE_OFF);
  lv_obj_set_style_pad_all(box_hourly, 10, LV_PART_MAIN);
  lv_obj_set_style_pad_gap(box_hourly, 0, LV_PART_MAIN);
  lv_obj_add_event_cb(box_hourly, hourly_cb, LV_EVENT_CLICKED, NULL);

  for (int i = 0; i < 7; i++) {
    lbl_hourly[i] = lv_label_create(box_hourly);
    lbl_precipitation_probability[i] = lv_label_create(box_hourly);
    lbl_hourly_temp[i] = lv_label_create(box_hourly);
    img_hourly[i] = lv_img_create(box_hourly);

    lv_obj_add_style(lbl_hourly[i], &default_label_style, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(lbl_hourly[i], get_font_16(), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_align(lbl_hourly[i], LV_ALIGN_TOP_LEFT, 2, i * 24);
    lv_label_set_text(lbl_hourly[i], "");

    lv_obj_add_style(lbl_hourly_temp[i], &default_label_style, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(lbl_hourly_temp[i], get_font_16(), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_align(lbl_hourly_temp[i], LV_ALIGN_TOP_RIGHT, 0, i * 24);
    lv_label_set_text(lbl_hourly_temp[i], "");

    lv_label_set_text(lbl_precipitation_probability[i], "");
    lv_obj_set_style_text_color(lbl_precipitation_probability[i], lv_color_hex(0xb9ecff), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(lbl_precipitation_probability[i], get_font_16(), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_align(lbl_precipitation_probability[i], LV_ALIGN_TOP_RIGHT, -55, i * 24);

    lv_img_set_src(img_hourly[i], &icon_partly_cloudy);
    lv_obj_align(img_hourly[i], LV_ALIGN_TOP_LEFT, 72, i * 24);
    lv_obj_add_flag(img_hourly[i], LV_OBJ_FLAG_HIDDEN);
  }

  lv_obj_add_flag(box_hourly, LV_OBJ_FLAG_HIDDEN);

  lbl_clock = lv_label_create(scr);
  lv_obj_set_style_text_font(lbl_clock, get_font_14(), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_color(lbl_clock, lv_color_hex(0xb9ecff), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_label_set_text(lbl_clock, "");
  lv_obj_align(lbl_clock, LV_ALIGN_TOP_RIGHT, -10, 2);

  if (wx.meta.ok) ui_refresh(wx);
}

// Peint l'écran d'accueil à partir de WeatherData. Ne touche pas au réseau.
static void ui_refresh(const WeatherData& d) {
  const LocalizedStrings* strings = get_strings(cfg.language);
  time_t now = time(nullptr);

  // Aujourd'hui
  set_temp_label(lbl_today_temp, d.current.temp, true);
  float feels = WD_NA;
  if (!wd_isna(d.current.humidex)) feels = d.current.humidex;
  else if (!wd_isna(d.current.windChill) && !wd_isna(d.current.temp) && d.current.temp <= 5.0f) feels = d.current.windChill;
  if (wd_isna(feels)) {
    lv_obj_add_flag(lbl_today_feels_like, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_clear_flag(lbl_today_feels_like, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text_fmt(lbl_today_feels_like, "%s %.0f°%c", strings->feels_like_temp,
                          (double)to_display_temp(feels, cfg.use_fahrenheit), cfg.use_fahrenheit ? 'F' : 'C');
  }
  bool night_now = d.current.iconCode >= 30 && d.current.iconCode <= 39 ? true : is_night_at(now);
  lv_img_set_src(img_today_icon, IMAGES[ec_icon_from_code(d.current.iconCode, night_now)]);

  // Jour de la semaine d'aujourd'hui, d'après l'horodatage ECCC (fiable avant NTP).
  time_t ref = d.meta.lastUpdatedUtc > 0 ? d.meta.lastUpdatedUtc : now;
  struct tm lt;
  localtime_r(&ref, &lt);
  int wday_today = lt.tm_wday;

  for (int i = 0; i < 7; i++) {
    if (i < d.dailyCount) {
      const WeatherDay& day = d.daily[i];
      const char* dayStr = (i == 0 && cfg.language != LANG_FR) ? strings->today
                                                               : strings->weekdays[(wday_today + day.dayOffset) % 7];
      lv_label_set_text(lbl_daily_day[i], dayStr);
      set_temp_label(lbl_daily_high[i], day.high, true);
      set_temp_label(lbl_daily_low[i], day.low, true);
      lv_img_set_src(img_daily[i], ICONS[ec_icon_from_code(day.iconCode, day.iconIsNight)]);
      lv_obj_clear_flag(img_daily[i], LV_OBJ_FLAG_HIDDEN);
    } else {
      lv_label_set_text(lbl_daily_day[i], "");
      lv_label_set_text(lbl_daily_high[i], "");
      lv_label_set_text(lbl_daily_low[i], "");
      lv_obj_add_flag(img_daily[i], LV_OBJ_FLAG_HIDDEN);
    }
  }

  for (int i = 0; i < 7; i++) {
    if (i < d.hourlyCount) {
      const WeatherHour& h = d.hourly[i];
      struct tm ht;
      localtime_r(&h.timeUtc, &ht);
      char hour_name[16];
      format_hour(ht.tm_hour, cfg.use_24_hour, strings, hour_name, sizeof hour_name);
      lv_label_set_text(lbl_hourly[i], hour_name);
      if (h.pop >= 0) lv_label_set_text_fmt(lbl_precipitation_probability[i], "%d%%", h.pop);
      else lv_label_set_text(lbl_precipitation_probability[i], "");
      set_temp_label(lbl_hourly_temp[i], h.temp, true);
      lv_img_set_src(img_hourly[i], ICONS[ec_icon_from_code(h.iconCode, is_night_at(h.timeUtc))]);
      lv_obj_clear_flag(img_hourly[i], LV_OBJ_FLAG_HIDDEN);
    } else {
      lv_label_set_text(lbl_hourly[i], "");
      lv_label_set_text(lbl_precipitation_probability[i], "");
      lv_label_set_text(lbl_hourly_temp[i], "");
      lv_obj_add_flag(img_hourly[i], LV_OBJ_FLAG_HIDDEN);
    }
  }
}

static void screen_event_cb(lv_event_t *e) { create_settings_window(); }

static void daily_cb(lv_event_t *e) {
  const LocalizedStrings* strings = get_strings(cfg.language);
  lv_obj_add_flag(box_daily, LV_OBJ_FLAG_HIDDEN);
  lv_label_set_text(lbl_forecast, strings->hourly_forecast);
  lv_obj_clear_flag(box_hourly, LV_OBJ_FLAG_HIDDEN);
}

static void hourly_cb(lv_event_t *e) {
  const LocalizedStrings* strings = get_strings(cfg.language);
  lv_obj_add_flag(box_hourly, LV_OBJ_FLAG_HIDDEN);
  lv_label_set_text(lbl_forecast, strings->seven_day_forecast);
  lv_obj_clear_flag(box_daily, LV_OBJ_FLAG_HIDDEN);
}

// ---------------------------------------------------------------- dialogue Ville
static void ta_event_cb(lv_event_t *e) {
  lv_obj_t *ta = (lv_obj_t *)lv_event_get_target(e);
  lv_obj_t *k = (lv_obj_t *)lv_event_get_user_data(e);
  lv_keyboard_set_textarea(k, ta);
  lv_obj_move_foreground(k);
  lv_obj_clear_flag(k, LV_OBJ_FLAG_HIDDEN);
}

static void kb_event_cb(lv_event_t *e) {
  lv_obj_add_flag((lv_obj_t *)lv_event_get_target(e), LV_OBJ_FLAG_HIDDEN);
  if (lv_event_get_code(e) == LV_EVENT_READY) {
    const char *loc = lv_textarea_get_text(loc_ta);
    if (strlen(loc) > 0) do_site_search(loc);
  }
}

static void ta_defocus_cb(lv_event_t *e) {
  lv_obj_add_flag((lv_obj_t *)lv_event_get_user_data(e), LV_OBJ_FLAG_HIDDEN);
}

static void ensure_keyboard() {
  if (kb) return;
  kb = lv_keyboard_create(lv_scr_act());
  lv_keyboard_set_mode(kb, LV_KEYBOARD_MODE_TEXT_LOWER);
  lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
  lv_obj_add_event_cb(kb, kb_event_cb, LV_EVENT_READY, NULL);
  lv_obj_add_event_cb(kb, kb_event_cb, LV_EVENT_CANCEL, NULL);
}

static void do_site_search(const char *q) {
  site_count = ec_search(q, cfg.language, sites, EC_SEARCH_MAX);
  if (site_count < 0) site_count = 0;
  populate_results_dropdown();
}

static void populate_results_dropdown() {
  static char dd_opts[EC_SEARCH_MAX * 100];
  dd_opts[0] = '\0';
  for (int i = 0; i < site_count; i++) {
    char line[100];
    if (sites[i].region[0]) snprintf(line, sizeof line, "%s, %s\n", sites[i].name, sites[i].region);
    else snprintf(line, sizeof line, "%s\n", sites[i].name);
    strncat(dd_opts, line, sizeof dd_opts - strlen(dd_opts) - 1);
  }
  if (site_count > 0) {
    lv_dropdown_set_options_static(results_dd, dd_opts);
    lv_obj_add_flag(results_dd, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(btn_close_loc, lv_palette_main(LV_PALETTE_GREEN), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(btn_close_loc, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(btn_close_loc, lv_palette_darken(LV_PALETTE_GREEN, 1), LV_PART_MAIN | LV_STATE_PRESSED);
    lv_obj_add_flag(btn_close_loc, LV_OBJ_FLAG_CLICKABLE);
  } else {
    lv_dropdown_set_options(results_dd, "");
  }
}

static void location_save_event_cb(lv_event_t *e) {
  uint16_t idx = lv_dropdown_get_selected(results_dd);
  if (idx >= site_count) return;
  snprintf(cfg.site_id, sizeof cfg.site_id, "%s", sites[idx].id);
  snprintf(cfg.site_name, sizeof cfg.site_name, "%s", sites[idx].name);
  config_save(cfg);
  Serial.printf("Site choisi : %s (%s)\n", cfg.site_name, cfg.site_id);
  if (lbl_loc) lv_label_set_text(lbl_loc, cfg.site_name);
  lv_obj_del(location_win);
  location_win = nullptr;
  refresh_weather();
}

static void location_cancel_event_cb(lv_event_t *e) {
  lv_obj_del(location_win);
  location_win = nullptr;
}

static void change_location_event_cb(lv_event_t *e) {
  if (location_win) return;
  create_location_dialog();
}

static void create_location_dialog() {
  const LocalizedStrings* strings = get_strings(cfg.language);
  ensure_keyboard();
  location_win = lv_win_create(lv_scr_act());
  lv_obj_t *title = lv_win_add_title(location_win, strings->change_location);
  lv_obj_t *header = lv_win_get_header(location_win);
  lv_obj_set_style_height(header, 30, 0);
  lv_obj_set_style_text_font(title, get_font_16(), 0);
  lv_obj_set_style_margin_left(title, 10, 0);
  lv_obj_set_size(location_win, 240, 320);
  lv_obj_center(location_win);

  lv_obj_t *cont = lv_win_get_content(location_win);

  lv_obj_t *lbl = lv_label_create(cont);
  lv_label_set_text(lbl, strings->city);
  lv_obj_set_style_text_font(lbl, get_font_14(), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_align(lbl, LV_ALIGN_TOP_LEFT, 5, 10);

  loc_ta = lv_textarea_create(cont);
  lv_textarea_set_one_line(loc_ta, true);
  lv_textarea_set_placeholder_text(loc_ta, strings->city_placeholder);
  lv_obj_set_width(loc_ta, 170);
  lv_obj_align_to(loc_ta, lbl, LV_ALIGN_OUT_RIGHT_MID, 5, 0);
  lv_obj_add_event_cb(loc_ta, ta_event_cb, LV_EVENT_CLICKED, kb);
  lv_obj_add_event_cb(loc_ta, ta_defocus_cb, LV_EVENT_DEFOCUSED, kb);

  lv_obj_t *lbl2 = lv_label_create(cont);
  lv_label_set_text(lbl2, strings->search_results);
  lv_obj_set_style_text_font(lbl2, get_font_14(), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_align(lbl2, LV_ALIGN_TOP_LEFT, 5, 50);

  results_dd = lv_dropdown_create(cont);
  lv_obj_set_width(results_dd, 200);
  lv_obj_align(results_dd, LV_ALIGN_TOP_LEFT, 5, 70);
  lv_obj_set_style_text_font(results_dd, get_font_14(), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_font(results_dd, get_font_14(), LV_PART_SELECTED | LV_STATE_DEFAULT);
  lv_obj_t *list = lv_dropdown_get_list(results_dd);
  lv_obj_set_style_text_font(list, get_font_14(), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_dropdown_set_options(results_dd, "");
  lv_obj_clear_flag(results_dd, LV_OBJ_FLAG_CLICKABLE);
  site_count = 0;

  btn_close_loc = lv_btn_create(cont);
  lv_obj_set_size(btn_close_loc, 80, 40);
  lv_obj_align(btn_close_loc, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
  lv_obj_add_event_cb(btn_close_loc, location_save_event_cb, LV_EVENT_CLICKED, NULL);
  lv_obj_set_style_bg_color(btn_close_loc, lv_palette_main(LV_PALETTE_GREY), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_bg_opa(btn_close_loc, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_bg_color(btn_close_loc, lv_palette_darken(LV_PALETTE_GREY, 1), LV_PART_MAIN | LV_STATE_PRESSED);
  lv_obj_clear_flag(btn_close_loc, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_t *lbl_close = lv_label_create(btn_close_loc);
  lv_label_set_text(lbl_close, strings->save);
  lv_obj_set_style_text_font(lbl_close, get_font_14(), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_center(lbl_close);

  lv_obj_t *btn_cancel_loc = lv_btn_create(cont);
  lv_obj_set_size(btn_cancel_loc, 80, 40);
  lv_obj_align_to(btn_cancel_loc, btn_close_loc, LV_ALIGN_OUT_LEFT_MID, -5, 0);
  lv_obj_add_event_cb(btn_cancel_loc, location_cancel_event_cb, LV_EVENT_CLICKED, NULL);
  lv_obj_t *lbl_cancel = lv_label_create(btn_cancel_loc);
  lv_label_set_text(lbl_cancel, strings->cancel);
  lv_obj_set_style_text_font(lbl_cancel, get_font_14(), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_center(lbl_cancel);
}

// ---------------------------------------------------------------- réinitialisation Wi-Fi
static void reset_wifi_event_handler(lv_event_t *e) {
  const LocalizedStrings* strings = get_strings(cfg.language);
  lv_obj_t *mbox = lv_msgbox_create(lv_scr_act());
  lv_obj_t *title = lv_msgbox_add_title(mbox, strings->reset);
  lv_obj_set_style_margin_left(title, 10, 0);
  lv_obj_set_style_text_font(title, get_font_16(), 0);
  lv_obj_t *text = lv_msgbox_add_text(mbox, strings->reset_confirmation);
  lv_obj_set_style_text_font(text, get_font_12(), 0);
  lv_msgbox_add_close_button(mbox);
  lv_obj_t *btn_no = lv_msgbox_add_footer_button(mbox, strings->cancel);
  lv_obj_set_style_text_font(btn_no, get_font_12(), 0);
  lv_obj_t *btn_yes = lv_msgbox_add_footer_button(mbox, strings->reset);
  lv_obj_set_style_text_font(btn_yes, get_font_12(), 0);
  lv_obj_set_style_bg_color(btn_yes, lv_palette_main(LV_PALETTE_RED), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_bg_color(btn_yes, lv_palette_darken(LV_PALETTE_RED, 1), LV_PART_MAIN | LV_STATE_PRESSED);
  lv_obj_set_style_text_color(btn_yes, lv_color_white(), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_width(mbox, 230);
  lv_obj_center(mbox);
  lv_obj_set_style_border_width(mbox, 2, LV_PART_MAIN);
  lv_obj_set_style_border_color(mbox, lv_color_black(), LV_PART_MAIN);
  lv_obj_set_style_border_opa(mbox, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_radius(mbox, 4, LV_PART_MAIN);
  lv_obj_add_event_cb(btn_yes, reset_confirm_yes_cb, LV_EVENT_CLICKED, mbox);
  lv_obj_add_event_cb(btn_no, reset_confirm_no_cb, LV_EVENT_CLICKED, mbox);
}

static void reset_confirm_yes_cb(lv_event_t *e) {
  Serial.println("Effacement des identifiants Wi-Fi et redémarrage");
  WiFiManager wm;
  wm.resetSettings();
  delay(100);
  esp_restart();
}

static void reset_confirm_no_cb(lv_event_t *e) {
  lv_obj_del((lv_obj_t *)lv_event_get_user_data(e));
}

// ---------------------------------------------------------------- réglages
// Une ligne « étiquette + contrôle », dans une colonne flex qui défile.
static lv_obj_t* settings_row(lv_obj_t* parent, const char* text) {
  lv_obj_t* row = lv_obj_create(parent);
  lv_obj_remove_style_all(row);
  lv_obj_set_size(row, LV_PCT(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(row, 6, 0);
  lv_obj_t* lbl = lv_label_create(row);
  lv_label_set_text(lbl, text);
  lv_obj_set_style_text_font(lbl, get_font_12(), LV_PART_MAIN | LV_STATE_DEFAULT);
  return row;
}

static lv_obj_t* settings_switch(lv_obj_t* row, bool on) {
  lv_obj_t* sw = lv_switch_create(row);
  if (on) lv_obj_add_state(sw, LV_STATE_CHECKED); else lv_obj_remove_state(sw, LV_STATE_CHECKED);
  lv_obj_add_event_cb(sw, settings_event_handler, LV_EVENT_VALUE_CHANGED, NULL);
  return sw;
}

static lv_obj_t* settings_dropdown(lv_obj_t* row, const char* options, uint16_t selected, int width) {
  lv_obj_t* dd = lv_dropdown_create(row);
  lv_dropdown_set_options(dd, options);
  lv_dropdown_set_selected(dd, selected);
  lv_obj_set_width(dd, width);
  lv_obj_set_style_text_font(dd, get_font_12(), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_font(dd, get_font_12(), LV_PART_SELECTED | LV_STATE_DEFAULT);
  lv_obj_set_style_text_font(lv_dropdown_get_list(dd), get_font_12(), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_add_event_cb(dd, settings_event_handler, LV_EVENT_VALUE_CHANGED, NULL);
  return dd;
}

static const char* HOUR_OPTIONS =
  "0\n1\n2\n3\n4\n5\n6\n7\n8\n9\n10\n11\n12\n13\n14\n15\n16\n17\n18\n19\n20\n21\n22\n23";

static void create_settings_window() {
  if (settings_win) return;
  const LocalizedStrings* strings = get_strings(cfg.language);
  ensure_keyboard();

  settings_win = lv_win_create(lv_scr_act());
  lv_obj_t *header = lv_win_get_header(settings_win);
  lv_obj_set_style_height(header, 30, 0);
  lv_obj_t *title = lv_win_add_title(settings_win, strings->aura_settings);
  lv_obj_set_style_text_font(title, get_font_16(), 0);
  lv_obj_set_style_margin_left(title, 10, 0);
  lv_obj_set_size(settings_win, 240, 320);
  lv_obj_center(settings_win);

  lv_obj_t *cont = lv_win_get_content(settings_win);
  lv_obj_set_flex_flow(cont, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(cont, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
  lv_obj_set_style_pad_row(cont, 8, 0);
  lv_obj_set_scrollbar_mode(cont, LV_SCROLLBAR_MODE_AUTO);

  // Luminosité
  lv_obj_t* row = settings_row(cont, strings->brightness);
  lv_obj_t *slider = lv_slider_create(row);
  lv_slider_set_range(slider, 1, 255);
  lv_slider_set_value(slider, cfg.brightness, LV_ANIM_OFF);
  lv_obj_set_width(slider, 100);
  lv_obj_add_event_cb(slider, [](lv_event_t *e){
    lv_obj_t *s = (lv_obj_t*)lv_event_get_target(e);
    cfg.brightness = lv_slider_get_value(s);
    analogWrite(LCD_BACKLIGHT_PIN, cfg.brightness);
  }, LV_EVENT_VALUE_CHANGED, NULL);

  // Mode nuit : interrupteur, heures, luminosité de nuit
  row = settings_row(cont, strings->use_night_mode);
  night_mode_switch = settings_switch(row, cfg.use_night_mode);

  row = settings_row(cont, strings->night_start);
  night_start_dd = settings_dropdown(row, HOUR_OPTIONS, cfg.night_start_hour, 60);
  lv_obj_t* lbl_end = lv_label_create(row);
  lv_label_set_text(lbl_end, strings->night_end);
  lv_obj_set_style_text_font(lbl_end, get_font_12(), LV_PART_MAIN | LV_STATE_DEFAULT);
  night_end_dd = settings_dropdown(row, HOUR_OPTIONS, cfg.night_end_hour, 60);

  row = settings_row(cont, strings->night_brightness);
  lv_obj_t *nslider = lv_slider_create(row);
  lv_slider_set_range(nslider, 0, 80);
  lv_slider_set_value(nslider, cfg.night_brightness, LV_ANIM_OFF);
  lv_obj_set_width(nslider, 90);
  lv_obj_add_event_cb(nslider, [](lv_event_t *e){
    lv_obj_t *s = (lv_obj_t*)lv_event_get_target(e);
    cfg.night_brightness = (uint8_t)lv_slider_get_value(s);
    if (night_mode_active && !temp_screen_wakeup_active) analogWrite(LCD_BACKLIGHT_PIN, cfg.night_brightness);
  }, LV_EVENT_VALUE_CHANGED, NULL);

  // °F et 24 h sur une même ligne
  row = settings_row(cont, strings->use_fahrenheit);
  unit_switch = settings_switch(row, cfg.use_fahrenheit);
  lv_obj_t* lbl_24 = lv_label_create(row);
  lv_label_set_text(lbl_24, strings->use_24hr);
  lv_obj_set_style_text_font(lbl_24, get_font_12(), LV_PART_MAIN | LV_STATE_DEFAULT);
  clock_24hr_switch = settings_switch(row, cfg.use_24_hour);

  // Fuseau horaire
  row = settings_row(cont, strings->timezone);
  tz_dropdown = settings_dropdown(row, TZ_OPTIONS, cfg.tz_index, 130);

  // Langue
  row = settings_row(cont, strings->language_label);
  language_dropdown = settings_dropdown(row, "English\nEspañol\nDeutsch\nFrançais\nTürkçe\nSvenska\nItaliano", cfg.language, 120);

  // Lieu
  row = settings_row(cont, strings->location);
  lbl_loc = lv_label_create(row);
  lv_label_set_text(lbl_loc, cfg.site_name[0] ? cfg.site_name : "--");
  lv_obj_set_style_text_font(lbl_loc, get_font_12(), LV_PART_MAIN | LV_STATE_DEFAULT);

  // Boutons : Lieu, Wi-Fi, Fermer
  row = settings_row(cont, "");
  lv_obj_t *btn_change_loc = lv_btn_create(row);
  lv_obj_set_size(btn_change_loc, 70, 36);
  lv_obj_add_event_cb(btn_change_loc, change_location_event_cb, LV_EVENT_CLICKED, NULL);
  lv_obj_t *lbl_chg = lv_label_create(btn_change_loc);
  lv_label_set_text(lbl_chg, strings->location_btn);
  lv_obj_set_style_text_font(lbl_chg, get_font_12(), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_center(lbl_chg);

  lv_obj_t *btn_reset = lv_btn_create(row);
  lv_obj_set_size(btn_reset, 70, 36);
  lv_obj_set_style_bg_color(btn_reset, lv_palette_main(LV_PALETTE_RED), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_bg_color(btn_reset, lv_palette_darken(LV_PALETTE_RED, 1), LV_PART_MAIN | LV_STATE_PRESSED);
  lv_obj_add_event_cb(btn_reset, reset_wifi_event_handler, LV_EVENT_CLICKED, NULL);
  lv_obj_t *lbl_reset = lv_label_create(btn_reset);
  lv_label_set_text(lbl_reset, strings->reset_wifi);
  lv_obj_set_style_text_font(lbl_reset, get_font_12(), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_center(lbl_reset);

  btn_close_obj = lv_btn_create(row);
  lv_obj_set_size(btn_close_obj, 60, 36);
  lv_obj_add_event_cb(btn_close_obj, settings_event_handler, LV_EVENT_CLICKED, NULL);
  lv_obj_t *lbl_btn = lv_label_create(btn_close_obj);
  lv_label_set_text(lbl_btn, strings->close);
  lv_obj_set_style_text_font(lbl_btn, get_font_12(), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_center(lbl_btn);
}

static void close_settings_and_save() {
  config_save(cfg);
  lv_keyboard_set_textarea(kb, nullptr);
  lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
  lv_obj_del(settings_win);
  settings_win = nullptr;
  lbl_loc = nullptr;
}

static void settings_event_handler(lv_event_t *e) {
  lv_event_code_t code = lv_event_get_code(e);
  lv_obj_t *tgt = (lv_obj_t *)lv_event_get_target(e);

  if (code == LV_EVENT_VALUE_CHANGED) {
    if (tgt == unit_switch)       cfg.use_fahrenheit = lv_obj_has_state(unit_switch, LV_STATE_CHECKED);
    if (tgt == clock_24hr_switch) cfg.use_24_hour = lv_obj_has_state(clock_24hr_switch, LV_STATE_CHECKED);
    if (tgt == night_mode_switch) cfg.use_night_mode = lv_obj_has_state(night_mode_switch, LV_STATE_CHECKED);
    if (tgt == night_start_dd)    cfg.night_start_hour = (uint8_t)lv_dropdown_get_selected(night_start_dd);
    if (tgt == night_end_dd)      cfg.night_end_hour = (uint8_t)lv_dropdown_get_selected(night_end_dd);
    if (tgt == tz_dropdown) {
      cfg.tz_index = (uint8_t)lv_dropdown_get_selected(tz_dropdown);
      apply_timezone();
    }
    if (tgt == language_dropdown) {
      cfg.language = (Language)lv_dropdown_get_selected(language_dropdown);
      close_settings_and_save();
      lv_obj_clean(lv_scr_act());
      kb = nullptr;
      create_ui();
      refresh_weather();   // les textes ECCC changent de langue
      return;
    }
  }

  if (tgt == btn_close_obj && code == LV_EVENT_CLICKED) {
    close_settings_and_save();
    check_for_night_mode();
    ui_refresh(wx);       // unités / format d'heure
  }
}

// ---------------------------------------------------------------- mode nuit
static bool night_mode_should_be_active() {
  if (!cfg.use_night_mode) return false;
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo, 0)) return false;
  return night_mode_is_time(timeinfo.tm_hour, cfg.night_start_hour, cfg.night_end_hour);
}

static void activate_night_mode() {
  analogWrite(LCD_BACKLIGHT_PIN, cfg.night_brightness);
  night_mode_active = true;
}

static void deactivate_night_mode() {
  analogWrite(LCD_BACKLIGHT_PIN, cfg.brightness);
  night_mode_active = false;
}

static void check_for_night_mode() {
  bool night_mode_time = night_mode_should_be_active();
  if (night_mode_time && !night_mode_active && !temp_screen_wakeup_active) {
    activate_night_mode();
  } else if (!night_mode_time && night_mode_active) {
    deactivate_night_mode();
  }
}

static void handle_temp_screen_wakeup_timeout(lv_timer_t *timer) {
  if (temp_screen_wakeup_active) {
    temp_screen_wakeup_active = false;
    if (night_mode_should_be_active()) activate_night_mode();
  }
  if (temp_screen_wakeup_timer) {
    lv_timer_del(temp_screen_wakeup_timer);
    temp_screen_wakeup_timer = nullptr;
  }
}
