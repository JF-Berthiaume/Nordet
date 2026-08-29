# Aura EC — refonte de l'afficheur météo (devis de conception)

Date : 2026-08-28 · Auteur : J-F Berthiaume, avec Claude · Statut : **approuvé par J-F le 2026-08-28** (réponses consignées en §2 et §5)

## 1. Objectif

Transformer Aura (afficheur météo sur « Cheap Yellow Display », ESP32-2432S028R,
écran tactile 2,8 po **portrait 240 × 320**) en un afficheur alimenté par
**Environnement et Changement climatique Canada (ECCC)**, avec plus
d'indicateurs, plusieurs pages, plus d'options, et le **mode jour/nuit conservé**.

Ce qui motive le changement : Aura d'origine n'affiche que température, ressenti,
7 jours (min/max) et 7 heures (température + probabilité de précipitations),
depuis Open-Meteo. J-F veut les données d'ECCC (observations de station, alertes,
UV, humidex/refroidissement éolien, quantités de neige) et une interface un peu
plus riche.

### Hors périmètre (volontairement)

- Mise à jour par Wi-Fi (OTA) : la flash de 4 Mo est trop pleine (2,2 Mo d'app,
  partition « Huge App » sans OTA). On flashe par USB.
- Capteurs locaux, autres cartes, orientation paysage.
- Nouvelles langues ; nouvelles icônes météo (on garde les 26 images + 26 icônes
  actuelles, avec une table de correspondance depuis les codes ECCC).
- Observations de qualité de l'air (la collection est vide au moment de l'étude) ;
  seules les **prévisions** de cote air santé (CAS/AQHI) sont envisagées, en option.
- Installeur web public : l'appareil est celui de J-F ; un `.bin` suffit.

## 2. Décisions actées

| # | Décision | Pourquoi |
|---|---|---|
| D1 | **Source unique : API GeoMet d'ECCC** (`api.weather.gc.ca`, collection `citypageweather-realtime`, JSON, sans clé). Open-Meteo est **retiré** (données et géocodage). | C'est la demande. ECCC donne observations réelles, alertes, UV, humidex, quantités ; Open-Meteo n'aurait rien apporté de plus. Maintenir deux parseurs serait du poids mort. |
| D2 | La couche « données » est isolée derrière une interface (`WeatherSource` → `WeatherData`), sans dépendance à LVGL ni à `Arduino.h`. | ECCC étiquette la collection **« experimental »** ; si elle change, on ne touche qu'un module. Et c'est ce qui rend le parseur testable sans matériel. |
| D3 | Orientation **portrait**, inchangée. Option « rotation 180° » dans les réglages. | Confirmé par J-F. La rotation ne coûte rien et règle les cas de câble mal placé. |
| D4 | **Mode nuit conservé** tel quel (assombrissement automatique, réveil 15 s au toucher), avec heures de début/fin et luminosité de nuit réglables. | Exigence explicite de J-F. |
| D5 | Approche « B » : écran d'accueil enrichi + **pages à balayer** (LVGL `tileview`), pas un écran unique surchargé ni une réécriture. | 240 × 320 sature vite ; plusieurs pages restent lisibles à 1 m. |
| D6 | PlatformIO remplace l'IDE Arduino (fait au jalon 0). Le `.ino` devient des `.cpp` modulaires. | Compilation et flashage en ligne de commande, reproductibles ; tests natifs possibles. |
| D7 | HTTPS vers ECCC **sans validation du certificat** (`setInsecure`). | Données publiques en lecture seule ; épingler une AC casserait à sa rotation. Documenté dans le code. |
| D8 | Fuseau horaire : **réglage explicite** (liste des fuseaux canadiens, **défaut Est / Montréal**, choix de J-F), via chaîne POSIX et `configTzTime`. | ECCC ne fournit que des horodatages UTC ; l'heure d'été est gérée correctement par le système, pas par un décalage fixe. |
| D9 | Textes de conditions/prévisions : **français** si la langue est FR, **anglais** sinon. Les étiquettes de l'interface restent traduites dans les 7 langues. | ECCC est bilingue, pas heptalingue. |
| D10 | Licence GPL 3.0 conservée ; le fork reste public sur le GitHub de J-F. | Obligation de la licence d'origine. |

## 3. Source de données ECCC — ce qu'on utilise

Sondé le 2026-08-28. Un site = une entité (ex. `qc-147` = Montréal), ~33 Ko de JSON
bilingue (chaque valeur existe en `en` et `fr`). Le paramètre `properties=` n'est
**pas** honoré : on filtre côté ESP32, en flux.

