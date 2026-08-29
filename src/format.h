#pragma once
#include <stddef.h>
#include <time.h>
#include "i18n/translations.h"

// Jour de la semaine, 0 = dimanche … 6 = samedi (algorithme de Sakamoto).
int day_of_week(int y, int m, int d);

// Heure formatée comme l'Aura d'origine. `out` reçoit toujours une chaîne
// terminée, tronquée si `n` est trop petit.
void format_hour(int hour, bool use_24h, const LocalizedStrings* s, char* out, size_t n);

// Encodage URL (RFC 3986). Un caractère encodé (%XX) n'est écrit que s'il
// tient en entier dans `out`.
void url_encode(const char* in, char* out, size_t n);

// "2026-08-29T04:00:00Z" → secondes depuis l'époque (UTC). 0 si invalide.
time_t parse_iso8601_utc(const char* s);

// Vrai si le nom de période ECCC désigne une nuit ("Tonight", "Saturday night",
// "Ce soir et cette nuit", "Samedi soir et nuit"). Insensible à la casse.
bool is_night_period_name(const char* name);

// Probabilité de précipitations (%) lue dans un texte ECCC
// ("30 pour cent de probabilité…", "30 percent chance…"). -1 si absente.
int ec_pop_from_text(const char* text);

// °C → valeur affichée (°F si demandé). WD_NA reste WD_NA.
float to_display_temp(float celsius, bool use_fahrenheit);
