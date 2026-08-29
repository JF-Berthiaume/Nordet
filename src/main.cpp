// Nordet — afficheur météo tactique sur ESP32-2432S028R (CYD), données d'Environnement Canada.
// Fork d'Aura (Surrey-Homeware, GPL-3.0).
// Ici : matériel, Wi-Fi, minuteries, mode nuit, services app_* pour l'interface (src/ui/).
#include <Arduino.h>
#include <WiFiManager.h>
#include <WiFi.h>
#include <time.h>
#include <string.h>
#include <lvgl.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include "esp_system.h"

#include "app.h"
#include "night_mode_rules.h"
#include "ui/ui.h"

#define XPT2046_IRQ 36
#define XPT2046_MOSI 32
#define XPT2046_MISO 39
#define XPT2046_CLK 25
#define XPT2046_CS 33
#define LCD_BACKLIGHT_PIN 21
#define SCREEN_WIDTH 240
#define SCREEN_HEIGHT 320
#define DRAW_BUF_SIZE (SCREEN_WIDTH * SCREEN_HEIGHT / 10 * (LV_COLOR_DEPTH / 8))
#define NIGHT_WAKE_MS 15000

AppConfig cfg;
WeatherData wx;

static SPIClass touchscreenSPI = SPIClass(VSPI);
static XPT2046_Touchscreen touchscreen(XPT2046_CS, XPT2046_IRQ);
static uint32_t draw_buf[DRAW_BUF_SIZE / 4];
static lv_display_t* display = nullptr;

static bool night_mode_active = false;
static bool temp_screen_wakeup_active = false;
static lv_timer_t* temp_screen_wakeup_timer = nullptr;

// ---------------------------------------------------------------- mode nuit (conservé)
static bool night_mode_should_be_active() {
  if (!cfg.use_night_mode) return false;
  struct tm t;
  if (!getLocalTime(&t, 0)) return false;
  return night_mode_is_time(t.tm_hour, cfg.night_start_hour, cfg.night_end_hour);
}

static void activate_night_mode()   { analogWrite(LCD_BACKLIGHT_PIN, cfg.night_brightness); night_mode_active = true; }
static void deactivate_night_mode() { analogWrite(LCD_BACKLIGHT_PIN, cfg.brightness); night_mode_active = false; }

void app_night_check() {
  bool t = night_mode_should_be_active();
  if (t && !night_mode_active && !temp_screen_wakeup_active) activate_night_mode();
  else if (!t && night_mode_active) deactivate_night_mode();
}

bool app_night_active() { return night_mode_active && !temp_screen_wakeup_active; }

static void wake_timeout(lv_timer_t*) {
  if (temp_screen_wakeup_active) {
    temp_screen_wakeup_active = false;
    if (night_mode_should_be_active()) activate_night_mode();
  }
  if (temp_screen_wakeup_timer) { lv_timer_del(temp_screen_wakeup_timer); temp_screen_wakeup_timer = nullptr; }
}

static void night_tick(lv_timer_t*) { app_night_check(); }