| Bloc | Champs retenus |
|---|---|
| `currentConditions` | `station.value`, `timestamp`, `condition`, `iconCode.value`, `temperature.value`, `dewpoint.value`, `relativeHumidity.value`, `wind.speed/gust/direction/bearing`, `pressure.value/tendency`, `windChill.value`, `humidex.value` (présents selon la saison) |
| `forecastGroup.forecasts[]` (12 périodes jour/nuit) | `period.textForecastName`, `temperatures.temperature[].class/value`, `abbreviatedForecast.icon.value/textSummary/pop`, `uv.index/category` (jour), `humidex.calculated`, `precipitation.accumulation.amount/name`, `winds.periods[0].speed/gust/direction`, `textSummary` |
| `forecastGroup.regionalNormals` | max/min normaux |
| `hourlyForecastGroup.hourlyForecasts[]` (24 h) | `timestamp` (UTC), `condition`, `iconCode.value`, `temperature.value`, `lop.value`, `wind.speed/gust/direction`, `humidex.value`, `windChill.value` |
| `warnings[]` | `type`, `description`, `alertColourLevel`, `priority`, `expiryTime` |
| `riseSet` | `sunrise`, `sunset` (UTC) |
| `name`, `region`, `lastUpdated` | en-tête |

Recherche de ville : `GET /collections/citypageweather-realtime/items?q=<texte>&limit=10&skipGeometry=true`
(fonctionne avec les accents). On stocke l'`id` du site en NVS.

Cote air santé (option) : `aqhi-stations` (3 stations au Québec : Gatineau `EGLTT`,
Montréal `EHHUN`, Québec `EHTWR`) et `aqhi-forecasts-realtime` filtrée par
`location_id`. Affichée seulement si une station est à moins de ~60 km du site. **J-F : oui, station Montréal** (son site est à ~35 km).

Cadence : observations horaires, prévisions 3–4 fois par jour. Rafraîchissement
toutes les 10 min par défaut (réglable 5/10/15/30), un seul appel HTTPS par cycle.

Anomalie vue dans les données : `windChill` = −2 avec 16 °C. Règle d'affichage :
refroidissement éolien montré seulement si T ≤ 5 °C, humidex seulement si ≥ 25.

## 4. Architecture logicielle

```
aura/
├── platformio.ini            env cyd (dalle normale), cyd-inverted, native (tests)
├── include/lv_conf.h          LV_MEM_SIZE passe de 64 à 128 Ko (voir §8)
├── src/
│   ├── main.cpp               setup/loop : matériel, Wi-Fi, minuteries, orchestration
│   ├── app_config.{h,cpp}     struct AppConfig + chargement/sauvegarde NVS (Preferences)
│   ├── weather_data.h         struct WeatherData (POD : char[], float, int ; aucune dépendance)
│   ├── weather_source.h       interface WeatherSource { bool fetch(WeatherData&, Lang); }
│   ├── ec/
│   │   ├── ec_client.{h,cpp}  HTTPS + deserializeJson en flux avec filtre → appelle ec_parser
│   │   ├── ec_parser.{h,cpp}  JsonDocument filtré → WeatherData (pur, testable en natif)
│   │   ├── ec_icons.{h,cpp}   code ECCC (0–48) → image/icône Aura (pur, testable)
│   │   └── ec_search.{h,cpp}  recherche de ville → liste {id, nom, région}
│   ├── format.{h,cpp}         heures 12/24 h, dates, unités, direction du vent (pur, testable)
│   ├── night_mode.{h,cpp}     logique existante, heures et luminosité de nuit paramétrées
│   ├── i18n/translations.h    existant, étendu (nouvelles étiquettes)
│   ├── ui/
│   │   ├── ui.{h,cpp}         tileview, barre du haut, indicateur de page, refresh(WeatherData)
│   │   ├── ui_home.cpp        page Accueil
│   │   ├── ui_hourly.cpp      page 24 h
│   │   ├── ui_daily.cpp       page 7 jours
│   │   ├── ui_details.cpp     page Conditions
│   │   ├── ui_alerts.cpp      bannière + page Alertes
│   │   ├── ui_settings.cpp    fenêtre Réglages
│   │   └── ui_location.cpp    dialogue Ville
│   └── assets/                icônes/images/polices .c existantes + ~8 petites icônes d'indicateurs
├── test/
│   ├── fixtures/              JSON ECCC réels (Montréal ; un site en alerte ; un cas hivernal)
│   ├── test_ec_parser/
│   ├── test_ec_icons/
│   └── test_format/
└── docs/
```

