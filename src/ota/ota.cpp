#include "ota.h"
#include "../secrets_loader.h"
#include "../config/app_config.h"
#include "../config/validation.h"
#include "../comfoair/comfoair.h"
#if defined(USE_PAUL_NOVUS_RS485) && USE_PAUL_NOVUS_RS485
#include "../comfoair/paul_novus_rs485.h"
extern comfoair::PaulNovusRS485 paulNovusRs485;
#endif
#include "../mqtt/mqtt.h"
#include <WiFi.h>
#include <WiFiClient.h>
#include <WebServer.h>
#ifndef HEADLESS_BRIDGE
#include <ESPmDNS.h>
#endif
#ifndef NO_OTA
#include <Update.h>
#endif
#include <time.h>
#if defined(MATTER_ENABLED) && MATTER_ENABLED
#include <Matter.h>
#include <app/server/Server.h>
#include <platform/PlatformManager.h>
#include <qrcode.h>
#endif

extern comfoair::ComfoAir *comfo;
extern comfoair::MQTT *mqtt;

#ifndef OTA_USER
#define OTA_USER "admin"
#endif
#ifndef OTA_PASS
#define OTA_PASS "comfoair"
#endif

namespace comfoair {
  
// Static members for log buffer
char OTA::logBuffer[LOG_BUFFER_SIZE][LOG_MESSAGE_MAX_LEN];
int OTA::logIndex = 0;
int OTA::logCount = 0;

// Add log message to circular buffer
void OTA::addLog(const char* message) {
  // Get current time
  time_t now;
  struct tm timeinfo;
  time(&now);
  localtime_r(&now, &timeinfo);
  
  // Format: HH:MM:SS - message
  // If time is not synced yet (year < 2020), fall back to milliseconds
  if (timeinfo.tm_year > (2020 - 1900)) {
    snprintf(logBuffer[logIndex], LOG_MESSAGE_MAX_LEN, "%02d:%02d:%02d - %s", 
             timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec, message);
  } else {
    // Fallback to milliseconds if time not synced yet
    snprintf(logBuffer[logIndex], LOG_MESSAGE_MAX_LEN, "%lums: %s", millis(), message);
  }
  
  logIndex = (logIndex + 1) % LOG_BUFFER_SIZE;
  if (logCount < LOG_BUFFER_SIZE) logCount++;
}

/*
 * Server Index Page with Serial Logs
 */

static const char serverIndex[] =
"<!DOCTYPE html><html lang='fr'><head><meta charset='utf-8'>"
"<meta name='viewport' content='width=device-width,initial-scale=1'>"
"<title>ComfoSense-Touch</title><style>"
":root{--bg:#06131f;--card:#0b2236;--border:#153854;--accent:#00aeef;--ok:#22c55e;--warn:#f59e0b;--danger:#ef4444;--txt:#e8f1f8;--muted:#8aa6bd}"
"*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--txt);font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif;line-height:1.45}"
"header{background:linear-gradient(135deg,#09253d,#06131f);border-bottom:1px solid var(--border);padding:18px 24px;display:flex;align-items:center;justify-content:space-between;flex-wrap:wrap;gap:12px}"
".brand{display:flex;align-items:center;gap:12px}.logo{width:38px;height:38px;border-radius:10px;background:var(--accent);display:grid;place-items:center;font-weight:800;color:#031826;font-size:18px}"
".brand h1{margin:0;font-size:20px;font-weight:700}.brand small{color:var(--muted);font-size:12px}"
".badges{display:flex;gap:8px;flex-wrap:wrap}.badge{padding:4px 10px;border-radius:999px;font-size:12px;font-weight:600;border:1px solid var(--border);background:#071928;color:var(--muted)}"
".badge.ok{color:var(--ok);border-color:rgba(34,197,94,.4)}.badge.warn{color:var(--warn);border-color:rgba(245,158,11,.4)}"
"main{max-width:1120px;margin:22px auto;padding:0 18px;display:grid;grid-template-columns:repeat(auto-fit,minmax(330px,1fr));gap:18px}"
".card{background:var(--card);border:1px solid var(--border);border-radius:14px;padding:20px;box-shadow:0 8px 24px rgba(0,0,0,.25)}"
".card.wide{grid-column:1/-1}.card h2{margin:0 0 14px;font-size:15px;text-transform:uppercase;letter-spacing:.06em;color:var(--accent);display:flex;align-items:center;justify-content:space-between}"
".field{margin-bottom:12px}.field label{display:block;font-size:12px;color:var(--muted);margin-bottom:4px}"
".row2{display:grid;grid-template-columns:1fr 1fr;gap:10px}"
"input[type=text],input[type=password],input[type=number]{width:100%;padding:9px 11px;border-radius:8px;border:1px solid var(--border);background:#061726;color:var(--txt);font-size:14px;outline:none}"
"input:focus{border-color:var(--accent)}"
"input[type=file]{width:100%;padding:10px;border:1px dashed var(--border);border-radius:8px;background:#061726;color:var(--muted);margin-bottom:12px}"
".actions{display:flex;flex-wrap:wrap;gap:8px;align-items:center;margin-top:8px}"
"button,input[type=submit]{border:none;border-radius:8px;padding:9px 16px;font-size:13px;font-weight:600;cursor:pointer;transition:opacity .15s,transform .1s}"
"button:hover,input[type=submit]:hover{opacity:.9}button:active{transform:scale(.98)}"
".btn-primary{background:var(--accent);color:#031826}.btn-sec{background:#12324d;color:var(--txt);border:1px solid var(--border)}.btn-danger{background:var(--danger);color:#fff}"
".status{font-size:12px;color:var(--muted);margin-left:4px}"
".matter-wrap{display:flex;flex-direction:column;align-items:center;gap:12px;text-align:center}"
".qr-frame{background:#fff;padding:10px;border-radius:12px;display:inline-flex;box-shadow:0 4px 14px rgba(0,0,0,.35)}"
".code-box{background:#061726;border:1px solid var(--border);border-radius:8px;padding:8px 14px;font-family:monospace;font-size:16px;letter-spacing:.12em;color:var(--accent)}"
".pbar{height:8px;background:#061726;border-radius:999px;overflow:hidden;border:1px solid var(--border);margin-top:10px}"
".pfill{height:100%;width:0;background:linear-gradient(90deg,var(--accent),#22d3ee);transition:width .2s}"
".kgrid{display:grid;grid-template-columns:repeat(auto-fit,minmax(145px,1fr));gap:10px;margin:10px 0}"
".kpi{background:#061726;border:1px solid var(--border);border-radius:10px;padding:10px 12px}"
".kpi small{display:block;font-size:11px;color:var(--muted);margin-bottom:3px}"
".kpi b{font-size:16px;color:var(--txt)}"
".ctl-grp{margin-top:12px}.ctl-lbl{font-size:11px;color:var(--muted);margin-bottom:6px;text-transform:uppercase;letter-spacing:.05em}"
".btn-act{background:var(--accent)!important;color:#031826!important;border-color:var(--accent)!important}"
".vmc-svg{width:100%;max-width:740px;display:block;margin:10px auto 6px;background:#061726;border:1px solid var(--border);border-radius:12px}"
".flow-sup{stroke:#38bdf8;stroke-width:3;fill:none;stroke-dasharray:8 6;animation:svf var(--sd,1.2s) linear infinite}"
".flow-exh{stroke:#fb923c;stroke-width:3;fill:none;stroke-dasharray:8 6;animation:svf var(--ed,1.2s) linear infinite}"
"@keyframes svf{to{stroke-dashoffset:-28}}"
"#logs{background:#030c14;border:1px solid var(--border);color:#7ef2a6;padding:12px;height:300px;overflow-y:auto;border-radius:10px;font-family:ui-monospace,Consolas,monospace;font-size:12px;white-space:pre-wrap}"
"@media(max-width:520px){.row2{grid-template-columns:1fr}header{padding:14px 16px}}"
"</style></head><body>"
"<header><div class='brand'><div class='logo'>CS</div><div><h1>ComfoSense-Touch</h1><small data-i18n='sub'>CAN &middot; MQTT &middot; Matter Bridge</small></div></div>"
"<div class='badges'><select id='lang_sel' style='background:#071928;color:var(--txt);border:1px solid var(--border);border-radius:999px;padding:4px 8px;font-size:12px'><option value='fr'>FR</option><option value='en'>EN</option><option value='nl'>NL</option><option value='de'>DE</option><option value='es'>ES</option><option value='it'>IT</option></select><span class='badge ok' id='hdr_srv' data-i18n='srv_ok'>Serveur OK</span><span class='badge' id='hdr_matter'>Matter: -</span></div></header>"
"<main>"
"<section class='card wide'><h2 data-i18n='st_title'>Statut temps reel</h2>"
"<div class='badges' style='margin-bottom:10px'>"
"<span class='badge' id='st_can'>CAN: -</span>"
"<span class='badge' id='st_mqtt'>MQTT: -</span>"
"<span class='badge' id='st_rssi'>WiFi: -</span>"
"<span class='badge' id='st_up'>Uptime: -</span>"
"<span class='badge' id='st_busoff'>BUS_OFF: 0</span></div>"
"<div id='st_vals' style='font-size:13px;color:var(--muted);line-height:1.6' data-i18n='loading'>Chargement...</div>"
"<div id='st_alerts' style='font-size:13px;margin-top:8px;color:#4ade80' data-i18n='no_alerts'>Aucune alerte VMC</div></section>"
"<section class='card wide'><h2><span data-i18n='dash_title'>Tableau de bord &amp; Pilotage VMC</span><span class='status' id='cmd_st'></span></h2>"
"<svg class='vmc-svg' id='vmc_svg' viewBox='0 0 680 185' xmlns='http://www.w3.org/2000/svg'>"
"<defs>"
"<marker id='ab' markerWidth='6' markerHeight='6' refX='5' refY='3' orient='auto'><path d='M0,0 L6,3 L0,6 Z' fill='#38bdf8'/></marker>"
"<marker id='ao' markerWidth='6' markerHeight='6' refX='5' refY='3' orient='auto'><path d='M0,0 L6,3 L0,6 Z' fill='#fb923c'/></marker>"
"</defs>"
"<rect x='265' y='32' width='150' height='120' rx='12' fill='#0b2236' stroke='#153854' stroke-width='2'/>"
"<path d='M285,55 L395,130 M395,55 L285,130' stroke='#153854' stroke-width='1.5'/>"
"<text x='340' y='74' text-anchor='middle' fill='#00aeef' font-size='18' font-weight='700' id='sv_eff'>--%</text>"
"<text x='340' y='96' text-anchor='middle' fill='#e8f1f8' font-size='12' id='sv_flw'>-- / -- m3/h</text>"
"<text x='340' y='116' text-anchor='middle' fill='#8aa6bd' font-size='11' id='sv_byp'>Bypass --%</text>"
"<path class='flow-sup' d='M20,52 L258,52' marker-end='url(#ab)'/>"
"<path class='flow-sup' d='M422,132 L660,132' marker-end='url(#ab)'/>"
"<path class='flow-exh' d='M660,52 L422,52' marker-end='url(#ao)'/>"
"<path class='flow-exh' d='M258,132 L20,132' marker-end='url(#ao)'/>"
"<text x='24' y='38' fill='#38bdf8' font-size='12' font-weight='600' id='sv_out'>--</text>"
"<text x='24' y='158' fill='#8aa6bd' font-size='12' font-weight='600' id='sv_exh'>--</text>"
"<text x='656' y='38' text-anchor='end' fill='#fb923c' font-size='12' font-weight='600' id='sv_ext'>--</text>"
"<text x='656' y='158' text-anchor='end' fill='#4ade80' font-size='12' font-weight='600' id='sv_sup'>--</text>"
"</svg>"
"<div class='kgrid'>"
"<div class='kpi'><small data-i18n='air_out'>Air exterieur</small><b id='k_out'>--</b></div>"
"<div class='kpi'><small data-i18n='air_sup'>Air souffle</small><b id='k_sup'>--</b></div>"
"<div class='kpi'><small data-i18n='air_ext'>Air extrait</small><b id='k_ext'>--</b></div>"
"<div class='kpi'><small data-i18n='air_exh'>Air rejete</small><b id='k_exh'>--</b></div>"
"<div class='kpi'><small data-i18n='eff'>Rendement</small><b id='k_eff'>--</b></div>"
"<div class='kpi'><small data-i18n='pwr'>Puissance</small><b id='k_pwr'>--</b></div>"
"<div class='kpi'><small data-i18n='flows'>Debits S/E</small><b id='k_flw'>--</b></div>"
"<div class='kpi'><small data-i18n='byp_tgt'>Bypass / Consigne</small><b id='k_byp'>--</b></div>"
"</div>"
"<div class='ctl-grp'><div class='ctl-lbl' data-i18n='ctl_fan'>Ventilation &amp; Modes</div><div class='actions'>"
"<button class='btn-sec' id='b_s0' onclick=\"sendCmd('ventilation_level_0')\">0</button>"
"<button class='btn-sec' id='b_s1' onclick=\"sendCmd('ventilation_level_1')\">1</button>"
"<button class='btn-sec' id='b_s2' onclick=\"sendCmd('ventilation_level_2')\">2</button>"
"<button class='btn-sec' id='b_s3' onclick=\"sendCmd('ventilation_level_3')\">3</button>"
"<button class='btn-sec' id='b_auto' onclick=\"sendCmd('auto')\">Auto</button>"
"<button class='btn-sec' onclick=\"sendCmd('ventilation_boost_10m')\">Boost 10m</button>"
"<button class='btn-sec' onclick=\"sendCmd('ventilation_boost_30m')\">Boost 30m</button>"
"<button class='btn-sec' onclick=\"sendCmd('ventilation_boost_stop')\" data-i18n='b_stop'>Stop Boost</button>"
"</div></div>"
"<div class='ctl-grp'><div class='ctl-lbl' data-i18n='ctl_byp'>Bypass &amp; Profil thermique</div><div class='actions'>"
"<button class='btn-sec' id='b_ba' onclick=\"sendCmd('bypass_auto')\" data-i18n='byp_a'>Bypass Auto</button>"
"<button class='btn-sec' id='b_bo' onclick=\"sendCmd('bypass_activate_1h')\" data-i18n='byp_o'>Ouvrir 1h</button>"
"<button class='btn-sec' id='b_bc' onclick=\"sendCmd('bypass_deactivate_1h')\" data-i18n='byp_c'>Fermer 1h</button>"
"<button class='btn-sec' id='b_tn' onclick=\"sendCmd('temp_profile_normal')\" data-i18n='tp_n'>Normal</button>"
"<button class='btn-sec' id='b_tc' onclick=\"sendCmd('temp_profile_cool')\" data-i18n='tp_c'>Froid</button>"
"<button class='btn-sec' id='b_tw' onclick=\"sendCmd('temp_profile_warm')\" data-i18n='tp_w'>Chaud</button>"
"<button class='btn-primary' onclick=\"sendCmd('refresh')\" data-i18n='refresh'>Actualiser</button>"
"</div></div></section>"
"<section class='card'><h2 data-i18n='cfg_title'>Configuration MQTT &amp; CAN</h2>"
"<form id='cfg_form'>"
"<div class='row2'><div class='field'><label data-i18n='mqtt_host'>Serveur MQTT (IP / Host)</label><input type='text' id='mqtt_host' name='mqtt_host'></div>"
"<div class='field'><label data-i18n='mqtt_port'>Port MQTT</label><input type='number' id='mqtt_port' name='mqtt_port' min='1' max='65535'></div></div>"
"<div class='row2'><div class='field'><label data-i18n='mqtt_user'>Utilisateur MQTT</label><input type='text' id='mqtt_user' name='mqtt_user'></div>"
"<div class='field'><label data-i18n='mqtt_pass'>Mot de passe MQTT</label><input type='password' id='mqtt_pass' name='mqtt_pass' data-i18n-ph='pass_ph' placeholder='Laisser vide = inchange'></div></div>"
"<div class='row2'><div class='field'><label>CAN TX GPIO</label><input type='number' id='can_tx_gpio' name='can_tx_gpio' min='0' max='48'></div>"
"<div class='field'><label>CAN RX GPIO</label><input type='number' id='can_rx_gpio' name='can_rx_gpio' min='0' max='48'></div></div>"
"<div class='field'><label style='display:flex;align-items:center;gap:8px;cursor:pointer;color:var(--txt)'>"
"<input type='checkbox' id='can_listen_only' name='can_listen_only' style='width:auto'><span data-i18n='listen_only'>Mode ecoute CAN (Listen-Only)</span>"
"<span class='badge warn' id='lo_badge' style='margin-left:auto' data-i18n='wait_can'>En attente CAN</span></label></div>"
"<div class='actions'><button type='submit' class='btn-primary' data-i18n='save'>Enregistrer</button>"
"<button type='button' class='btn-sec' onclick='restartDevice()' data-i18n='restart'>Redemarrer</button>"
"<span class='status' id='cfg_status'></span></div></form></section>"
"<section class='card' id='matter_sec' style='display:none'><h2 data-i18n='matter_title'>Appairage Matter</h2>"
"<div class='matter-wrap'>"
"<span class='badge warn' id='m_status'>...</span>"
"<div class='qr-frame'><img id='m_qr' alt='QR Code Matter' width='200' height='200'></div>"
"<div><div style='font-size:12px;color:var(--muted);margin-bottom:4px' data-i18n='m_code_lbl'>Code de configuration manuel</div>"
"<div class='code-box' id='m_code'>-</div></div>"
"<div class='actions'><button class='btn-primary' onclick='startPairing()' data-i18n='m_pair_btn'>Lancer l appairage</button>"
"<button class='btn-sec' onclick='loadMatter()' data-i18n='refresh'>Actualiser</button>"
"<button class='btn-danger' onclick='resetMatter()' data-i18n='m_reset'>Reinitialiser Matter</button></div>"
"</div></section>"
#ifndef NO_OTA
"<section class='card'><h2 data-i18n='ota_title'>Mise a jour Firmware (OTA)</h2>"
"<form method='POST' action='/update' enctype='multipart/form-data' id='upload_form'>"
"<input type='file' name='update' id='file_input' accept='.bin'>"
"<div class='actions'><input type='submit' class='btn-primary' id='ota_sub' data-i18n-val='ota_btn' value='Installer le firmware'>"
"<span class='status' id='prg' data-i18n='waiting'>En attente</span></div>"
"<div class='pbar'><div class='pfill' id='pfill'></div></div></form>"
"<hr style='border:none;border-top:1px solid var(--border);margin:18px 0'>"
"<div class='actions'><button class='btn-sec' id='led_btn' onclick='toggleLed()' data-i18n='led_off_btn'>Couper la LED</button><button class='btn-danger' onclick='restartDevice()' data-i18n='restart_dev'>Redemarrer l appareil</button></div></section>"
#else
"<section class='card'><h2 data-i18n='sys_title'>Systeme</h2>"
"<p class='status' data-i18n='ota_off'>Mise a jour OTA desactivee sur ce modele (flash 4 Mo).</p>"
"<div class='actions'><button class='btn-sec' id='led_btn' onclick='toggleLed()' data-i18n='led_off_btn'>Couper la LED</button><button class='btn-danger' onclick='restartDevice()' data-i18n='restart_dev'>Redemarrer l appareil</button></div></section>"
#endif
"<section class='card wide'><h2><span data-i18n='logs_title'>Journaux serie</span> <span class='status' data-i18n='logs_sub'>300 derniers messages</span></h2>"
"<div id='logs' data-i18n='loading'>Chargement...</div>"
"<div class='actions'><button class='btn-primary' onclick='refreshLogs()' data-i18n='refresh'>Rafraichir</button>"
"<button class='btn-sec' onclick='autoRefresh()' id='autoBtn'>Auto-Refresh: OFF</button>"
"<button class='btn-sec' onclick='clearLogs()' data-i18n='clear'>Effacer</button></div></section>"
"</main><script>"
"var I18N={"
"fr:{sub:'Passerelle CAN · MQTT · Matter',srv_ok:'Serveur OK',st_title:'Statut temps reel',dash_title:'Tableau de bord & Pilotage VMC',air_out:'Air exterieur',air_sup:'Air souffle',air_ext:'Air extrait',air_exh:'Air rejete',pwr:'Puissance',flows:'Debits S/E',byp_tgt:'Bypass / Consigne',ctl_fan:'Ventilation & Modes',ctl_byp:'Bypass & Profil thermique',b_stop:'Stop Boost',byp_a:'Bypass Auto',byp_o:'Ouvrir 1h',byp_c:'Fermer 1h',tp_n:'Normal',tp_c:'Froid',tp_w:'Chaud',cmd_ok:'Commande envoyee',loading:'Chargement...',no_alerts:'Aucune alerte VMC',cfg_title:'Configuration MQTT & CAN',mqtt_host:'Serveur MQTT (IP / Host)',mqtt_port:'Port MQTT',mqtt_user:'Utilisateur MQTT',mqtt_pass:'Mot de passe MQTT',pass_ph:'Laisser vide = inchange',listen_only:'Mode ecoute CAN (Listen-Only)',wait_can:'En attente CAN',can_rx_ok:'Trames CAN recues (OK)',save:'Enregistrer',restart:'Redemarrer',matter_title:'Appairage Matter',m_code_lbl:'Code de configuration manuel',refresh:'Actualiser',m_reset:'Reinitialiser Matter',ota_title:'Mise a jour Firmware (OTA)',ota_btn:'Installer le firmware',waiting:'En attente',restart_dev:'Redemarrer l appareil',led_off_btn:'Couper la LED',led_on_btn:'Allumer la LED',sys_title:'Systeme',ota_off:'Mise a jour OTA desactivee sur ce modele (flash 4 Mo).',logs_title:'Journaux serie',logs_sub:'300 derniers messages',clear:'Effacer',m_pair:'Matter: Appairage',m_pair_btn:'Lancer l appairage',m_closed:'Fenetre fermee',m_open:'Appairage ouvert',m_ok:'Matter OK',restarting:'Redemarrage en cours...',saved_reboot:' - redemarrer pour appliquer',confirm_mode:'Changer le mode CAN vers ',confirm_reboot:'Redemarrer l appareil ?',confirm_mreset:'Reinitialiser l appairage Matter ?',speed:'Vitesse',temp:'T ext/int',hum:'HR ext/int',bypass:'Bypass',filter:'Filtre',eff:'Rendement',alerts:'Alertes VMC',frames:'trames',status:'Statut'},"
"en:{sub:'CAN · MQTT · Matter Bridge',srv_ok:'Server OK',st_title:'Live Status',dash_title:'MVHR Dashboard & Controls',air_out:'Outdoor Air',air_sup:'Supply Air',air_ext:'Extract Air',air_exh:'Exhaust Air',pwr:'Power',flows:'Flows S/E',byp_tgt:'Bypass / Target',ctl_fan:'Ventilation & Modes',ctl_byp:'Bypass & Temp Profile',b_stop:'Stop Boost',byp_a:'Bypass Auto',byp_o:'Open 1h',byp_c:'Close 1h',tp_n:'Normal',tp_c:'Cool',tp_w:'Warm',cmd_ok:'Command sent',loading:'Loading...',no_alerts:'No MVHR alerts',cfg_title:'MQTT & CAN Configuration',mqtt_host:'MQTT Host (IP / Host)',mqtt_port:'MQTT Port',mqtt_user:'MQTT User',mqtt_pass:'MQTT Password',pass_ph:'Leave blank = unchanged',listen_only:'CAN Listen-Only Mode',wait_can:'Waiting for CAN',can_rx_ok:'CAN frames received (OK)',save:'Save',restart:'Restart',matter_title:'Matter Pairing',m_code_lbl:'Manual pairing code',refresh:'Refresh',m_reset:'Reset Matter',ota_title:'Firmware Update (OTA)',ota_btn:'Install Firmware',waiting:'Waiting',restart_dev:'Restart Device',led_off_btn:'Turn LED Off',led_on_btn:'Turn LED On',sys_title:'System',ota_off:'OTA update disabled on this model (4 MB flash).',logs_title:'Serial Logs',logs_sub:'Last 300 messages',clear:'Clear',m_pair:'Matter: Pairing',m_pair_btn:'Start Pairing',m_closed:'Window closed',m_open:'Pairing open',m_ok:'Matter OK',restarting:'Restarting...',saved_reboot:' - restart to apply',confirm_mode:'Switch CAN mode to ',confirm_reboot:'Restart device?',confirm_mreset:'Reset Matter pairing?',speed:'Speed',temp:'Outdoor/Extract T',hum:'Outdoor/Extract RH',bypass:'Bypass',filter:'Filter',eff:'Efficiency',alerts:'MVHR Alerts',frames:'frames',status:'Status'},"
"nl:{sub:'CAN · MQTT · Matter Bridge',srv_ok:'Server OK',st_title:'Livestatus',dash_title:'WTW Dashboard & Bediening',air_out:'Buitenlucht',air_sup:'Toevoerlucht',air_ext:'Afvoerlucht',air_exh:'Uitblaaslucht',pwr:'Vermogen',flows:'Debiet T/A',byp_tgt:'Bypass / Doel',ctl_fan:'Ventilatie & Modi',ctl_byp:'Bypass & Temp-profiel',b_stop:'Stop Boost',byp_a:'Bypass Auto',byp_o:'Open 1u',byp_c:'Sluit 1u',tp_n:'Normaal',tp_c:'Koel',tp_w:'Warm',cmd_ok:'Opdracht verzonden',loading:'Laden...',no_alerts:'Geen WTW-meldingen',cfg_title:'MQTT & CAN Configuratie',mqtt_host:'MQTT Host (IP / Host)',mqtt_port:'MQTT Poort',mqtt_user:'MQTT Gebruiker',mqtt_pass:'MQTT Wachtwoord',pass_ph:'Leeg = ongewijzigd',listen_only:'CAN Alleen-luisteren (Listen-Only)',wait_can:'Wachten op CAN',can_rx_ok:'CAN-frames ontvangen (OK)',save:'Opslaan',restart:'Herstarten',matter_title:'Matter Koppeling',m_code_lbl:'Handmatige koppelcode',refresh:'Vernieuwen',m_reset:'Matter resetten',ota_title:'Firmware-update (OTA)',ota_btn:'Firmware installeren',waiting:'Wachten',restart_dev:'Apparaat herstarten',led_off_btn:'LED uitschakelen',led_on_btn:'LED inschakelen',sys_title:'Systeem',ota_off:'OTA uitgeschakeld op dit model (4 MB flash).',logs_title:'Seriële logs',logs_sub:'Laatste 300 berichten',clear:'Wissen',m_pair:'Matter: Koppelen',m_pair_btn:'Koppelen starten',m_closed:'Venster gesloten',m_open:'Koppelen open',m_ok:'Matter OK',restarting:'Herstarten...',saved_reboot:' - herstart om toe te passen',confirm_mode:'CAN-modus wijzigen naar ',confirm_reboot:'Apparaat herstarten?',confirm_mreset:'Matter-koppeling resetten?',speed:'Stand',temp:'Buiten/Afvoer T',hum:'Buiten/Afvoer RV',bypass:'Bypass',filter:'Filter',eff:'Rendement',alerts:'WTW-meldingen',frames:'frames',status:'Status'},"
"de:{sub:'CAN · MQTT · Matter Bridge',srv_ok:'Server OK',st_title:'Echtzeitstatus',dash_title:'KWL Dashboard & Steuerung',air_out:'Außenluft',air_sup:'Zuluft',air_ext:'Abluft',air_exh:'Fortluft',pwr:'Leistung',flows:'Volumenstrom',byp_tgt:'Bypass / Soll',ctl_fan:'Lüftung & Modi',ctl_byp:'Bypass & Temp-Profil',b_stop:'Boost Stopp',byp_a:'Bypass Auto',byp_o:'Öffnen 1h',byp_c:'Schließen 1h',tp_n:'Normal',tp_c:'Kühl',tp_w:'Warm',cmd_ok:'Befehl gesendet',loading:'Wird geladen...',no_alerts:'Keine KWL-Alarme',cfg_title:'MQTT & CAN Konfiguration',mqtt_host:'MQTT Host (IP / Host)',mqtt_port:'MQTT Port',mqtt_user:'MQTT Benutzer',mqtt_pass:'MQTT Passwort',pass_ph:'Leer = unverändert',listen_only:'CAN Listen-Only-Modus',wait_can:'Warte auf CAN',can_rx_ok:'CAN-Frames empfangen (OK)',save:'Speichern',restart:'Neustart',matter_title:'Matter Kopplung',m_code_lbl:'Manueller Kopplungscode',refresh:'Aktualisieren',m_reset:'Matter zurücksetzen',ota_title:'Firmware-Update (OTA)',ota_btn:'Firmware installieren',waiting:'Wartet',restart_dev:'Gerät neu starten',led_off_btn:'LED ausschalten',led_on_btn:'LED einschalten',sys_title:'System',ota_off:'OTA auf diesem Modell deaktiviert (4 MB Flash).',logs_title:'Serielle Logs',logs_sub:'Letzte 300 Meldungen',clear:'Löschen',m_pair:'Matter: Koppeln',m_pair_btn:'Kopplung starten',m_closed:'Fenster geschlossen',m_open:'Kopplung offen',m_ok:'Matter OK',restarting:'Neustart läuft...',saved_reboot:' - zum Anwenden neu starten',confirm_mode:'CAN-Modus wechseln zu ',confirm_reboot:'Gerät neu starten?',confirm_mreset:'Matter-Kopplung zurücksetzen?',speed:'Stufe',temp:'Außen/Abluft T',hum:'Außen/Abluft rF',bypass:'Bypass',filter:'Filter',eff:'Wirkungsgrad',alerts:'KWL-Alarme',frames:'Frames',status:'Status'},"
"es:{sub:'Pasarela CAN · MQTT · Matter',srv_ok:'Servidor OK',st_title:'Estado en vivo',dash_title:'Panel y Control VMC',air_out:'Aire exterior',air_sup:'Aire impulsado',air_ext:'Aire extraído',air_exh:'Aire expulsado',pwr:'Potencia',flows:'Caudal I/E',byp_tgt:'Bypass / Consigna',ctl_fan:'Ventilación y Modos',ctl_byp:'Bypass y Perfil Térmico',b_stop:'Parar Boost',byp_a:'Bypass Auto',byp_o:'Abrir 1h',byp_c:'Cerrar 1h',tp_n:'Normal',tp_c:'Frío',tp_w:'Calor',cmd_ok:'Comando enviado',loading:'Cargando...',no_alerts:'Sin alertas VMC',cfg_title:'Configuración MQTT & CAN',mqtt_host:'Servidor MQTT (IP / Host)',mqtt_port:'Puerto MQTT',mqtt_user:'Usuario MQTT',mqtt_pass:'Contraseña MQTT',pass_ph:'Vacío = sin cambios',listen_only:'Modo escucha CAN (Listen-Only)',wait_can:'Esperando CAN',can_rx_ok:'Tramas CAN recibidas (OK)',save:'Guardar',restart:'Reiniciar',matter_title:'Emparejamiento Matter',m_code_lbl:'Código de emparejamiento manual',refresh:'Actualizar',m_reset:'Restablecer Matter',ota_title:'Actualización Firmware (OTA)',ota_btn:'Instalar firmware',waiting:'En espera',restart_dev:'Reiniciar dispositivo',led_off_btn:'Apagar LED',led_on_btn:'Encender LED',sys_title:'Sistema',ota_off:'OTA desactivado en este modelo (flash 4 MB).',logs_title:'Registros serie',logs_sub:'Últimos 300 mensajes',clear:'Limpiar',m_pair:'Matter: Emparejando',m_pair_btn:'Iniciar emparejamiento',m_closed:'Ventana cerrada',m_open:'Emparejamiento abierto',m_ok:'Matter OK',restarting:'Reiniciando...',saved_reboot:' - reiniciar para aplicar',confirm_mode:'¿Cambiar modo CAN a ',confirm_reboot:'¿Reiniciar dispositivo?',confirm_mreset:'¿Restablecer emparejamiento Matter?',speed:'Velocidad',temp:'T ext/int',hum:'HR ext/int',bypass:'Bypass',filter:'Filtro',eff:'Rendimiento',alerts:'Alertas VMC',frames:'tramas',status:'Estado'},"
"it:{sub:'Bridge CAN · MQTT · Matter',srv_ok:'Server OK',st_title:'Stato in tempo reale',dash_title:'Dashboard e Controllo VMC',air_out:'Aria esterna',air_sup:'Aria immessa',air_ext:'Aria estratta',air_exh:'Aria espulsa',pwr:'Potenza',flows:'Portata I/E',byp_tgt:'Bypass / Target',ctl_fan:'Ventilazione e Modi',ctl_byp:'Bypass e Profilo Termico',b_stop:'Stop Boost',byp_a:'Bypass Auto',byp_o:'Apri 1h',byp_c:'Chiudi 1h',tp_n:'Normale',tp_c:'Freddo',tp_w:'Caldo',cmd_ok:'Comando inviato',loading:'Caricamento...',no_alerts:'Nessun avviso VMC',cfg_title:'Configurazione MQTT & CAN',mqtt_host:'Host MQTT (IP / Host)',mqtt_port:'Porta MQTT',mqtt_user:'Utente MQTT',mqtt_pass:'Password MQTT',pass_ph:'Vuoto = invariato',listen_only:'Modo ascolto CAN (Listen-Only)',wait_can:'In attesa CAN',can_rx_ok:'Frame CAN ricevuti (OK)',save:'Salva',restart:'Riavvia',matter_title:'Abbinamento Matter',m_code_lbl:'Codice di abbinamento manuale',refresh:'Aggiorna',m_reset:'Ripristina Matter',ota_title:'Aggiornamento Firmware (OTA)',ota_btn:'Installa firmware',waiting:'In attesa',restart_dev:'Riavvia dispositivo',led_off_btn:'Spegni LED',led_on_btn:'Accendi LED',sys_title:'Sistema',ota_off:'OTA disabilitato su questo modello (flash 4 MB).',logs_title:'Log seriali',logs_sub:'Ultimi 300 messaggi',clear:'Pulisci',m_pair:'Matter: Abbinamento',m_pair_btn:'Avvia abbinamento',m_closed:'Finestra chiusa',m_open:'Abbinamento aperto',m_ok:'Matter OK',restarting:'Riavvio...',saved_reboot:' - riavvia per applicare',confirm_mode:'Cambiare modalità CAN in ',confirm_reboot:'Riavviare il dispositivo?',confirm_mreset:'Ripristinare abbinamento Matter?',speed:'Velocità',temp:'T est/int',hum:'UR est/int',bypass:'Bypass',filter:'Filtro',eff:'Rendimento',alerts:'Avvisi VMC',frames:'frame',status:'Stato'}"
"};"
"var LANG=(localStorage.getItem('cs_lang')||(navigator.language||'en').slice(0,2).toLowerCase());"
"if(!I18N[LANG])LANG='en';"
"function T(k){return (I18N[LANG]&&I18N[LANG][k])||I18N.en[k]||k;}"
"function applyLang(l){LANG=I18N[l]?l:'en';localStorage.setItem('cs_lang',LANG);"
"document.documentElement.lang=LANG;document.getElementById('lang_sel').value=LANG;"
"document.querySelectorAll('[data-i18n]').forEach(function(e){e.textContent=T(e.getAttribute('data-i18n'));});"
"document.querySelectorAll('[data-i18n-ph]').forEach(function(e){e.placeholder=T(e.getAttribute('data-i18n-ph'));});"
"document.querySelectorAll('[data-i18n-val]').forEach(function(e){e.value=T(e.getAttribute('data-i18n-val'));});}"
"document.getElementById('lang_sel').addEventListener('change',function(){applyLang(this.value);updateLedBtn();loadStatus();loadMatter();});"
"applyLang(LANG);"
"var autoRefreshInterval=null,initialListenOnly=false,ledEnabled=true;"
"function updateLedBtn(){var b=document.getElementById('led_btn');if(b)b.textContent=T(ledEnabled?'led_off_btn':'led_on_btn');}"
"function toggleLed(){var next=!ledEnabled;var p=new URLSearchParams();p.set('led_enabled',next?'1':'0');"
"fetch('/config',{method:'POST',body:p}).then(function(r){if(r.ok){ledEnabled=next;updateLedBtn();}});}"
"function loadConfig(){fetch('/config').then(function(r){return r.json()}).then(function(c){"
"document.getElementById('mqtt_host').value=c.mqtt_host||'';"
"document.getElementById('mqtt_port').value=c.mqtt_port||1883;"
"document.getElementById('mqtt_user').value=c.mqtt_user||'';"
"document.getElementById('can_tx_gpio').value=c.can_tx_gpio;"
"document.getElementById('can_rx_gpio').value=c.can_rx_gpio;"
"initialListenOnly=!!c.can_listen_only;"
"document.getElementById('can_listen_only').checked=initialListenOnly;"
"ledEnabled=(c.led_enabled!==false);updateLedBtn();})}"
"document.getElementById('cfg_form').addEventListener('submit',function(e){e.preventDefault();"
"var newLo=document.getElementById('can_listen_only').checked;"
"var modeChanged=(newLo!==initialListenOnly);"
"if(modeChanged){var label=newLo?'Listen-Only':'Normal (Full)';"
"if(!confirm(T('confirm_mode')+label+' ?')){"
"document.getElementById('can_listen_only').checked=initialListenOnly;return;}}"
"var body=new URLSearchParams(new FormData(this));"
"body.set('can_listen_only',newLo?'1':'0');"
"fetch('/config',{method:'POST',body:body}).then(function(r){return r.text()}).then(function(t){"
"if(modeChanged&&t==='OK'){initialListenOnly=newLo;"
"document.getElementById('cfg_status').textContent=T('restarting');"
"fetch('/restart',{method:'POST'}).then(function(){setTimeout(function(){location.reload()},8000)});}"
"else{document.getElementById('cfg_status').textContent=t+T('saved_reboot');}})});"
"function loadMatter(){fetch('/matter/info').then(function(r){if(!r.ok)return null;return r.json()}).then(function(m){"
"if(!m)return;document.getElementById('matter_sec').style.display='block';"
"var st=document.getElementById('m_status'),hb=document.getElementById('hdr_matter');"
"var txt=m.commissioned?T('m_ok'):(m.window_open?T('m_open'):T('m_closed'));"
"st.textContent=txt;"
"st.className='badge '+((m.commissioned||m.window_open)?'ok':'warn');"
"hb.textContent=m.commissioned?T('m_ok'):(m.window_open?T('m_open'):T('m_closed'));"
"hb.className='badge '+((m.commissioned||m.window_open)?'ok':'warn');"
"document.getElementById('m_code').textContent=m.manual_code||'-';"
"document.getElementById('m_qr').src='/matter/qrcode.svg?t='+Date.now();}).catch(function(){})}"
"function startPairing(){fetch('/matter/pair',{method:'POST'}).then(function(){setTimeout(loadMatter,400)})}"
"function resetMatter(){if(confirm(T('confirm_mreset'))){"
"fetch('/matter/reset',{method:'POST'}).then(function(){setTimeout(loadMatter,800)})}}"
"function refreshLogs(){fetch('/logs').then(function(r){return r.text()}).then(function(d){"
"var el=document.getElementById('logs');el.textContent=d;el.scrollTop=el.scrollHeight})}"
"function clearLogs(){document.getElementById('logs').textContent=''}"
"function autoRefresh(){var b=document.getElementById('autoBtn');"
"if(autoRefreshInterval){clearInterval(autoRefreshInterval);autoRefreshInterval=null;b.textContent='Auto-Refresh: OFF'}"
"else{autoRefreshInterval=setInterval(refreshLogs,1000);b.textContent='Auto-Refresh: ON';refreshLogs()}}"
"function restartDevice(){if(confirm(T('confirm_reboot'))){"
"fetch('/restart',{method:'POST'}).then(function(){alert(T('restarting'));setTimeout(function(){location.reload()},8000)})}}"
#ifndef NO_OTA
"document.getElementById('upload_form').addEventListener('submit',function(e){e.preventDefault();"
"var f=document.getElementById('file_input');if(!f.files.length)return;"
"var d=new FormData();d.append('update',f.files[0]);var x=new XMLHttpRequest();x.open('POST','/update',true);"
"x.upload.addEventListener('progress',function(ev){if(ev.lengthComputable){var p=Math.round(ev.loaded/ev.total*100);"
"document.getElementById('prg').textContent=p+'%';document.getElementById('pfill').style.width=p+'%'}});"
"x.onload=function(){document.getElementById('prg').textContent=T('status')+': '+x.responseText};x.send(d)});"
#endif
"function sendCmd(c){var p=new URLSearchParams();p.set('cmd',c);var st=document.getElementById('cmd_st');"
"fetch('/cmd',{method:'POST',body:p}).then(function(r){return r.text().then(function(t){"
"st.textContent=r.ok?T('cmd_ok'):t;setTimeout(loadStatus,600);setTimeout(function(){st.textContent=''},3000);});});}"
"function setAct(id,on){var e=document.getElementById(id);if(e)e.className='btn-sec'+(on?' btn-act':'');}"
"function loadStatus(){fetch('/status').then(function(r){if(!r.ok)return null;return r.json()}).then(function(s){"
"if(!s)return;"
"var cb=document.getElementById('st_can'),lb=document.getElementById('lo_badge');"
"cb.textContent=(s.can_online?'CAN OK':'CAN OFF')+' ('+s.can_frames+' '+T('frames')+')';"
"cb.className='badge '+(s.can_online?'ok':'warn');"
"if(s.can_frames>0){lb.textContent=T('can_rx_ok');lb.className='badge ok';}"
"else{lb.textContent=T('wait_can');lb.className='badge warn';}"
"var mb=document.getElementById('st_mqtt');mb.textContent=s.mqtt_connected?'MQTT OK':'MQTT OFF';"
"mb.className='badge '+(s.mqtt_connected?'ok':'warn');"
"document.getElementById('st_rssi').textContent='WiFi: '+s.wifi_rssi+' dBm';"
"document.getElementById('st_up').textContent='Uptime: '+s.uptime+' s';"
"var bo=document.getElementById('st_busoff');bo.textContent='BUS_OFF: '+s.can_bus_off;"
"bo.className='badge '+(s.can_bus_off>0?'err':'ok');"
"document.getElementById('st_vals').textContent="
"T('speed')+': '+s.fan_speed+' | '+T('temp')+': '+s.outdoor_temp+' / '+s.extract_temp+' C | '"
"+T('hum')+': '+s.outdoor_hum+' / '+s.extract_hum+'% | '+T('bypass')+': '+s.bypass+'% | '"
"+T('filter')+': '+s.filter_days+' d | '+T('eff')+': '+s.heat_eff+'%';"
"document.getElementById('k_out').textContent=s.outdoor_temp+' C · '+s.outdoor_hum+'%';"
"document.getElementById('k_sup').textContent=s.supply_temp+' C · '+s.supply_hum+'%';"
"document.getElementById('k_ext').textContent=s.extract_temp+' C · '+s.extract_hum+'%';"
"document.getElementById('k_exh').textContent=s.exhaust_temp+' C · '+s.exhaust_hum+'%';"
"document.getElementById('k_eff').textContent=s.heat_eff+' %';"
"document.getElementById('k_pwr').textContent=s.power_w+' W';"
"document.getElementById('k_flw').textContent=s.supply_flow+' / '+s.exhaust_flow+' m3/h';"
"document.getElementById('k_byp').textContent=s.bypass+'% · '+s.target_temp+' C';"
"document.getElementById('sv_out').textContent=T('air_out')+': '+s.outdoor_temp+' C · '+s.outdoor_hum+'%';"
"document.getElementById('sv_sup').textContent=T('air_sup')+': '+s.supply_temp+' C · '+s.supply_hum+'%';"
"document.getElementById('sv_ext').textContent=T('air_ext')+': '+s.extract_temp+' C · '+s.extract_hum+'%';"
"document.getElementById('sv_exh').textContent=T('air_exh')+': '+s.exhaust_temp+' C · '+s.exhaust_hum+'%';"
"document.getElementById('sv_eff').textContent=s.heat_eff+'%';"
"document.getElementById('sv_flw').textContent=s.supply_flow+' / '+s.exhaust_flow+' m3/h';"
"document.getElementById('sv_byp').textContent='Bypass '+s.bypass+'% · '+s.power_w+' W';"
"var svg=document.getElementById('vmc_svg');"
"var sf=parseFloat(s.supply_flow)||0,ef=parseFloat(s.exhaust_flow)||0,sp=parseInt(s.fan_speed,10)||0;"
"var sd=(sf>0)?Math.max(0.35,240/sf):((sp>0)?(2.2-sp*0.45):0);"
"var ed=(ef>0)?Math.max(0.35,240/ef):((sp>0)?(2.2-sp*0.45):0);"
"svg.style.setProperty('--sd',sd>0?(sd.toFixed(2)+'s'):'0s');"
"svg.style.setProperty('--ed',ed>0?(ed.toFixed(2)+'s'):'0s');"
"var isAuto=(s.operating_mode==='auto');"
"setAct('b_s0',!isAuto&&s.fan_speed==='0');setAct('b_s1',!isAuto&&s.fan_speed==='1');"
"setAct('b_s2',!isAuto&&s.fan_speed==='2');setAct('b_s3',!isAuto&&s.fan_speed==='3');setAct('b_auto',isAuto);"
"setAct('b_ba',s.bypass_mode==='auto');setAct('b_bo',s.bypass_mode==='activated');setAct('b_bc',s.bypass_mode==='deactivated');"
"setAct('b_tn',s.temp_profile==='auto'||s.temp_profile==='normal');setAct('b_tc',s.temp_profile==='cold');setAct('b_tw',s.temp_profile==='warm');"
"var al=document.getElementById('st_alerts');"
"if(s.alerts&&s.alerts.length>0){al.style.color='#f87171';al.textContent=T('alerts')+': '+s.alerts.join(' · ');}"
"else{al.style.color='#4ade80';al.textContent=T('no_alerts');}}).catch(function(){})}"
"loadConfig();loadStatus();loadMatter();refreshLogs();setInterval(loadStatus,5000);</script></body></html>";
  WebServer server(80);
#ifndef NO_OTA
  static bool ota_upload_authorized = false;
  static bool ota_update_started = false;
#endif

