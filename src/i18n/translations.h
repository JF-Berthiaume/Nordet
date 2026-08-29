#ifndef TRANSLATIONS_H
#define TRANSLATIONS_H

// Language support
enum Language { LANG_EN = 0, LANG_ES = 1, LANG_DE = 2, LANG_FR = 3, LANG_TR = 4, LANG_SV = 5, LANG_IT = 6 };

struct LocalizedStrings {
  const char* temp_placeholder;
  const char* feels_like_temp;
  const char* seven_day_forecast;
  const char* hourly_forecast;
  const char* today;
  const char* now;
  const char* am;
  const char* pm;
  const char* noon;
  const char* invalid_hour;
  const char* brightness;
  const char* location;
  const char* use_fahrenheit;
  const char* use_24hr;
  const char* save;
  const char* cancel;
  const char* close;
  const char* location_btn;
  const char* reset_wifi;
  const char* reset;
  const char* change_location;
  const char* aura_settings;
  const char* city;
  const char* search_results;
  const char* city_placeholder;
  const char* wifi_config;
  const char* reset_confirmation;
  const char* language_label;
  const char* weekdays[7];
  const char* use_night_mode;
  const char* night_start;
  const char* night_end;
  const char* night_brightness;
  const char* timezone;
  const char* months[12];      // abrégés, pour la date de la barre du haut
  const char* page_hourly;     // titre page 24 h
  const char* page_daily;      // titre page 7 jours
  const char* page_details;    // titre page conditions
  const char* page_alerts;     // titre page alertes
  const char* no_alerts;
  const char* wind;
  const char* gusts;           // "raf." (rafales), court
  const char* humidity;
  const char* uv;
  const char* sun;
  const char* station;
  const char* observed;
  const char* condition;
  const char* pressure;
  const char* dewpoint;
  const char* normals;
  const char* updated;
  const char* rising;
  const char* falling;
  const char* steady;
  const char* until;
  const char* site;
  const char* page_home;       // nom de la page d'accueil (réglage page par défaut)
  const char* set_default_page;
  const char* set_auto_cycle;
  const char* set_refresh;
  const char* set_wind_mph;
  const char* set_rotate;
  const char* aqhi;            // cote air santé
  const char* risk_low;
  const char* risk_moderate;
  const char* risk_high;
  const char* risk_very_high;
  const char* off;
  const char* compass[4];      // N, E, S, O du compas des vents
  const char* hud[5];          // codes courts de la colonne d'indicateurs : ressenti, humidité, UV, baromètre, soleil
};

#define DEFAULT_CAPTIVE_SSID "Nordet"

