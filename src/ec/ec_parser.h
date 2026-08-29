#pragma once
#include <ArduinoJson.h>
#include "weather_data.h"
#include "i18n/translations.h"

// Clé de langue ECCC pour la langue d'interface : "fr" pour LANG_FR, "en" sinon (décision D9).
const char* ec_lang_key(Language lang);

// Construit le filtre ArduinoJson (deserializeJson + DeserializationOption::Filter)
// qui ne garde que les champs consommés par ec_parse, dans la langue demandée.
// Réduit un Feature de ~33 Ko à quelques Ko en RAM.
void ec_build_filter(JsonDocument& filter, Language lang);

// Remplit `out` (effacé d'abord) à partir d'un Feature ECCC
// {"type":"Feature","properties":{...}} de la collection citypageweather-realtime.
// Retourne false (out.meta.error renseigné) si `properties` manque ou si ni
// conditions actuelles ni prévisions ne sont présentes. Tout champ absent
// prend la valeur « absente » (WD_NA / -1 / "").
bool ec_parse(JsonVariantConst feature, Language lang, WeatherData& out);
