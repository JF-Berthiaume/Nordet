// Page daily — squelette provisoire (titre seulement).
#include "ui_internal.h"

void ui_daily_create(lv_obj_t* tile) {
  const LocalizedStrings* s = get_strings(cfg.language);
  ui_page_title(tile, s->page_daily);
}

void ui_daily_refresh(const WeatherData& d) { (void)d; }
