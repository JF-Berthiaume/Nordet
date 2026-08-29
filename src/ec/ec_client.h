#pragma once
#include "weather_data.h"
#include "i18n/translations.h"

#define EC_SEARCH_MAX 6

struct EcSite { char id[16]; char name[48]; char region[48]; };

// Télécharge (HTTPS, flux filtré) et analyse la page-ville ECCC `site_id`.
// Succès : `out` remplacé, out.meta.ok = true. Échec : `out` inchangé sauf
// out.meta.error (l'appelant garde ses anciennes données).
bool ec_fetch(const char* site_id, Language lang, WeatherData& out);

// Cote air santé (AQHI) : prévision horaire ECCC la plus proche de maintenant
// pour la station `location_id` (ex. "EHHUN"). Remplit `out` (valid = false
// si rien d'exploitable). Retourne true si la requête a réussi.
bool ec_fetch_aqhi(const char* location_id, time_t now_utc, WeatherAqhi& out);

// Recherche plein texte de sites ECCC (`q=`). Retourne le nombre de
// résultats écrits dans `results` (0..max), ou -1 sur erreur réseau.
int ec_search(const char* query, Language lang, EcSite* results, int max);