// ---------------------------------------------------------------- tactile
static void touchscreen_read(lv_indev_t*, lv_indev_data_t* data) {
  if (touchscreen.tirqTouched() && touchscreen.touched()) {
    TS_Point p = touchscreen.getPoint();
    ui_activity();
    int x = map(p.x, 200, 3700, 1, SCREEN_WIDTH);
    int y = map(p.y, 240, 3800, 1, SCREEN_HEIGHT);
    if (night_mode_active) {
      analogWrite(LCD_BACKLIGHT_PIN, cfg.brightness);
      if (temp_screen_wakeup_timer) lv_timer_del(temp_screen_wakeup_timer);
      temp_screen_wakeup_timer = lv_timer_create(wake_timeout, NIGHT_WAKE_MS, NULL);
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

// ---------------------------------------------------------------- services app_*
void app_apply_timezone() {
  configTzTime(TZ_TABLE[cfg.tz_index].posix, "pool.ntp.org", "time.nist.gov");
  Serial.printf("Fuseau : %s (%s)\n", TZ_TABLE[cfg.tz_index].label, TZ_TABLE[cfg.tz_index].posix);
}

void app_backlight(uint32_t value) { analogWrite(LCD_BACKLIGHT_PIN, value); }

void app_apply_rotation() {
  // LVGL 9 fait tourner le rendu ET les coordonnées du pointeur (lv_indev.c).
  if (display) lv_display_set_rotation(display, cfg.rotate_180 ? LV_DISPLAY_ROTATION_180 : LV_DISPLAY_ROTATION_0);
}

int app_search_sites(const char* q, EcSite* out, int max) { return ec_search(q, cfg.language, out, max); }

void app_reset_wifi() {
  Serial.println("Effacement des identifiants Wi-Fi et redémarrage");
  WiFiManager wm;
  wm.resetSettings();
  delay(100);
  esp_restart();
}

void app_refresh_weather() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi perdu, reconnexion…");
    WiFi.disconnect();
    WiFiManager wm;
    wm.autoConnect(DEFAULT_CAPTIVE_SSID);
    delay(1000);
    if (WiFi.status() != WL_CONNECTED) { Serial.println("Wi-Fi toujours indisponible"); return; }
    Serial.println("Wi-Fi rétabli");
  }
  if (cfg.site_id[0] == '\0') { Serial.println("Aucun site ECCC configuré"); return; }
  Serial.printf("Avant lecture : tas libre %u, plus gros bloc %u\n", (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap());
  bool ok = ec_fetch(cfg.site_id, cfg.language, wx);
  if (!ok && strstr(wx.meta.error, "NoMemory")) {
    Serial.println("Mémoire insuffisante : libération de la page affichée, nouvel essai");
    ui_page_release();
    ok = ec_fetch(cfg.site_id, cfg.language, wx);
    ui_page_restore();
  }
  if (ok) {
    if (cfg.aqhi_station > 0 && cfg.aqhi_station < AQHI_STATION_COUNT)
      ec_fetch_aqhi(AQHI_STATIONS[cfg.aqhi_station].id, time(nullptr), wx.aqhi);
    Serial.printf("ECCC OK : %s, %.1f °C, %s, %d jours, %d heures, %d alerte(s)\n",
                  wx.meta.siteName, (double)wx.current.temp, wx.current.condition,
                  wx.dailyCount, wx.hourlyCount, wx.alertCount);
    ui_refresh(wx);
  } else {
    Serial.printf("ECCC échec : %s (anciennes données conservées)\n", wx.meta.error);
  }
}

void app_rebuild_ui() {
  lv_obj_clean(lv_scr_act());
  ui_create();
  app_refresh_weather();   // les textes ECCC changent de langue
}

// ---------------------------------------------------------------- démarrage
static void migrate_legacy_location() {
  if (cfg.site_id[0] != '\0' || cfg.legacy_location[0] == '\0') return;
  char q[64];
  snprintf(q, sizeof q, "%s", cfg.legacy_location);
  char* comma = strchr(q, ',');
  if (comma) *comma = '\0';
  Serial.printf("Migration du lieu « %s » vers un site ECCC…\n", q);
  EcSite found[EC_SEARCH_MAX];
  int n = ec_search(q, cfg.language, found, EC_SEARCH_MAX);
  if (n > 0) {
    snprintf(cfg.site_id, sizeof cfg.site_id, "%s", found[0].id);
    snprintf(cfg.site_name, sizeof cfg.site_name, "%s", found[0].name);
    config_save(cfg);
    Serial.printf("Site ECCC : %s (%s)\n", cfg.site_name, cfg.site_id);
  } else {
    Serial.println("Migration impossible : aucun site trouvé");
  }
}

static void ap_mode_callback(WiFiManager*) {
  ui_show_wifi_splash();
  uint32_t start = millis();
  while (millis() - start < 200) { lv_timer_handler(); delay(5); }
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

  display = lv_tft_espi_create(SCREEN_WIDTH, SCREEN_HEIGHT, draw_buf, sizeof(draw_buf));
  lv_indev_t* indev = lv_indev_create();
  lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(indev, touchscreen_read);

  config_load(cfg);
  weather_data_clear(wx);
  analogWrite(LCD_BACKLIGHT_PIN, cfg.brightness);
  app_apply_rotation();
  Serial.printf("Config : site=%s (%s) lang=%d nuit=%d %02d-%02d lum=%u/%u tz=%d\n",
                cfg.site_id, cfg.site_name, (int)cfg.language, (int)cfg.use_night_mode,
                cfg.night_start_hour, cfg.night_end_hour, cfg.night_brightness, cfg.brightness, cfg.tz_index);

  WiFiManager wm;
  wm.setAPCallback(ap_mode_callback);
  wm.autoConnect(DEFAULT_CAPTIVE_SSID);

  app_apply_timezone();
  lv_timer_create(night_tick, 1000, NULL);

  lv_obj_clean(lv_scr_act());
  ui_create();
  migrate_legacy_location();
  if (cfg.site_id[0] == '\0') ui_location_open();
  else app_refresh_weather();
}

void loop() {
  lv_timer_handler();
  static uint32_t last = millis();
  if (millis() - last >= (uint32_t)REFRESH_MINUTES[cfg.refresh_idx] * 60000UL) { app_refresh_weather(); last = millis(); }
  lv_tick_inc(5);
  delay(5);
}
