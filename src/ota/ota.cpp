#include "ota.h"
#include "../secrets.h"
#include <WiFi.h>
#include <WiFiClient.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Update.h>
#include <time.h>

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
"<style>"
"body { font-family: Arial; margin: 20px; }"
"#logs { background: #000; color: #0f0; padding: 10px; height: 400px; overflow-y: scroll; font-family: monospace; font-size: 12px; white-space: pre-wrap; }"
"button { margin: 10px 5px; padding: 10px 20px; font-size: 14px; }"
".restart-btn { background-color: #ff6b6b; color: white; border: none; cursor: pointer; }"
".restart-btn:hover { background-color: #ff5252; }"
"</style>"
"<h1>ComfoAir ESP32 - OTA Update & Debug</h1>"
"<h2>Serial Logs (Last 300 messages)</h2>"
"<div id='logs'>Loading logs...</div>"
"<button onclick='refreshLogs()'>Refresh Logs</button>"
"<button onclick='clearLogs()'>Clear Display</button>"
"<button onclick='autoRefresh()' id='autoBtn'>Auto-Refresh: OFF</button>"
"<button class='restart-btn' onclick='restartDevice()'>Restart Device</button>"
"<h2>Firmware Update</h2>"
"<form method='POST' action='/update' enctype='multipart/form-data' id='upload_form'>"
"<input type='file' name='update' id='file_input'>"
"<input type='submit' value='Update Firmware'>"
"</form>"
"<div id='prg'>progress: 0%</div>"
"<script>"
"var autoRefreshInterval = null;"
"function refreshLogs() {"
"  fetch('/logs').then(function(r){ return r.text(); }).then(function(data) {"
"    var el = document.getElementById('logs');"
"    el.textContent = data;"
"    el.scrollTop = el.scrollHeight;"
"  });"
"}"
"function clearLogs() { document.getElementById('logs').textContent = ''; }"
"function autoRefresh() {"
"  var btn = document.getElementById('autoBtn');"
"  if (autoRefreshInterval) {"
"    clearInterval(autoRefreshInterval);"
"    autoRefreshInterval = null;"
"    btn.textContent = 'Auto-Refresh: OFF';"
"  } else {"
"    autoRefreshInterval = setInterval(refreshLogs, 1000);"
"    btn.textContent = 'Auto-Refresh: ON';"
"    refreshLogs();"
"  }"
"}"
"function restartDevice() {"
"  if (confirm('Are you sure you want to restart the device?')) {"
"    fetch('/restart', { method: 'POST' }).then(function() {"
"      alert('Device is restarting... Page will reload in 10 seconds.');"
"      setTimeout(function() { location.reload(); }, 10000);"
"    });"
"  }"
"}"
"refreshLogs();"
"document.getElementById('upload_form').addEventListener('submit', function(e) {"
"  e.preventDefault();"
"  var fileInput = document.getElementById('file_input');"
"  if (!fileInput.files.length) return;"
"  var data = new FormData();"
"  data.append('update', fileInput.files[0]);"
"  var xhr = new XMLHttpRequest();"
"  xhr.open('POST', '/update', true);"
"  xhr.upload.addEventListener('progress', function(evt) {"
"    if (evt.lengthComputable) {"
"      document.getElementById('prg').textContent = 'progress: ' + Math.round((evt.loaded / evt.total) * 100) + '%';"
"    }"
"  });"
"  xhr.onload = function() {"
"    document.getElementById('prg').textContent = 'status: ' + xhr.responseText;"
"  };"
"  xhr.send(data);"
"});"
"</script>";
  WebServer server(80);
  static bool ota_upload_authorized = false;
  static bool ota_update_started = false;

  static bool checkAuth() {
    if (!server.authenticate(OTA_USER, OTA_PASS)) {
      server.requestAuthentication();
      return false;
    }
    return true;
  }

  void OTA::setup() {
    /*use mdns for host name resolution*/
    if (!MDNS.begin("comfoesp32")) { //http://esp32.local
      Serial.println("Error setting up MDNS responder!");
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
    server.begin();
  }

  void OTA::loop() {
    server.handleClient();
  }
}