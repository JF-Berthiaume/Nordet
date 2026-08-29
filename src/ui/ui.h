#pragma once
#include "weather_data.h"

// Construit toute l'interface sur l'écran actif (préalablement vidé).
void ui_create();
// Repeint toutes les pages à partir des données.
void ui_refresh(const WeatherData& d);
// Écran d'attente du portail Wi-Fi.
void ui_show_wifi_splash();
// Ouvre le dialogue de choix de ville (au premier démarrage sans site).
void ui_location_open();
