# Nordet

Afficheur météo **tactique** pour le « Cheap Yellow Display » (ESP32-2432S028R,
écran tactile 2,8 po, portrait 240 × 320), alimenté par les données
d'**Environnement et Changement climatique Canada** (API GeoMet, sans clé).

*Nordet* : le vent du nord-est, celui qui annonce les tempêtes sur le
Saint-Laurent. Fork de [Aura](https://github.com/Surrey-Homeware/Aura)
(Surrey-Homeware), dont il conserve la licence GPL-3.0, le boîtier imprimé et
le portail Wi-Fi.

## Ce qu'il affiche

| Page (balayage latéral) | Contenu |
|---|---|
| **Accueil** | Température (stencil), condition, max/min ; **compas des vents** (aiguille, vitesse, provenance, rafales) ; **radar 24 h** (24 secteurs horaires colorés selon la probabilité de précipitations, heure courante, balayage) ; colonne RES / HUM / UV / BAR / SOL ; table jours ⇄ heures (toucher = bascule) |
| **24 heures** | Heure, icône, température, POP, vent ; lignes de nuit assombries |
| **7 jours** | Max/min, POP, quantité de pluie ou de neige ; toucher une ligne = texte ECCC complet |
| **Conditions** | Station, heure d'observation, pression et tendance, point de rosée, humidité, vent, normales, UV, cote air santé, lever/coucher, mise à jour |
| **Alertes** | Veilles et avertissements ECCC (couleur officielle) ; la barre du haut prend la couleur de l'alerte |

Barre du haut : heure, date, témoin de fraîcheur des données. La toucher ouvre
les **Réglages** : luminosité, mode nuit (heures et luminosité de nuit), °F,
24 h, fuseau horaire, langue (7), ville (recherche ECCC), page par défaut,
défilement automatique, intervalle de rafraîchissement, vent en mph, rotation
180°, station de cote air santé, réinitialisation Wi-Fi.

## Compiler et flasher

Projet **PlatformIO** (plus besoin de l'IDE Arduino ni de copier des fichiers de
configuration dans les bibliothèques).

```bash
pip install platformio            # ou pipx
pio run -e cyd                    # compile (dalle standard)
pio run -e cyd -t upload --upload-port /dev/ttyUSB0
pio device monitor -b 115200      # journal série
pio test -e native                # tests sur PC, sans matériel
```

Depuis **WSL 2**, passer la carte à Linux avec
[usbipd-win](https://github.com/dorssel/usbipd-win) : `usbipd bind --busid <id>`
(PowerShell administrateur, une fois), puis `usbipd attach --wsl --busid <id>`
à chaque branchement. Les lectures esptool passent mieux à 115 200 bauds via
USB/IP ; l'écriture accepte 460 800.

Premier démarrage : le portail Wi-Fi `Nordet` demande le réseau ; ensuite le
dialogue Ville cherche votre site ECCC. Un appareil venant d'Aura garde ses
réglages et son lieu est migré automatiquement.

## Structure

```
src/main.cpp        matériel, Wi-Fi, mode nuit, services app_* pour l'interface
src/app_config.*    réglages (NVS)
src/weather_data.h  WeatherData : le seul contrat entre données et affichage
src/format.*        heures, dates, URL, ISO 8601 (pur, testé)
src/ec/             ec_parser (JSON ECCC → WeatherData, testé sur fixtures réelles),
                    ec_client (HTTPS en flux filtré, recherche de ville, cote air santé),
                    ec_icons (codes ECCC → visuels)
src/ui/             ui.cpp (barre, tileview, formatage), une page par fichier,
                    ui_widgets (compas, radar), réglages, dialogue Ville
src/i18n/           traductions (7 langues)
src/assets/         icônes météo, polices Share Tech Mono et Black Ops One
test/               tests natifs Unity + fixtures ECCC
docs/               devis de conception, plan, tables officielles d'icônes ECCC
```

Une seule page lourde est construite à la fois (celle affichée) pour laisser
~60 Ko de tas à TLS + JSON à chaque lecture.

## Source de données

`https://api.weather.gc.ca/collections/citypageweather-realtime` (page-ville
ECCC : observations de station, 12 périodes jour/nuit, 24 h, alertes,
lever/coucher) et `aqhi-forecasts-realtime` (cote air santé). Collection
étiquetée « expérimentale » par ECCC : la couche `src/ec/` est isolée pour
cette raison. HTTPS sans validation de certificat (données publiques).

## Crédits et licence

- Code : GPL-3.0, comme Aura de [Surrey-Homeware](https://github.com/Surrey-Homeware/Aura).
- Icônes météo : [google-weather-icons](https://github.com/mrdarrengriffin/google-weather-icons) (hors GPL, voir le dépôt d'origine).
- Polices : Share Tech Mono et Black Ops One (Google Fonts, licence OFL).
- Bibliothèques : LVGL, TFT_eSPI, WiFiManager, ArduinoJson, XPT2046_Touchscreen.
