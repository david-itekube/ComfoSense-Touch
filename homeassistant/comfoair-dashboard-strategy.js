/**
 * ComfoSense-Touch — Multilingual Home Assistant Dashboard Strategy
 * Automatically detects the user's Home Assistant UI language (hass.locale.language)
 * and renders the ComfoAir Q 2-column sections dashboard in:
 *   fr, en, nl, de, es, it (fallback: en)
 *
 * Installation:
 *   1. Copy this file to /config/www/comfoair-dashboard-strategy.js
 *   2. In HA: Settings -> Dashboards -> Resources -> Add Resource:
 *        URL: /local/comfoair-dashboard-strategy.js
 *        Type: JavaScript Module
 *   3. Create a dashboard -> Edit in YAML -> paste:
 *        strategy:
 *          type: custom:comfoair-dashboard
 *        views: []
 */

const COMFOAIR_I18N = {
  fr: {
    view_title: "VMC ComfoAir Q",
    sec_air: "Flux d'air (T° & HR)",
    sec_energy: "Énergie & Débits",
    sec_vent: "Ventilation & Modes",
    sec_status: "État & Alertes",
    outdoor_temp: "Air extérieur",
    outdoor_hum: "HR extérieur",
    supply_temp: "Air soufflé",
    supply_hum: "HR soufflé",
    extract_temp: "Air extrait",
    extract_hum: "HR extrait",
    exhaust_temp: "Air rejeté",
    exhaust_hum: "HR rejeté",
    efficiency: "Rendement",
    power: "Puissance",
    avoided_heat: "Chauffage évité",
    supply_flow: "Débit soufflage",
    exhaust_flow: "Débit extraction",
    pause_dur: "Durée pause",
    pause_btn: "Pause / Reprendre",
    resume_in: "Reprise dans",
    boost_10: "Boost 10m",
    boost_30: "Boost 30m",
    boost_end: "Stop Boost",
    ventilation: "Ventilation",
    fan_speed: "Vitesse manuelle",
    mode: "Mode",
    bypass_mode: "Mode Bypass",
    temp_profile: "Profil température",
    target_temp: "Consigne",
    bypass_open: "Bypass ouvert",
    filter_days: "Filtre restant",
    can_bus: "Bus CAN",
    filter_alarm: "Alarme filtre",
    sys_warning: "Avertissement système",
    wifi_signal: "Signal Wi-Fi",
    sec_vac: "Vacances / Absences",
    we_absent: "Absent le prochain week-end",
    we_return: "Heure retour dimanche",
    vac_enable: "Activer plage vacances",
    vac_start: "Début vacances",
    vac_end: "Fin vacances",
    sec_charts: "Suivi des flux (24h / 1 semaine / 1 mois)",
    chart_24h: "Flux 24h",
    chart_7d: "Flux 1 semaine",
    chart_30d: "Flux 1 mois"
  },
  en: {
    view_title: "ComfoAir Q MVHR",
    sec_air: "Airflows (T° & RH)",
    sec_energy: "Energy & Flows",
    sec_vent: "Ventilation & Modes",
    sec_status: "Status & Alerts",
    outdoor_temp: "Outdoor air",
    outdoor_hum: "Outdoor RH",
    supply_temp: "Supply air",
    supply_hum: "Supply RH",
    extract_temp: "Extract air",
    extract_hum: "Extract RH",
    exhaust_temp: "Exhaust air",
    exhaust_hum: "Exhaust RH",
    efficiency: "Efficiency",
    power: "Power",
    avoided_heat: "Avoided heating",
    supply_flow: "Supply flow",
    exhaust_flow: "Exhaust flow",
    pause_dur: "Pause duration",
    pause_btn: "Pause / Resume",
    resume_in: "Resumes in",
    boost_10: "Boost 10m",
    boost_30: "Boost 30m",
    boost_end: "Stop Boost",
    ventilation: "Ventilation",
    fan_speed: "Manual speed",
    mode: "Mode",
    bypass_mode: "Bypass mode",
    temp_profile: "Temp profile",
    target_temp: "Target temp",
    bypass_open: "Bypass open",
    filter_days: "Filter remaining",
    can_bus: "CAN bus",
    filter_alarm: "Filter alarm",
    sys_warning: "System warning",
    wifi_signal: "Wi-Fi signal",
    sec_vac: "Holidays / Away",
    we_absent: "Away next weekend",
    we_return: "Sunday return time",
    vac_enable: "Enable holiday schedule",
    vac_start: "Holiday start",
    vac_end: "Holiday end",
    sec_charts: "Airflow History (24h / 1 week / 1 month)",
    chart_24h: "24h Airflows",
    chart_7d: "1-Week Airflows",
    chart_30d: "1-Month Airflows"
  },
  nl: {
    view_title: "ComfoAir Q WTW",
    sec_air: "Luchtstromen (T° & RV)",
    sec_energy: "Energie & Debiet",
    sec_vent: "Ventilatie & Modi",
    sec_status: "Status & Meldingen",
    outdoor_temp: "Buitenlucht",
    outdoor_hum: "Buiten RV",
    supply_temp: "Toevoerlucht",
    supply_hum: "Toevoer RV",
    extract_temp: "Afvoerlucht",
    extract_hum: "Afvoer RV",
    exhaust_temp: "Uitblaaslucht",
    exhaust_hum: "Uitblaas RV",
    efficiency: "Rendement",
    power: "Vermogen",
    avoided_heat: "Bespaarde warmte",
    supply_flow: "Toevoerdebiet",
    exhaust_flow: "Afvoerdebiet",
    pause_dur: "Pauzeduur",
    pause_btn: "Pauze / Hervatten",
    resume_in: "Hervat over",
    boost_10: "Boost 10m",
    boost_30: "Boost 30m",
    boost_end: "Stop Boost",
    ventilation: "Ventilatie",
    fan_speed: "Handmatige stand",
    mode: "Modus",
    bypass_mode: "Bypass modus",
    temp_profile: "Temp. profiel",
    target_temp: "Doeltemp.",
    bypass_open: "Bypass open",
    filter_days: "Filter resterend",
    can_bus: "CAN-bus",
    filter_alarm: "Filteralarm",
    sys_warning: "Systeemwaarschuwing",
    wifi_signal: "Wi-Fi signaal",
    sec_vac: "Vakantie / Afwezig",
    we_absent: "Komend weekend afwezig",
    we_return: "Terugkomsttijd zondag",
    vac_enable: "Vakantieperiode activeren",
    vac_start: "Start vakantie",
    vac_end: "Einde vakantie",
    sec_charts: "Luchtstromen (24u / 1 week / 1 maand)",
    chart_24h: "24u Luchtstromen",
    chart_7d: "1 week Luchtstromen",
    chart_30d: "1 maand Luchtstromen"
  },
  de: {
    view_title: "ComfoAir Q KWL",
    sec_air: "Luftströme (T° & rF)",
    sec_energy: "Energie & Volumenstrom",
    sec_vent: "Lüftung & Modi",
    sec_status: "Status & Alarme",
    outdoor_temp: "Außenluft",
    outdoor_hum: "Außen rF",
    supply_temp: "Zuluft",
    supply_hum: "Zuluft rF",
    extract_temp: "Abluft",
    extract_hum: "Abluft rF",
    exhaust_temp: "Fortluft",
    exhaust_hum: "Fortluft rF",
    efficiency: "Wirkungsgrad",
    power: "Leistung",
    avoided_heat: "Eingesp. Wärme",
    supply_flow: "Zuluftstrom",
    exhaust_flow: "Abluftstrom",
    pause_dur: "Pausendauer",
    pause_btn: "Pause / Fortsetzen",
    resume_in: "Fortsetzung in",
    boost_10: "Boost 10m",
    boost_30: "Boost 30m",
    boost_end: "Boost Aus",
    ventilation: "Lüftung",
    fan_speed: "Manuelle Stufe",
    mode: "Modus",
    bypass_mode: "Bypass-Modus",
    temp_profile: "Temp.-Profil",
    target_temp: "Solltemp.",
    bypass_open: "Bypass offen",
    filter_days: "Filter Resttage",
    can_bus: "CAN-Bus",
    filter_alarm: "Filteralarm",
    sys_warning: "Systemwarnung",
    wifi_signal: "WLAN-Signal",
    sec_vac: "Urlaub / Abwesenheit",
    we_absent: "Nächstes Wochenende abwesend",
    we_return: "Rückkehrzeit Sonntag",
    vac_enable: "Urlaubszeitraum aktivieren",
    vac_start: "Urlaubsbeginn",
    vac_end: "Urlaubsende",
    sec_charts: "Luftstrom-Verlauf (24h / 1 Woche / 1 Monat)",
    chart_24h: "24h Luftströme",
    chart_7d: "1 Woche Luftströme",
    chart_30d: "1 Monat Luftströme"
  },
  es: {
    view_title: "VMC ComfoAir Q",
    sec_air: "Flujos de aire (T° & HR)",
    sec_energy: "Energía & Caudales",
    sec_vent: "Ventilación & Modos",
    sec_status: "Estado & Alertas",
    outdoor_temp: "Aire exterior",
    outdoor_hum: "HR exterior",
    supply_temp: "Aire impulsado",
    supply_hum: "HR impulsado",
    extract_temp: "Aire extraído",
    extract_hum: "HR extraído",
    exhaust_temp: "Aire expulsado",
    exhaust_hum: "HR expulsado",
    efficiency: "Rendimiento",
    power: "Potencia",
    avoided_heat: "Calef. evitada",
    supply_flow: "Caudal impulsión",
    exhaust_flow: "Caudal extracción",
    pause_dur: "Duración pausa",
    pause_btn: "Pausa / Reanudar",
    resume_in: "Reanuda en",
    boost_10: "Boost 10m",
    boost_30: "Boost 30m",
    boost_end: "Parar Boost",
    ventilation: "Ventilación",
    fan_speed: "Velocidad manual",
    mode: "Modo",
    bypass_mode: "Modo Bypass",
    temp_profile: "Perfil temp.",
    target_temp: "Consigna",
    bypass_open: "Bypass abierto",
    filter_days: "Filtro restante",
    can_bus: "Bus CAN",
    filter_alarm: "Alarma filtro",
    sys_warning: "Aviso sistema",
    wifi_signal: "Señal Wi-Fi",
    sec_vac: "Vacaciones / Ausencias",
    we_absent: "Ausente el próximo fin de semana",
    we_return: "Hora regreso domingo",
    vac_enable: "Activar periodo vacaciones",
    vac_start: "Inicio vacaciones",
    vac_end: "Fin vacaciones",
    sec_charts: "Historial de flujos (24h / 1 semana / 1 mes)",
    chart_24h: "Flujos 24h",
    chart_7d: "Flujos 1 semana",
    chart_30d: "Flujos 1 mes"
  },
  it: {
    view_title: "VMC ComfoAir Q",
    sec_air: "Flussi d'aria (T° & UR)",
    sec_energy: "Energia & Portate",
    sec_vent: "Ventilazione & Modi",
    sec_status: "Stato & Allarmi",
    outdoor_temp: "Aria esterna",
    outdoor_hum: "UR esterna",
    supply_temp: "Aria immessa",
    supply_hum: "UR immessa",
    extract_temp: "Aria estratta",
    extract_hum: "UR estratta",
    exhaust_temp: "Aria espulsa",
    exhaust_hum: "UR espulsa",
    efficiency: "Rendimento",
    power: "Potenza",
    avoided_heat: "Risc. evitato",
    supply_flow: "Portata mandata",
    exhaust_flow: "Portata ripresa",
    pause_dur: "Durata pausa",
    pause_btn: "Pausa / Riprendi",
    resume_in: "Riprende tra",
    boost_10: "Boost 10m",
    boost_30: "Boost 30m",
    boost_end: "Stop Boost",
    ventilation: "Ventilazione",
    fan_speed: "Velocità manuale",
    mode: "Modalità",
    bypass_mode: "Modalità Bypass",
    temp_profile: "Profilo temp.",
    target_temp: "Target",
    bypass_open: "Bypass aperto",
    filter_days: "Filtro residuo",
    can_bus: "Bus CAN",
    filter_alarm: "Allarme filtro",
    sys_warning: "Avviso sistema",
    wifi_signal: "Segnale Wi-Fi",
    sec_vac: "Vacanze / Assenze",
    we_absent: "Assente il prossimo weekend",
    we_return: "Ora rientro domenica",
    vac_enable: "Attiva periodo vacanze",
    vac_start: "Inizio vacanze",
    vac_end: "Fine vacanze",
    sec_charts: "Storico flussi (24h / 1 settimana / 1 mese)",
    chart_24h: "Flussi 24h",
    chart_7d: "Flussi 1 settimana",
    chart_30d: "Flussi 1 mese"
  }
};