static const LocalizedStrings strings_en = {
  "--°C", "Feels Like", "SEVEN DAY FORECAST", "HOURLY FORECAST",
  "Today", "Now", "am", "pm", "Noon", "Invalid hour",
  "Brightness:", "Location:", "Use °F:", "24hr:",
  "Save", "Cancel", "Close", "Location", "Reset Wi-Fi",
  "Reset", "Change Location", "Nordet Settings",
  "City:", "Search Results", "e.g. London",
  "Wi-Fi Configuration:\n\n"
  "Please connect your\n"
  "phone or laptop to the\n"
  "temporary Wi-Fi access\n point "
  DEFAULT_CAPTIVE_SSID
  "\n"
  "to configure.\n\n"
  "If you don't see a \n"
  "configuration screen \n"
  "after connecting,\n"
  "visit http://192.168.4.1\n"
  "in your web browser.",
  "Are you sure you want to reset "
  "Wi-Fi credentials?\n\n"
  "You'll need to reconnect to the Wifi SSID " DEFAULT_CAPTIVE_SSID
  " with your phone or browser to "
  "reconfigure Wi-Fi credentials.",
  "Language:",
  {"Sun", "Mon", "Tues", "Wed", "Thurs", "Fri", "Sat"},
  "Dim screen at night",
  "Night start:", "Night end:", "Night brightness:", "Time zone:",
  {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"},
  "24 HOURS", "7 DAYS", "CONDITIONS", "ALERTS", "No alerts",
  "Wind", "gusts", "Humidity", "UV", "Sun",
  "Station", "Observed", "Condition", "Pressure", "Dew point", "Normals", "Updated",
  "rising", "falling", "steady", "until", "Site",
  "Home", "Default page:", "Auto cycle:", "Refresh:", "Wind in mph:", "Rotate 180°:", "AQHI", "low", "moderate", "high", "very high", "Off",
  {"N", "E", "S", "W"},
  {"FEEL", "HUM", "UV", "BAR", "SUN"}
};

static const LocalizedStrings strings_es = {
  "--°C", "Sensación", "PRONÓSTICO 7 DÍAS", "PRONÓSTICO POR HORAS",
  "Hoy", "Ahora", "am", "pm", "Mediodía", "Hora inválida",
  "Brillo:", "Ubicación:", "Usar °F:", "24h:",
  "Guardar", "Cancelar", "Cerrar", "Ubicación", "Wi-Fi",
  "Restablecer", "Cambiar Ubicación", "Configuración Nordet",
  "Ciudad:", "Resultados de Búsqueda", "ej. Madrid",
  "Configuración Wi-Fi:\n\n"
  "Conecte su teléfono\n"
  "o portátil al punto de\n"
  "acceso Wi-Fi temporal\n"
  DEFAULT_CAPTIVE_SSID
  "\n"
  "para configurar.\n\n"
  "Si no ve una pantalla\n"
  "de configuración después\n"
  "de conectarse, visite\n"
  "http://192.168.4.1\n"
  "en su navegador.",
  "¿Está seguro de que desea\n"
  "restablecer las credenciales\n"
  "Wi-Fi?\n\n"
  "Deberá reconectarse al SSID " DEFAULT_CAPTIVE_SSID
  " con su teléfono o navegador\n"
  "para reconfigurar las\n"
  "credenciales Wi-Fi.",
  "Idioma:",
  {"Dom", "Lun", "Mar", "Mié", "Jue", "Vie", "Sáb"},
  "Pantalla noche",
  "Inicio noche:", "Fin noche:", "Brillo noche:", "Zona horaria:",
  {"ene", "feb", "mar", "abr", "may", "jun", "jul", "ago", "sep", "oct", "nov", "dic"},
  "24 HORAS", "7 DÍAS", "CONDICIONES", "ALERTAS", "Sin alertas",
  "Viento", "rachas", "Humedad", "UV", "Sol",
  "Estación", "Observado", "Condición", "Presión", "Rocío", "Normales", "Actualizado",
  "subiendo", "bajando", "estable", "hasta", "Sitio",
  "Inicio", "Página inicial:", "Ciclo auto:", "Actualizar:", "Viento en mph:", "Girar 180°:", "Calidad aire", "bajo", "moderado", "alto", "muy alto", "No",
  {"N", "E", "S", "O"},
  {"SENS", "HUM", "UV", "BAR", "SOL"}
};

static const LocalizedStrings strings_de = {
  "--°C", "Gefühlt", "7-TAGE VORHERSAGE", "STÜNDLICHE VORHERSAGE",
  "Heute", "Jetzt", "", "", "Mittag", "Ungültige Stunde",
  "Helligkeit:", "Standort:", "°F:", "24h:",
  "Speichern", "Abbrechen", "Schließen", "Standort", "Wi-Fi",
  "Zurücksetzen", "Standort ändern", "Nordet Einstellungen",
  "Stadt:", "Suchergebnisse", "z.B. Berlin",
  "Wi-Fi Konfiguration:\n\n"
  "Verbinden Sie Ihr Telefon\n"
  "oder Laptop mit dem\n"
  "temporären Wi-Fi\n"
  "Zugangspunkt "
  DEFAULT_CAPTIVE_SSID
  "\n"
  "zum Konfigurieren.\n\n"
  "Wenn Sie keinen\n"
  "Konfigurationsbildschirm\n"
  "sehen, besuchen Sie\n"
  "http://192.168.4.1\n"
  "in Ihrem Browser.",
  "Sind Sie sicher, dass Sie\n"
  "die Wi-Fi Zugangsdaten\n"
  "zurücksetzen möchten?\n\n"
  "Sie müssen sich erneut mit\n"
  "der SSID " DEFAULT_CAPTIVE_SSID
  " verbinden, um die\n"
  "Wi-Fi Zugangsdaten\n"
  "neu zu konfigurieren.",
  "Sprache:",
  {"So", "Mo", "Di", "Mi", "Do", "Fr", "Sa"},
  "Nacht-Dimmen",
  "Nacht ab:", "Nacht bis:", "Nacht Helligkeit:", "Zeitzone:",
  {"Jan", "Feb", "Mär", "Apr", "Mai", "Jun", "Jul", "Aug", "Sep", "Okt", "Nov", "Dez"},
  "24 STUNDEN", "7 TAGE", "AKTUELL", "WARNUNGEN", "Keine Warnungen",
  "Wind", "Böen", "Feuchte", "UV", "Sonne",
  "Station", "Beobachtet", "Zustand", "Luftdruck", "Taupunkt", "Normal", "Aktualisiert",
  "steigend", "fallend", "stabil", "bis", "Ort",
  "Start", "Startseite:", "Auto-Wechsel:", "Aktualisieren:", "Wind in mph:", "180° drehen:", "Luftqualität", "niedrig", "mäßig", "hoch", "sehr hoch", "Aus",
  {"N", "O", "S", "W"},
  {"GEF", "FEU", "UV", "BAR", "SON"}
};

static const LocalizedStrings strings_fr = {
  "--°C", "Ressenti", "PRÉVISIONS 7 JOURS", "PRÉVISIONS HORAIRES",
  "Aujourd'hui", "Maintenant", "h", "h", "Midi", "Heure invalide",
  "Luminosité:", "Lieu:", "Utiliser °F:", "24h:",
  "Sauvegarder", "Annuler", "Fermer", "Lieu", "Wi-Fi",
  "Réinitialiser", "Changer de lieu", "Paramètres Nordet",
  "Ville:", "Résultats de recherche", "ex. Paris",
  "Configuration Wi-Fi:\n\n"
  "Connectez votre téléphone\n"
  "ou ordinateur portable au\n"
  "point d'accès Wi-Fi\n"
  "temporaire "
  DEFAULT_CAPTIVE_SSID
  "\n"
  "pour configurer.\n\n"
  "Si vous ne voyez pas\n"
  "d'écran de configuration\n"
  "après connexion, visitez\n"
  "http://192.168.4.1\n"
  "dans votre navigateur.",
  "Êtes-vous sûr de vouloir\n"
  "réinitialiser les\n"
  "identifiants Wi-Fi?\n\n"
  "Vous devrez vous reconnecter\n"
  "au SSID " DEFAULT_CAPTIVE_SSID
  " avec votre téléphone ou\n"
  "navigateur pour reconfigurer\n"
  "les identifiants Wi-Fi.",
  "Langue:",
  {"Dim", "Lun", "Mar", "Mer", "Jeu", "Ven", "Sam"},
  "Nuit écran",
  "Nuit dès:", "Nuit jusqu'à:", "Luminosité nuit:", "Fuseau horaire:",
  {"janv.", "févr.", "mars", "avr.", "mai", "juin", "juil.", "août", "sept.", "oct.", "nov.", "déc."},
  "24 HEURES", "7 JOURS", "CONDITIONS", "ALERTES", "Aucune alerte",
  "Vent", "raf.", "Humidité", "UV", "Soleil",
  "Station", "Observé", "Condition", "Pression", "Point de rosée", "Normales", "Mise à jour",
  "hausse", "baisse", "stable", "jusqu'à", "Site",
  "Accueil", "Page par défaut:", "Défilement auto:", "Rafraîchir:", "Vent en mph:", "Rotation 180°:", "Cote air santé", "faible", "modéré", "élevé", "très élevé", "Non",
  {"N", "E", "S", "O"},
  {"RES", "HUM", "UV", "BAR", "SOL"}
};

static const LocalizedStrings strings_tr = {
  "--°C", "Hissedilen", "YEDI GÜNLÜK TAHMIN", "SAATLIK TAHMIN",
  "Bugün", "Simdi", "öö", "ös", "Öğle", "Geçersiz saat",
  "Parlaklik:", "Konum:", "°F Kullan:", "24 Saat:",
  "Kaydet", "İptal", "Kapat", "Konum", "Wi-Fi Sifirla",
  "Sifirla", "Konumu Değiştir", "Nordet Ayarlari",
  "Şehir:", "Arama Sonuçları", "örn. Londra",
  "Wi-Fi Yapilandirmasi:\n\n"
  "Lütfen telefonunuzu veya\n"
  "bilgisayarinizi geçici Wi-Fi\n"
  "erişim noktasina bağlayin "
  DEFAULT_CAPTIVE_SSID
  "\n"
  "yapilandirmak için.\n\n"
  "Bağlandiktan sonra bir\n"
  "yapilandirma ekrani görmezseniz,\n"
  "web tarayicinizda\n"
  "http://192.168.4.1 adresine gidin.",
  "Wi-Fi kimlik bilgilerini sifirlamak\n"
  "istediğinizden emin misiniz?\n\n"
  "Wi-Fi kimlik bilgilerini yeniden\n"
  "yapilandirmak için telefonunuz veya\n"
  "tarayiciniz ile " DEFAULT_CAPTIVE_SSID
  " SSID'sine tekrar bağlanmaniz\n"
  "gerekecek.",
  "Dil:",
  {"Paz", "Pzt", "Sal", "Çar", "Per", "Cum", "Cmt"},
  "Gece kısık",
  "Gece basi:", "Gece sonu:", "Gece parlaklik:", "Saat dilimi:",
  {"Oca", "Sub", "Mar", "Nis", "May", "Haz", "Tem", "Agu", "Eyl", "Eki", "Kas", "Ara"},
  "24 SAAT", "7 GUN", "DURUM", "UYARILAR", "Uyari yok",
  "Ruzgar", "hamle", "Nem", "UV", "Gunes",
  "Istasyon", "Gozlem", "Durum", "Basinc", "Cig noktasi", "Normal", "Guncelleme",
  "yukseliyor", "dusuyor", "sabit", "kadar", "Yer",
  "Ana", "Varsayilan sayfa:", "Otomatik gecis:", "Yenile:", "Ruzgar mph:", "180° dondur:", "Hava kalitesi", "dusuk", "orta", "yuksek", "cok yuksek", "Kapali",
  {"K", "D", "G", "B"},
  {"HIS", "NEM", "UV", "BAR", "GUN"}
};

static const LocalizedStrings strings_sv = {
  "--°C", "Känns som", "7-DAGARS PROGNOS", "TIMPROGNOS",
  "Idag", "Nu", "", "", "Middag", "Ogiltig timme",
  "Ljusstyrka:", "Plats:", "Använd °F:", "24h:",
  "Spara", "Avbryt", "Stäng", "Plats", "Aterställ Wi-Fi",
  "Aterställ", "Andra plats", "Nordet-inställningar",
  "Stad:", "Sökresultat", "t.ex. Stockholm",
  "Wi-Fi-konfiguration:\n\n"
  "Anslut din telefon\n"
  "eller laptop till den\n"
  "tillfälliga Wi-Fi-\n"
  "atkomstpunkten "
  DEFAULT_CAPTIVE_SSID
  "\n"
  "för att konfigurera.\n\n"
  "Om du inte ser en\n"
  "konfigurationsskärm\n"
  "efter anslutning, besök\n"
  "http://192.168.4.1\n"
  "i din webbläsare.",
  "Ar du säker pa att du vill\n"
  "aterställa Wi-Fi-\n"
  "autentiseringsuppgifter?\n\n"
  "Du maste ateransluta till\n"
  "SSID " DEFAULT_CAPTIVE_SSID
  " med din telefon eller\n"
  "webbläsare för att\n"
  "omkonfigurera Wi-Fi-\n"
  "autentiseringsuppgifter.",
  "Sprak:",
  {"Sön", "Man", "Tis", "Ons", "Tor", "Fre", "Lör"},
  "Nattdämpning",
  "Natt start:", "Natt slut:", "Natt ljus:", "Tidszon:",
  {"jan", "feb", "mar", "apr", "maj", "jun", "jul", "aug", "sep", "okt", "nov", "dec"},
  "24 TIMMAR", "7 DAGAR", "AKTUELLT", "VARNINGAR", "Inga varningar",
  "Vind", "byar", "Fukt", "UV", "Sol",
  "Station", "Observerad", "Väder", "Tryck", "Daggpunkt", "Normalt", "Uppdaterad",
  "stigande", "fallande", "stabilt", "till", "Plats",
  "Hem", "Standardsida:", "Autobyte:", "Uppdatera:", "Vind i mph:", "Rotera 180°:", "Luftkvalitet", "lag", "mattlig", "hog", "mycket hog", "Av",
  {"N", "Ö", "S", "V"},
  {"KANN", "FUKT", "UV", "BAR", "SOL"}
};

static const LocalizedStrings strings_it = {
  "--°C", "Percepita", "PREVISIONI A 7 GIORNI", "PREVISIONI ORARIE",
  "Oggi", "Ora", "am", "pm", "Mezzog.", "Ora non valida",
  "Luminosità:", "Posizione:", "Utilizzo °F:", "24hr:",
  "Salva", "Cancellare", "Close", "Posizione", "Resetta Wi-Fi",
  "Reset", "Cambia posizione", "Impostazioni aura",
  "Città:", "Risultati di ricerca", "e.s. Londra",
  "Configurazione Wi-Fi:\n\n"
  "Per favore collega il tuo\n"
  "smartphone o laptop\n"
  "al Wi-Fi temporaneo\n "
  DEFAULT_CAPTIVE_SSID
  "\n"
  "per configurare la rete.\n\n"
  "Se non vedi la \n"
  "Schermata di configurazione \n"
  "dopo il collegamento,\n"
  "visita http://192.168.4.1\n"
  "sul tuo web browser.",
  "Sei sicuro di voler ripristinare "
  "le credenzili Wi-Fi ?\n\n"
  "Dovrai riconnetterti al WiFi con SSID " DEFAULT_CAPTIVE_SSID
  "con il tuo telefono o browser a "
  "riconfigurare le credenziali Wi-Fi.",
  "Lingua:",
  {"Dom", "Lun", "Mar", "Mer", "Gio", "Ven", "Sab"},
  "Schermo notte",
  "Inizio notte:", "Fine notte:", "Luminosità notte:", "Fuso orario:",
  {"gen", "feb", "mar", "apr", "mag", "giu", "lug", "ago", "set", "ott", "nov", "dic"},
  "24 ORE", "7 GIORNI", "CONDIZIONI", "ALLERTE", "Nessuna allerta",
  "Vento", "raffiche", "Umidità", "UV", "Sole",
  "Stazione", "Osservato", "Condizione", "Pressione", "Rugiada", "Normali", "Aggiornato",
  "in aumento", "in calo", "stabile", "fino a", "Sito",
  "Home", "Pagina iniziale:", "Ciclo auto:", "Aggiorna:", "Vento in mph:", "Ruota 180°:", "Qualità aria", "basso", "moderato", "alto", "molto alto", "No",
  {"N", "E", "S", "O"},
  {"PERC", "UMI", "UV", "BAR", "SOLE"}
};

static const LocalizedStrings* get_strings(Language current_language) {
  switch (current_language) {
    case LANG_ES: return &strings_es;
    case LANG_DE: return &strings_de;
    case LANG_FR: return &strings_fr;
    case LANG_TR: return &strings_tr;
    case LANG_SV: return &strings_sv;
    case LANG_IT: return &strings_it;
    default: return &strings_en;
  }
}

#endif // TRANSLATIONS_H