Flux : `loop()` → toutes les N min `source.fetch(data, lang)` → si OK,
`ui_refresh(data)` ; sinon, on garde les dernières données et l'en-tête montre
« màj HH:MM » en orange (données périmées) puis rouge (> 1 h). Aucune donnée n'est
jamais effacée par un échec réseau.

`WeatherData` (ordre de grandeur : 6 Ko statiques) :
- `meta` : siteId, siteName, region, lastUpdatedUtc, fetchedAtMs, ok, error[64]
- `current` : temp, condition[40], icon, humidity, windKmh, gustKmh, windDir[4],
  bearing, pressureKpa, tendency (enum), dewpoint, windChill, humidex (NaN si absent),
  station[40], obsTimeUtc
- `today` : high, low, uvIndex, uvCategory[16], pop, normalHigh, normalLow
- `daily[7]` : label[12], high, low, icon, pop, precipAmount[16], windMaxKmh, text[96]
- `hourly[24]` : timeUtc, temp, icon, pop, windKmh, gustKmh, windDir[4], feelsLike
- `sun` : sunriseUtc, sunsetUtc
- `alerts[3]` + `alertCount` : type[24], description[160], colour (enum), priority, expiryUtc
- `aqhi` : value, category[16], valid (bool)

Appariement des 12 périodes ECCC en 7 jours : une période dont le nom anglais
contient « night » est une nuit. Chaque période de jour ouvre une ligne
(max, icône, POP, quantité) ; la nuit qui suit fournit le min. Si la liste
commence par une nuit (émission du soir), la ligne « aujourd'hui » n'a qu'un min
et prend l'icône de la nuit ; son max affiche « — ».

## 5. Interface

