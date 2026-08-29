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
    // --- jour et nuit (10–29) ---
    case 10: return ICON_CLOUDY;
    case 11: return ICON_SHOWERS_RAIN;               // précipitations (observation)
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
    // --- phénomènes (40–48) ---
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
