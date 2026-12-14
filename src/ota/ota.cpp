#include "ota.h"
#include "../secrets.h"
#include "../config/app_config.h"
#include <WiFi.h>
#include <WiFiClient.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#ifndef NO_OTA
#include <Update.h>
#endif
#include <time.h>
#if defined(MATTER_ENABLED) && MATTER_ENABLED
#include <Matter.h>
#include <qrcode.h>
#endif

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

const char* serverIndex =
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
"#logs{background:#030c14;border:1px solid var(--border);color:#7ef2a6;padding:12px;height:300px;overflow-y:auto;border-radius:10px;font-family:ui-monospace,Consolas,monospace;font-size:12px;white-space:pre-wrap}"
"@media(max-width:520px){.row2{grid-template-columns:1fr}header{padding:14px 16px}}"
"</style></head><body>"
"<header><div class='brand'><div class='logo'>CS</div><div><h1>ComfoSense-Touch</h1><small>Passerelle CAN &middot; MQTT &middot; Matter</small></div></div>"
"<div class='badges'><span class='badge ok' id='hdr_srv'>Serveur OK</span><span class='badge' id='hdr_matter'>Matter: -</span></div></header>"
"<main>"
"<section class='card'><h2>Configuration MQTT &amp; CAN</h2>"
"<form id='cfg_form'>"
"<div class='row2'><div class='field'><label>Serveur MQTT (IP / Host)</label><input type='text' id='mqtt_host' name='mqtt_host'></div>"
"<div class='field'><label>Port MQTT</label><input type='number' id='mqtt_port' name='mqtt_port' min='1' max='65535'></div></div>"
"<div class='row2'><div class='field'><label>Utilisateur MQTT</label><input type='text' id='mqtt_user' name='mqtt_user'></div>"
"<div class='field'><label>Mot de passe MQTT</label><input type='password' id='mqtt_pass' name='mqtt_pass' placeholder='Laisser vide = inchange'></div></div>"
"<div class='row2'><div class='field'><label>CAN TX GPIO</label><input type='number' id='can_tx_gpio' name='can_tx_gpio' min='0' max='48'></div>"
"<div class='field'><label>CAN RX GPIO</label><input type='number' id='can_rx_gpio' name='can_rx_gpio' min='0' max='48'></div></div>"
"<div class='actions'><button type='submit' class='btn-primary'>Enregistrer</button>"
"<button type='button' class='btn-sec' onclick='restartDevice()'>Redemarrer</button>"
"<span class='status' id='cfg_status'></span></div></form></section>"
"<section class='card' id='matter_sec' style='display:none'><h2>Appairage Matter</h2>"
"<div class='matter-wrap'>"
"<span class='badge warn' id='m_status'>...</span>"
"<div class='qr-frame'><img id='m_qr' alt='QR Code Matter' width='200' height='200'></div>"
"<div><div style='font-size:12px;color:var(--muted);margin-bottom:4px'>Code de configuration manuel</div>"
"<div class='code-box' id='m_code'>-</div></div>"
"<div class='actions'><button class='btn-sec' onclick='loadMatter()'>Actualiser</button>"
"<button class='btn-danger' onclick='resetMatter()'>Reinitialiser Matter</button></div>"
"</div></section>"
#ifndef NO_OTA
"<section class='card'><h2>Mise a jour Firmware (OTA)</h2>"
"<form method='POST' action='/update' enctype='multipart/form-data' id='upload_form'>"
"<input type='file' name='update' id='file_input' accept='.bin'>"
"<div class='actions'><input type='submit' class='btn-primary' value='Installer le firmware'>"
"<span class='status' id='prg'>En attente</span></div>"
"<div class='pbar'><div class='pfill' id='pfill'></div></div></form>"
"<hr style='border:none;border-top:1px solid var(--border);margin:18px 0'>"
"<div class='actions'><button class='btn-danger' onclick='restartDevice()'>Redemarrer l appareil</button></div></section>"
#else
"<section class='card'><h2>Systeme</h2>"
"<p class='status'>Mise a jour OTA desactivee sur ce modele (flash 4 Mo).</p>"
"<div class='actions'><button class='btn-danger' onclick='restartDevice()'>Redemarrer l appareil</button></div></section>"
#endif
"<section class='card wide'><h2>Journaux serie <span class='status'>300 derniers messages</span></h2>"
"<div id='logs'>Chargement...</div>"
"<div class='actions'><button class='btn-primary' onclick='refreshLogs()'>Rafraichir</button>"
"<button class='btn-sec' onclick='autoRefresh()' id='autoBtn'>Auto-Refresh: OFF</button>"
"<button class='btn-sec' onclick='clearLogs()'>Effacer</button></div></section>"
"</main><script>"
"var autoRefreshInterval=null;"
"function loadConfig(){fetch('/config').then(function(r){return r.json()}).then(function(c){"
"document.getElementById('mqtt_host').value=c.mqtt_host||'';"
"document.getElementById('mqtt_port').value=c.mqtt_port||1883;"
"document.getElementById('mqtt_user').value=c.mqtt_user||'';"
"document.getElementById('can_tx_gpio').value=c.can_tx_gpio;"
"document.getElementById('can_rx_gpio').value=c.can_rx_gpio;})}"
"document.getElementById('cfg_form').addEventListener('submit',function(e){e.preventDefault();"
"var body=new URLSearchParams(new FormData(this));"
"fetch('/config',{method:'POST',body:body}).then(function(r){return r.text()}).then(function(t){"
"document.getElementById('cfg_status').textContent=t+' - redemarrer pour appliquer';})});"
"function loadMatter(){fetch('/matter/info').then(function(r){if(!r.ok)return null;return r.json()}).then(function(m){"
"if(!m)return;document.getElementById('matter_sec').style.display='block';"
"var st=document.getElementById('m_status'),hb=document.getElementById('hdr_matter');"
"st.textContent=m.commissioned?'Commissionne':'En attente d appairage';"
"st.className='badge '+(m.commissioned?'ok':'warn');"
"hb.textContent=m.commissioned?'Matter OK':'Matter: Appairage';hb.className='badge '+(m.commissioned?'ok':'warn');"
"document.getElementById('m_code').textContent=m.manual_code||'-';"
"document.getElementById('m_qr').src='/matter/qrcode.svg?t='+Date.now();}).catch(function(){})}"
"function resetMatter(){if(confirm('Reinitialiser l appairage Matter ?')){"
"fetch('/matter/reset',{method:'POST'}).then(function(){setTimeout(loadMatter,800)})}}"
"function refreshLogs(){fetch('/logs').then(function(r){return r.text()}).then(function(d){"
"var el=document.getElementById('logs');el.textContent=d;el.scrollTop=el.scrollHeight})}"
"function clearLogs(){document.getElementById('logs').textContent=''}"
"function autoRefresh(){var b=document.getElementById('autoBtn');"
"if(autoRefreshInterval){clearInterval(autoRefreshInterval);autoRefreshInterval=null;b.textContent='Auto-Refresh: OFF'}"
"else{autoRefreshInterval=setInterval(refreshLogs,1000);b.textContent='Auto-Refresh: ON';refreshLogs()}}"
"function restartDevice(){if(confirm('Redemarrer l appareil ?')){"
"fetch('/restart',{method:'POST'}).then(function(){alert('Redemarrage en cours...');setTimeout(function(){location.reload()},8000)})}}"
#ifndef NO_OTA
"document.getElementById('upload_form').addEventListener('submit',function(e){e.preventDefault();"
"var f=document.getElementById('file_input');if(!f.files.length)return;"
"var d=new FormData();d.append('update',f.files[0]);var x=new XMLHttpRequest();x.open('POST','/update',true);"
"x.upload.addEventListener('progress',function(ev){if(ev.lengthComputable){var p=Math.round(ev.loaded/ev.total*100);"
"document.getElementById('prg').textContent=p+'%';document.getElementById('pfill').style.width=p+'%'}});"
"x.onload=function(){document.getElementById('prg').textContent='Statut: '+x.responseText};x.send(d)});"
#endif
"loadConfig();loadMatter();refreshLogs();</script></body></html>";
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
    return true;
  }

  void OTA::setup() {
    if (strcmp(OTA_PASS, "comfoair") == 0) {
      Serial.println("WARNING: Default OTA_PASS in use — change it in secrets.h!");
    }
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

    // Runtime configuration GET (never exposes mqtt_pass)
    server.on("/config", HTTP_GET, []() {
      if (!checkAuth()) return;
      AppConfig& c = getAppConfig();
      char json[256];
      snprintf(json, sizeof(json),
               "{\"mqtt_host\":\"%s\",\"mqtt_port\":%u,\"mqtt_user\":\"%s\",\"can_tx_gpio\":%d,\"can_rx_gpio\":%d}",
               c.mqtt_host, (unsigned)c.mqtt_port, c.mqtt_user, (int)c.can_tx_gpio, (int)c.can_rx_gpio);
      server.send(200, "application/json", json);
    });

    // Runtime configuration POST (saved to NVS via AppConfig)
    server.on("/config", HTTP_POST, []() {
      if (!checkAuth()) return;
      AppConfig& c = getAppConfig();
      if (server.hasArg("mqtt_host")) {
        String host = server.arg("mqtt_host");
        if (host.indexOf('"') >= 0 || host.indexOf('\\') >= 0) {
          server.send(400, "text/plain", "Invalid mqtt_host");
          return;
        }
        strncpy(c.mqtt_host, host.c_str(), sizeof(c.mqtt_host) - 1);
        c.mqtt_host[sizeof(c.mqtt_host) - 1] = '\0';
      }
      if (server.hasArg("mqtt_port")) {
        int port = server.arg("mqtt_port").toInt();
        if (port <= 0 || port > 65535) {
          server.send(400, "text/plain", "Invalid mqtt_port");
          return;
        }
        c.mqtt_port = (uint16_t)port;
      }
      if (server.hasArg("mqtt_user")) {
        String user = server.arg("mqtt_user");
        if (user.indexOf('"') >= 0 || user.indexOf('\\') >= 0) {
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
      int new_tx = server.hasArg("can_tx_gpio") ? server.arg("can_tx_gpio").toInt() : c.can_tx_gpio;
      int new_rx = server.hasArg("can_rx_gpio") ? server.arg("can_rx_gpio").toInt() : c.can_rx_gpio;
      if (new_tx < 0 || new_tx > 48 || new_rx < 0 || new_rx > 48 || new_tx == new_rx) {
        server.send(400, "text/plain", "Invalid CAN GPIO pins");
        return;
      }
      c.can_tx_gpio = (int8_t)new_tx;
      c.can_rx_gpio = (int8_t)new_rx;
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
      char json[320];
      snprintf(json, sizeof(json),
               "{\"commissioned\":%s,\"manual_code\":\"%s\",\"qr_payload\":\"%s\"}",
               Matter.isDeviceCommissioned() ? "true" : "false",
               code.c_str(), payload.c_str());
      server.send(200, "application/json", json);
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
        String row;
        row.reserve(qrcode.size * 28);
        for (uint8_t x = 0; x < qrcode.size; x++) {
          if (qrcode_getModule(&qrcode, x, y)) {
            char rect[64];
            snprintf(rect, sizeof(rect), "<rect x='%d' y='%d' width='%d' height='%d' fill='#000'/>",
                     (x + quiet) * scale, (y + quiet) * scale, scale, scale);
            row += rect;
          }
        }
        if (row.length() > 0) server.sendContent(row);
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