> Arbitrage de J-F : les indicateurs et pages ci-dessous sont retenus **sous réserve
> des budgets du §8** (flash, RAM, lisibilité). Si un élément ne tient pas, on le
> retire plutôt que de dégrader le reste ; l'ordre de sacrifice est : unité de vent,
> défilement automatique, page Conditions (fusionnée dans l'Accueil), cote air santé.

Navigation : **balayage horizontal** entre les pages (tileview), indicateur de
page (points) en bas. **Toucher la barre du haut** ouvre les Réglages (le geste
« toucher n'importe où » d'origine est conservé sur l'Accueil, hors des boîtes).
Le mode nuit intercepte le premier toucher pour réveiller l'écran, comme aujourd'hui.

Barre du haut, commune : heure (gauche), date courte « ven. 28 août » (centre),
témoin de mise à jour (droite : point vert/orange/rouge). Si une alerte est
active, une **bannière colorée** (couleur ECCC : jaune/orange/rouge) sous la barre,
avec le type d'alerte ; toucher → page Alertes.

### Page 1 — Accueil (défaut)
- Image météo (comme aujourd'hui), température actuelle (police 42), condition
  en texte (14), « Ressenti » = humidex ou refroidissement éolien (seulement
  s'ils s'appliquent, cf. §3), max/min du jour.
- Rangée de **4 tuiles** : vent (vitesse + direction, rafales dessous) ·
  humidité · UV (indice + catégorie) · lever/coucher.
- Boîte du bas : **6 lignes** (jours) ou **6 lignes** (heures), bascule au
  toucher, comme aujourd'hui. Les listes complètes sont sur leurs pages.

### Page 2 — 24 heures
Liste défilante de 24 lignes : heure · icône · température · POP % · vent
(vitesse + direction). Les lignes de nuit ont un fond légèrement plus sombre.

### Page 3 — 7 jours
7 lignes : jour · icône · max / min · POP · quantité (mm ou cm) quand ECCC en
donne une. Toucher une ligne → le texte de prévision ECCC de la période dans une
boîte de message (défilable, bouton Fermer).

### Page 4 — Conditions
Station et heure d'observation · pression + tendance (flèche) · point de rosée ·
humidité · vent complet (vitesse, rafales, direction, degrés) · normales
saisonnières (max/min) · UV du jour · lever/coucher · cote air santé (si
disponible) · dernière mise à jour ECCC.

### Page 5 — Alertes (n'existe que s'il y en a)
Une carte par alerte : type, niveau de couleur, description (défilable),
expiration.

### Réglages (fenêtre, comme aujourd'hui, désormais défilable)
Existants, conservés : luminosité · mode nuit (interrupteur) · °F · 24 h · langue ·
ville · réinitialiser le Wi-Fi.
Nouveaux : **heures du mode nuit** (début, fin) · **luminosité de nuit** ·
page par défaut · défilement automatique des pages (arrêt / 10 / 20 / 30 / 60 s) ·
intervalle de rafraîchissement · **fuseau horaire** · unité de vent (km/h, mph) ·
rotation 180° · cote air santé (oui/non).

Dialogue Ville : champ + clavier (existants) → recherche ECCC → liste
« Nom — région » → sauvegarde de l'`id`.

## 6. Gestion des erreurs

| Situation | Comportement |
|---|---|
| Wi-Fi perdu | Reconnexion (logique existante) ; données conservées ; témoin orange puis rouge. |
| HTTPS échoue / HTTP ≠ 200 / JSON invalide | Journal série avec cause ; données conservées ; nouvel essai au prochain cycle (pas de rafale d'essais). |
| Champ absent (saisonnier, site sans station) | Valeur « absente » (NaN / chaîne vide) → l'interface affiche « — » et masque la tuile concernée si tout son contenu est absent. |
| Site ECCC introuvable (`id` retiré) | Message sur l'Accueil « Ville à reconfigurer » et ouverture du dialogue Ville. |
| Mémoire LVGL épuisée | Journal `lv_mem_monitor` à chaque rafraîchissement ; seuil d'alerte à 85 %. |

## 7. Tests et vérification

- **Tests natifs** (`pio test -e native`, Unity, sans matériel) sur les modules
  purs : `ec_parser` (fixtures réelles : Montréal été ; un site en alerte ; un
  cas hivernal avec neige et refroidissement éolien ; une émission du soir qui
  commence par une nuit), `ec_icons` (chaque code ECCC a une cible ; jour/nuit),
  `format` (12/24 h, minuit/midi, directions FR/EN, °F, mm/cm).
- **Vérification matérielle** à chaque incrément : flash, journal série
  (démarrage, `ESP.getFreeHeap()`, `lv_mem_monitor`, un cycle de données), puis
  **photo de J-F** pour chaque page touchée.
- Jalon 0 (déjà fait) : firmware d'origine recompilé, flashé, vérifié.

## 8. Budgets et contraintes

- **Flash** : 2,20 Mo / 3 Mo aujourd'hui. Prévu : + ~100 Ko de code, + ~20 Ko
  d'icônes d'indicateurs. Les polices ne changent que si un nouveau caractère
  hors du jeu actuel (`°¿ÉÊÍÓÜßáäçèéíñóöúûü‐→`) apparaît ; les directions de vent
  restent en texte (« NO », « SO ») pour l'éviter.
- **RAM** : 320 Ko, sans PSRAM. Statique 65 Ko aujourd'hui. Transitoires : TLS
  ~45 Ko + document JSON filtré ≤ 16 Ko pendant un cycle de données. Pool LVGL
  porté à **128 Ko** pour ~300 objets répartis sur 5 pages. Les pages sont créées
  une fois au démarrage ; la page Alertes est créée/détruite à la demande.
- **Écran** : 240 × 320 ; police minimale 12 px ; cibles tactiles ≥ 40 px.
- **Dalle** : celle de J-F est la variante **normale** (vérifié par lecture de la
  flash) ; un env `cyd-inverted` (`TFT_INVERSION_ON`) existe pour l'autre.

## 9. Ordre des incréments (pour le plan d'implémentation)

1. Restructuration sans changement de comportement : `.ino` → modules `.cpp`,
   env `native`, squelette de tests. Flash : identique à l'œil.
2. Couche données ECCC : modèle, parseur + tests, client HTTPS, recherche de
   ville, fuseau horaire ; l'interface actuelle est alimentée par ECCC. Open-Meteo
   retiré. Flash : même écran, données ECCC.
3. Mode nuit paramétrable (heures, luminosité de nuit) — tôt, parce que J-F y tient.
4. Accueil v2 : barre du haut, tuiles d'indicateurs, bannière d'alerte.
5. Tileview + pages 24 h, 7 jours, Conditions.
6. Page Alertes.
7. Réglages : page par défaut, défilement auto, intervalle, unité de vent, rotation.
8. Cote air santé (option).
9. README en français (compilation, flashage, usbipd), `.bin` de livraison.

Chaque incrément = branche courte, PR sur le fork, revue, merge par J-F.