class ComfoAirDashboardStrategy extends HTMLElement {
  static async generate(_config, hass) {
    const rawLang = (hass && (hass.locale?.language || hass.language)) || "en";
    const lang = rawLang.toLowerCase().split("-")[0];
    const t = COMFOAIR_I18N[lang] || COMFOAIR_I18N.en;

    const tile = (entity, name, icon, cols = 6) => ({
      type: "tile",
      entity,
      name,
      icon,
      grid_options: { columns: cols }
    });

    return {
      views: [
        {
          title: t.view_title,
          path: "vmc",
          type: "sections",
          max_columns: 2,
          sections: [
            {
              type: "grid",
              cards: [
                { type: "heading", heading: t.sec_air, icon: "mdi:air-filter" },
                tile("sensor.comfoair_q_mvhr_outdoor_air_temperature", t.outdoor_temp, "mdi:weather-windy"),
                tile("sensor.comfoair_q_mvhr_outdoor_air_humidity", t.outdoor_hum, "mdi:water-percent"),
                tile("sensor.comfoair_q_mvhr_post_heater_temp_after", t.supply_temp, "mdi:home-import-outline"),
                tile("sensor.comfoair_q_mvhr_supply_air_humidity", t.supply_hum, "mdi:water-percent"),
                tile("sensor.comfoair_q_mvhr_extract_air_temperature", t.extract_temp, "mdi:home-export-outline"),
                tile("sensor.comfoair_q_mvhr_extract_air_humidity", t.extract_hum, "mdi:water-percent"),
                tile("sensor.comfoair_q_mvhr_exhaust_air_temperature", t.exhaust_temp, "mdi:weather-fog"),
                tile("sensor.comfoair_q_mvhr_exhaust_air_humidity", t.exhaust_hum, "mdi:water-percent"),
                { type: "heading", heading: t.sec_energy, icon: "mdi:flash" },
                {
                  type: "gauge",
                  entity: "sensor.comfoair_q_mvhr_heat_recovery_efficiency",
                  name: t.efficiency,
                  min: 0,
                  max: 100,
                  severity: { green: 65, yellow: 40, red: 0 },
                  grid_options: { columns: 6, rows: 2 }
                },
                tile("sensor.comfoair_q_mvhr_power_consumption", t.power, "mdi:flash"),
                tile("sensor.comfoair_q_mvhr_avoided_heating_power", t.avoided_heat, "mdi:radiator"),
                tile("sensor.comfoair_q_mvhr_supply_fan_flow", t.supply_flow, "mdi:fan-chevron-up"),
                tile("sensor.comfoair_q_mvhr_exhaust_fan_flow", t.exhaust_flow, "mdi:fan-chevron-down"),
                {
                  type: "tile",
                  entity: "input_number.vmc_duree_pause",
                  name: t.pause_dur,
                  features: [{ type: "numeric-input", style: "buttons" }],
                  grid_options: { columns: 6 }
                },
                {
                  type: "tile",
                  entity: "script.vmc_pause_temporaire",
                  name: t.pause_btn,
                  icon: "mdi:fan-off",
                  tap_action: { action: "perform-action", perform_action: "script.vmc_pause_temporaire" },
                  grid_options: { columns: 6 }
                },
                {
                  type: "tile",
                  entity: "timer.vmc_pause_timer",
                  name: t.resume_in,
                  visibility: [{ condition: "state", entity: "timer.vmc_pause_timer", state: "active" }],
                  grid_options: { columns: "full" }
                },
                {
                  type: "horizontal-stack",
                  grid_options: { columns: "full" },
                  cards: [
                    { type: "button", entity: "button.comfoair_q_mvhr_boost_10_min", name: t.boost_10, icon: "mdi:fan-plus" },
                    { type: "button", entity: "button.comfoair_q_mvhr_boost_30_min", name: t.boost_30, icon: "mdi:fan-plus" },
                    { type: "button", entity: "button.comfoair_q_mvhr_boost_end", name: t.boost_end, icon: "mdi:fan-off" }
                  ]
                }
              ]
            },
            {
              type: "grid",
              cards: [
                { type: "heading", heading: t.sec_vent, icon: "mdi:fan" },
                {
                  type: "tile",
                  entity: "fan.comfoair_q_mvhr_ventilation",
                  name: t.ventilation,
                  features: [{ type: "fan-speed" }, { type: "fan-preset-modes" }],
                  grid_options: { columns: "full" }
                },
                {
                  type: "entities",
                  grid_options: { columns: "full" },
                  entities: [
                    { entity: "select.comfoair_q_mvhr_fan_speed", name: t.fan_speed },
                    { entity: "select.comfoair_q_mvhr_operating_mode", name: t.mode },
                    { entity: "select.comfoair_q_mvhr_bypass_mode", name: t.bypass_mode },
                    { entity: "select.comfoair_q_mvhr_temperature_profile", name: t.temp_profile },
                    { entity: "sensor.comfoair_q_mvhr_target_temperature", name: t.target_temp }
                  ]
                },
                { type: "heading", heading: t.sec_status, icon: "mdi:information-outline" },
                {
                  type: "entities",
                  grid_options: { columns: "full" },
                  entities: [
                    { entity: "sensor.comfoair_q_mvhr_bypass_open", name: t.bypass_open },
                    { entity: "sensor.comfoair_q_mvhr_filter_days_remaining", name: t.filter_days },
                    { entity: "binary_sensor.comfoair_q_mvhr_can_bus", name: t.can_bus },
                    { entity: "binary_sensor.comfoair_q_mvhr_filter_alarm", name: t.filter_alarm },
                    { entity: "binary_sensor.comfoair_q_mvhr_system_warning", name: t.sys_warning },
                    { entity: "sensor.comfoair_q_mvhr_wifi_signal", name: t.wifi_signal }
                  ]
                },
                { type: "heading", heading: t.sec_vac, icon: "mdi:beach" },
                {
                  type: "entities",
                  grid_options: { columns: "full" },
                  entities: [
                    { entity: "input_boolean.vmc_absent_prochain_week_end", name: t.we_absent },
                    { entity: "input_datetime.vmc_heure_retour_week_end", name: t.we_return },
                    { entity: "input_boolean.vmc_plage_vacances_active", name: t.vac_enable },
                    { entity: "input_datetime.vmc_debut_vacances", name: t.vac_start },
                    { entity: "input_datetime.vmc_fin_vacances", name: t.vac_end }
                  ]
                }
              ]
            },
            {
              type: "grid",
              column_span: 2,
              cards: [
                { type: "heading", heading: t.sec_charts, icon: "mdi:chart-line" },
                {
                  type: "history-graph",
                  title: t.chart_24h,
                  hours_to_show: 24,
                  entities: [
                    { entity: "sensor.comfoair_q_mvhr_outdoor_air_temperature", name: t.outdoor_temp, color: "#38bdf8" },
                    { entity: "sensor.comfoair_q_mvhr_post_heater_temp_after", name: t.supply_temp, color: "#22c55e" },
                    { entity: "sensor.comfoair_q_mvhr_extract_air_temperature", name: t.extract_temp, color: "#f59e0b" },
                    { entity: "sensor.comfoair_q_mvhr_exhaust_air_temperature", name: t.exhaust_temp, color: "#ef4444" }
                  ],
                  grid_options: { columns: 8, rows: 4 }
                },
                {
                  type: "statistics-graph",
                  title: t.chart_7d,
                  days_to_show: 7,
                  period: "hour",
                  chart_type: "line",
                  stat_types: ["mean"],
                  entities: [
                    "sensor.comfoair_q_mvhr_outdoor_air_temperature",
                    "sensor.comfoair_q_mvhr_post_heater_temp_after",
                    "sensor.comfoair_q_mvhr_extract_air_temperature",
                    "sensor.comfoair_q_mvhr_exhaust_air_temperature"
                  ],
                  grid_options: { columns: 8, rows: 4 }
                },
                {
                  type: "statistics-graph",
                  title: t.chart_30d,
                  days_to_show: 30,
                  period: "day",
                  chart_type: "line",
                  stat_types: ["mean"],
                  entities: [
                    "sensor.comfoair_q_mvhr_outdoor_air_temperature",
                    "sensor.comfoair_q_mvhr_post_heater_temp_after",
                    "sensor.comfoair_q_mvhr_extract_air_temperature",
                    "sensor.comfoair_q_mvhr_exhaust_air_temperature"
                  ],
                  grid_options: { columns: 8, rows: 4 }
                }
              ]
            }
          ]
        }
      ]
    };
  }
}

customElements.define("ll-strategy-comfoair-dashboard", ComfoAirDashboardStrategy);