  static bool checkAuth() {
    if (!server.authenticate(OTA_USER, OTA_PASS)) {
      server.requestAuthentication();
      return false;
    }
    server.sendHeader("X-Content-Type-Options", "nosniff");
    server.sendHeader("X-Frame-Options", "DENY");
    server.sendHeader("Cache-Control", "no-store");
    return true;
  }

  static const char* fmtInt(bool valid, int val, char* buf, size_t sz) {
    if (!valid) return "--";
    snprintf(buf, sz, "%d", val);
    return buf;
  }

  static const char* fmtFloat(bool valid, float val, uint8_t dec, char* buf, size_t sz) {
    if (!valid) return "--";
    snprintf(buf, sz, dec == 0 ? "%.0f" : "%.1f", val);
    return buf;
  }

  void OTA::setup() {
    if (strcmp(OTA_PASS, "comfoair") == 0) {
      Serial.println("WARNING: Default OTA_PASS in use — change it in secrets.h!");
    }
#ifndef HEADLESS_BRIDGE
    /*use mdns for host name resolution*/
    uint8_t mac[6];
    WiFi.macAddress(mac);
    char mdnsHost[32];
    snprintf(mdnsHost, sizeof(mdnsHost), "comfoesp32-%02x%02x%02x", mac[3], mac[4], mac[5]);
    if (!MDNS.begin(mdnsHost)) {
      Serial.println("Error setting up MDNS responder!");
    } else {
      Serial.printf("mDNS: http://%s.local/\n", mdnsHost);
    }
#endif
    
    // Main page with logs and OTA
    server.on("/", HTTP_GET, []() {
      if (!checkAuth()) return;
      server.sendHeader("Connection", "close");
      server.send(200, "text/html", serverIndex);
    });
    
    // Logs endpoint - stream line by line without 38KB heap allocation
    server.on("/logs", HTTP_GET, []() {
      if (!checkAuth()) return;
      server.setContentLength(CONTENT_LENGTH_UNKNOWN);
      server.send(200, "text/plain", "");
      int start = (logCount < LOG_BUFFER_SIZE) ? 0 : logIndex;
      for (int i = 0; i < logCount; i++) {
        int idx = (start + i) % LOG_BUFFER_SIZE;
        server.sendContent(logBuffer[idx]);
        server.sendContent("\n");
      }
      server.sendContent("");
    });
    
    // Restart endpoint - soft reset the device
    server.on("/restart", HTTP_POST, []() {
      if (!checkAuth()) return;
      server.send(200, "text/plain", "Restarting...");
      delay(500);  // Give time for response to be sent
      ESP.restart();
    });

    // Live status JSON endpoint (CAN, MQTT, WiFi, telemetry, alerts)
    server.on("/status", HTTP_GET, []() {
      if (!checkAuth()) return;
      static const char* kAlertLabels[9] = {
        "Surchauffe", "Sonde T ext/prech", "Position prechauffage",
        "Pression extraction", "Pression soufflage", "Regul T prechauffage",
        "Regul T soufflage", "Filtre a remplacer", "Avertissement systeme"
      };
      char alertsJson[256];
      size_t apos = 0;
      alertsJson[apos++] = '[';
      bool first = true;
      uint16_t mask = ::comfo ? ::comfo->getTelemetry().alerts_mask : 0;
      for (int i = 0; i < 9; i++) {
        if (mask & (1u << i)) {
          apos += snprintf(alertsJson + apos, sizeof(alertsJson) - apos,
                           "%s\"%s\"", first ? "" : ",", kAlertLabels[i]);
          first = false;
        }
      }
      if (apos < sizeof(alertsJson) - 1) alertsJson[apos++] = ']';
      alertsJson[apos] = '\0';

      static const comfoair::ComfoTelemetry kEmptyTelemetry;
#if defined(USE_PAUL_NOVUS_RS485) && USE_PAUL_NOVUS_RS485
      const comfoair::ComfoTelemetry& t = paulNovusRs485.getTelemetry();
      bool bus_online = paulNovusRs485.isBusOnline();
      unsigned long rx_total = paulNovusRs485.getFramesRx();
      unsigned long rx_dropped = 0;
      unsigned long bus_off = 0;
      bool listen_only = true;
#else
      const comfoair::ComfoTelemetry& t = ::comfo ? ::comfo->getTelemetry() : kEmptyTelemetry;
      bool bus_online = (::comfo && ::comfo->isCanOnline());
      unsigned long rx_total = ::comfo ? ::comfo->getCanRxTotal() : 0;
      unsigned long rx_dropped = ::comfo ? ::comfo->getCanRxDropped() : 0;
      unsigned long bus_off = ::comfo ? ::comfo->getCanBusOffCount() : 0;
      bool listen_only = getAppConfig().can_listen_only;
#endif
      char sSpeed[12], sExtT[12], sOutT[12], sSupT[12], sExhT[12];
      char sExtH[12], sOutH[12], sSupH[12], sExhH[12];
      char sSupF[12], sExhF[12], sPwr[12], sTgt[12], sByp[12], sFilt[12], sEff[12];
      char json[768];
      snprintf(json, sizeof(json),
               "{\"can_online\":%s,\"can_frames\":%lu,\"can_dropped\":%lu,\"can_bus_off\":%lu,"
               "\"can_listen_only\":%s,\"mqtt_connected\":%s,\"wifi_rssi\":%d,\"uptime\":%lu,"
               "\"fan_speed\":\"%s\",\"extract_temp\":\"%s\",\"outdoor_temp\":\"%s\","
               "\"supply_temp\":\"%s\",\"exhaust_temp\":\"%s\","
               "\"extract_hum\":\"%s\",\"outdoor_hum\":\"%s\","
               "\"supply_hum\":\"%s\",\"exhaust_hum\":\"%s\","
               "\"supply_flow\":\"%s\",\"exhaust_flow\":\"%s\",\"power_w\":\"%s\",\"target_temp\":\"%s\","
               "\"operating_mode\":\"%s\",\"bypass_mode\":\"%s\",\"temp_profile\":\"%s\","
               "\"bypass\":\"%s\",\"filter_days\":\"%s\",\"heat_eff\":\"%s\",\"alerts\":%s}",
               bus_online ? "true" : "false",
               rx_total,
               rx_dropped,
               bus_off,
               listen_only ? "true" : "false",
               (::mqtt && ::mqtt->isConnected()) ? "true" : "false",
               (int)WiFi.RSSI(),
               millis() / 1000UL,
               fmtInt(t.has_fan_speed, t.fan_speed, sSpeed, sizeof(sSpeed)),
               fmtFloat(t.has_extract_temp, t.extract_temp, 1, sExtT, sizeof(sExtT)),
               fmtFloat(t.has_outdoor_temp, t.outdoor_temp, 1, sOutT, sizeof(sOutT)),
               fmtFloat(t.has_supply_temp, t.supply_temp, 1, sSupT, sizeof(sSupT)),
               fmtFloat(t.has_exhaust_temp, t.exhaust_temp, 1, sExhT, sizeof(sExhT)),
               fmtInt(t.has_extract_hum, (int)t.extract_hum, sExtH, sizeof(sExtH)),
               fmtInt(t.has_outdoor_hum, (int)t.outdoor_hum, sOutH, sizeof(sOutH)),
               fmtInt(t.has_supply_hum, (int)t.supply_hum, sSupH, sizeof(sSupH)),
               fmtInt(t.has_exhaust_hum, (int)t.exhaust_hum, sExhH, sizeof(sExhH)),
               fmtInt(t.has_supply_flow, t.supply_flow, sSupF, sizeof(sSupF)),
               fmtInt(t.has_exhaust_flow, t.exhaust_flow, sExhF, sizeof(sExhF)),
               fmtInt(t.has_power_w, t.power_w, sPwr, sizeof(sPwr)),
               fmtFloat(t.has_target_temp, t.target_temp, 1, sTgt, sizeof(sTgt)),
               t.operating_mode,
               t.bypass_mode,
               t.temp_profile,
               fmtInt(t.has_bypass, t.bypass_state, sByp, sizeof(sByp)),
               fmtInt(t.has_filter, t.filter_days, sFilt, sizeof(sFilt)),
               fmtFloat(t.has_efficiency, t.heat_recovery_eff, 0, sEff, sizeof(sEff)),
               alertsJson);
      server.send(200, "application/json", json);
    });

    // MVHR CAN command endpoint (allowlisted commands only)
    server.on("/cmd", HTTP_POST, []() {
      if (!checkAuth()) return;
      if (!server.hasArg("cmd")) {
        server.send(400, "text/plain", "Missing cmd");
        return;
      }
      String cmd = server.arg("cmd");
      if (cmd == "refresh") {
        if (::comfo) ::comfo->refreshSlowData();
        server.send(200, "text/plain", "OK");
        return;
      }
#if defined(USE_PAUL_NOVUS_RS485) && USE_PAUL_NOVUS_RS485
      server.send(403, "text/plain", "Read-only RS485 mode");
      return;
#else
      if (!::comfo || getAppConfig().can_listen_only) {
        server.send(403, "text/plain", "CAN Listen-Only");
        return;
      }
      static const char* kAllowedCmds[] = {
        "ventilation_level_0", "ventilation_level_1", "ventilation_level_2", "ventilation_level_3",
        "auto", "manual",
        "ventilation_boost_10m", "ventilation_boost_30m", "ventilation_boost_stop",
        "bypass_auto", "bypass_activate_1h", "bypass_deactivate_1h",
        "temp_profile_normal", "temp_profile_cool", "temp_profile_warm"
      };
      bool allowed = false;
      for (size_t i = 0; i < sizeof(kAllowedCmds) / sizeof(kAllowedCmds[0]); i++) {
        if (strcmp(cmd.c_str(), kAllowedCmds[i]) == 0) {
          allowed = true;
          break;
        }
      }
      if (!allowed) {
        server.send(400, "text/plain", "Invalid cmd");
        return;
      }
      bool ok = ::comfo->sendCommand(cmd.c_str());
      server.send(ok ? 200 : 500, "text/plain", ok ? "OK" : "CAN TX failed");
#endif
    });

    // Runtime configuration GET (never exposes mqtt_pass)
    server.on("/config", HTTP_GET, []() {
      if (!checkAuth()) return;
      AppConfig& c = getAppConfig();
      char json[256];
      snprintf(json, sizeof(json),
               "{\"mqtt_host\":\"%s\",\"mqtt_port\":%u,\"mqtt_user\":\"%s\",\"can_tx_gpio\":%d,\"can_rx_gpio\":%d,\"can_listen_only\":%s,\"led_enabled\":%s}",
               c.mqtt_host, (unsigned)c.mqtt_port, c.mqtt_user, (int)c.can_tx_gpio, (int)c.can_rx_gpio,
               c.can_listen_only ? "true" : "false", c.led_enabled ? "true" : "false");
      server.send(200, "application/json", json);
    });

    // Runtime configuration POST (saved to NVS via AppConfig)
    server.on("/config", HTTP_POST, []() {
      if (!checkAuth()) return;
      AppConfig& c = getAppConfig();
      if (server.hasArg("mqtt_host")) {
        String host = server.arg("mqtt_host");
        if (host.length() == 0 || !isValidConfigString(host.c_str())) {
          server.send(400, "text/plain", "Invalid mqtt_host");
          return;
        }
        strncpy(c.mqtt_host, host.c_str(), sizeof(c.mqtt_host) - 1);
        c.mqtt_host[sizeof(c.mqtt_host) - 1] = '\0';
      }
      if (server.hasArg("mqtt_port")) {
        int port = 0;
        if (!parseStrictInt(server.arg("mqtt_port").c_str(), port) || !isValidPort(port)) {
          server.send(400, "text/plain", "Invalid mqtt_port");
          return;
        }
        c.mqtt_port = (uint16_t)port;
      }
      if (server.hasArg("mqtt_user")) {
        String user = server.arg("mqtt_user");
        if (!isValidConfigString(user.c_str())) {
          server.send(400, "text/plain", "Invalid mqtt_user");
          return;
        }
        strncpy(c.mqtt_user, user.c_str(), sizeof(c.mqtt_user) - 1);
        c.mqtt_user[sizeof(c.mqtt_user) - 1] = '\0';
      }
      if (server.hasArg("mqtt_pass") && server.arg("mqtt_pass").length() > 0) {
        strncpy(c.mqtt_pass, server.arg("mqtt_pass").c_str(), sizeof(c.mqtt_pass) - 1);
        c.mqtt_pass[sizeof(c.mqtt_pass) - 1] = '\0';
      }
      int new_tx = c.can_tx_gpio;
      int new_rx = c.can_rx_gpio;
      if (server.hasArg("can_tx_gpio") && !parseStrictInt(server.arg("can_tx_gpio").c_str(), new_tx)) {
        server.send(400, "text/plain", "Invalid can_tx_gpio");
        return;
      }
      if (server.hasArg("can_rx_gpio") && !parseStrictInt(server.arg("can_rx_gpio").c_str(), new_rx)) {
        server.send(400, "text/plain", "Invalid can_rx_gpio");
        return;
      }
      if (!isValidCanPins(new_tx, new_rx)) {
        server.send(400, "text/plain", "Invalid CAN GPIO pins");
        return;
      }
      c.can_tx_gpio = (int8_t)new_tx;
      c.can_rx_gpio = (int8_t)new_rx;
      if (server.hasArg("can_listen_only")) {
        String lo = server.arg("can_listen_only");
        c.can_listen_only = (lo == "1" || lo == "true" || lo == "on");
      }
      if (server.hasArg("led_enabled")) {
        String le = server.arg("led_enabled");
        c.led_enabled = (le == "1" || le == "true" || le == "on");
      }
      saveAppConfig();
      server.send(200, "text/plain", "OK");
    });

#if defined(MATTER_ENABLED) && MATTER_ENABLED
    // Matter pairing info JSON
    server.on("/matter/info", HTTP_GET, []() {
      if (!checkAuth()) return;
      String qrUrl = Matter.getOnboardingQRCodeUrl();
      int dataIdx = qrUrl.indexOf("data=");
      String payload = (dataIdx >= 0) ? qrUrl.substring(dataIdx + 5) : qrUrl;
      String code = Matter.getManualPairingCode();
      chip::DeviceLayer::PlatformMgr().LockChipStack();
      bool winOpen = chip::Server::GetInstance().GetCommissioningWindowManager().IsCommissioningWindowOpen();
      chip::DeviceLayer::PlatformMgr().UnlockChipStack();
      char json[360];
      snprintf(json, sizeof(json),
               "{\"commissioned\":%s,\"window_open\":%s,\"manual_code\":\"%s\",\"qr_payload\":\"%s\"}",
               Matter.isDeviceCommissioned() ? "true" : "false",
               winOpen ? "true" : "false",
               code.c_str(), payload.c_str());
      server.send(200, "application/json", json);
    });

    // Open Matter commissioning window for 5 minutes (BLE + DNS-SD or DNS-SD only if commissioned)
    server.on("/matter/pair", HTTP_POST, []() {
      if (!checkAuth()) return;
      bool commissioned = Matter.isDeviceCommissioned();
      chip::DeviceLayer::PlatformMgr().LockChipStack();
      auto &mgr = chip::Server::GetInstance().GetCommissioningWindowManager();
      bool alreadyOpen = mgr.IsCommissioningWindowOpen();
      CHIP_ERROR err = CHIP_NO_ERROR;
      if (!alreadyOpen) {
        auto adv = commissioned
                     ? chip::CommissioningWindowAdvertisement::kDnssdOnly
                     : chip::CommissioningWindowAdvertisement::kAllSupported;
        err = mgr.OpenBasicCommissioningWindow(chip::System::Clock::Seconds16(300), adv);
      }
      chip::DeviceLayer::PlatformMgr().UnlockChipStack();
      if (alreadyOpen) {
        server.send(200, "text/plain", "Already open");
        return;
      }
      if (err == CHIP_NO_ERROR) {
        Serial.println("Matter: Commissioning window opened via web UI (300s)");
        server.send(200, "text/plain", "OK");
      } else {
        Serial.printf("Matter: Failed to open commissioning window (err=%ld)\n", (long)err.AsInteger());
        server.send(500, "text/plain", "Failed");
      }
    });

    // Local offline SVG QR code generation for Matter onboarding payload
    server.on("/matter/qrcode.svg", HTTP_GET, []() {
      if (!checkAuth()) return;
      String qrUrl = Matter.getOnboardingQRCodeUrl();
      int dataIdx = qrUrl.indexOf("data=");
      String payload = (dataIdx >= 0) ? qrUrl.substring(dataIdx + 5) : qrUrl;

      QRCode qrcode;
      uint8_t qrcodeData[qrcode_getBufferSize(3)];
      if (qrcode_initText(&qrcode, qrcodeData, 3, ECC_LOW, payload.c_str()) != 0) {
        server.send(500, "text/plain", "QR generation failed");
        return;
      }

      const int scale = 6;
      const int quiet = 2;
      const int dim = (qrcode.size + quiet * 2) * scale;
      char hdr[160];
      snprintf(hdr, sizeof(hdr),
               "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 %d %d' shape-rendering='crispEdges'>"
               "<rect width='100%%' height='100%%' fill='#fff'/>",
               dim, dim);

      server.setContentLength(CONTENT_LENGTH_UNKNOWN);
      server.send(200, "image/svg+xml", "");
      server.sendContent(hdr);

      for (uint8_t y = 0; y < qrcode.size; y++) {
        char row[1024];
        size_t pos = 0;
        for (uint8_t x = 0; x < qrcode.size; x++) {
          if (qrcode_getModule(&qrcode, x, y)) {
            int n = snprintf(row + pos, sizeof(row) - pos,
                             "<rect x='%d' y='%d' width='%d' height='%d' fill='#000'/>",
                             (x + quiet) * scale, (y + quiet) * scale, scale, scale);
            if (n < 0 || (size_t)n >= sizeof(row) - pos) {
              server.sendContent(row);
              pos = 0;
              n = snprintf(row, sizeof(row),
                           "<rect x='%d' y='%d' width='%d' height='%d' fill='#000'/>",
                           (x + quiet) * scale, (y + quiet) * scale, scale, scale);
            }
            pos += (size_t)n;
          }
        }
        if (pos > 0) server.sendContent(row);
      }
      server.sendContent("</svg>");
      server.sendContent("");
    });

    // Decommission / reset Matter pairing
    server.on("/matter/reset", HTTP_POST, []() {
      if (!checkAuth()) return;
      server.send(200, "text/plain", "Matter reset");
      delay(200);
      Matter.decommission();
    });
#endif
    
#ifndef NO_OTA
    /*handling uploading firmware file */
    server.on("/update", HTTP_POST, []() {
      if (!checkAuth()) return;
      bool ok = ota_update_started && !Update.hasError();
      server.sendHeader("Connection", "close");
      server.send(ok ? 200 : 500, "text/plain", ok ? "OK" : "FAIL");
      if (ok) {
        delay(200);
        ESP.restart();
      }
    }, []() {
      HTTPUpload& upload = server.upload();
      if (upload.status == UPLOAD_FILE_START) {
        ota_upload_authorized = server.authenticate(OTA_USER, OTA_PASS);
        ota_update_started = false;
        if (!ota_upload_authorized) {
          Serial.println("OTA: Unauthorized upload attempt");
          return;
        }
        Serial.printf("Update: %s\n", upload.filename.c_str());
        if (Update.begin(UPDATE_SIZE_UNKNOWN)) {
          ota_update_started = true;
        } else {
          Update.printError(Serial);
        }
      } else if (upload.status == UPLOAD_FILE_WRITE) {
        if (ota_upload_authorized && ota_update_started && !Update.hasError()) {
          if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
            Update.printError(Serial);
          }
        }
      } else if (upload.status == UPLOAD_FILE_END) {
        if (ota_upload_authorized && ota_update_started) {
          if (Update.end(true)) {
            Serial.printf("Update Success: %u\nRebooting...\n", upload.totalSize);
          } else {
            Update.printError(Serial);
          }
        }
      }
    });
#endif
    server.begin();
  }

  void OTA::loop() {
    server.handleClient();
  }
}