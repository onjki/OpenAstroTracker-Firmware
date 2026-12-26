#include "../Configuration.hpp"

#if defined(ESP32) && (BOARD == BOARD_ESP32_MKS_TINYBEE)

    #include "TinyBeePortal.hpp"
    #include "TinyBeeLog.hpp"
    #include "Utility.hpp"
    #include "Mount.hpp"
    #include "MeadeCommandProcessor.hpp"

    #if (WIFI_ENABLED == 1)
        #include "WifiControl.hpp"
        #include "WifiSettings.hpp"
        #include "core/WifiSettingsRules.hpp"

        #include <ESPmDNS.h>
        #include <Update.h>
        #include <WebServer.h>
        #include <WiFi.h>
        #include <stdio.h>
        #include <string.h>

extern Mount mount;

namespace
{
WebServer g_server(80);
bool g_serverStarted        = false;
bool g_mdnsStarted          = false;
bool g_otaInProgress        = false;
bool g_otaOk                = false;
wl_status_t g_lastStatus    = WL_IDLE_STATUS;
wifi_mode_t g_lastMode      = WIFI_MODE_NULL;
unsigned long g_lastWifiLog = 0;

const char kIndexHtml[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>OAT TinyBee</title>
<style>
:root{--bg:#10141c;--card:#1a2130;--line:#2c3750;--txt:#e8eef8;--mut:#9aabc4;--acc:#6cb6ff;--ok:#5dce8a;--bad:#ff7b7b}
*{box-sizing:border-box}body{margin:0;font:15px/1.45 system-ui,sans-serif;background:var(--bg);color:var(--txt)}
header{padding:16px 18px;border-bottom:1px solid var(--line);display:flex;justify-content:space-between;gap:12px;flex-wrap:wrap}
h1{margin:0;font-size:20px}main{padding:16px;display:grid;gap:14px;max-width:1100px;margin:0 auto}
section{background:var(--card);border:1px solid var(--line);border-radius:10px;padding:14px}
h2{margin:0 0 10px;font-size:16px}label{display:block;margin:8px 0 4px;color:var(--mut)}
input,button,textarea{font:inherit}input,textarea{width:100%;padding:8px;border-radius:6px;border:1px solid var(--line);background:#0d121b;color:var(--txt)}
button{padding:8px 12px;border:0;border-radius:6px;background:var(--acc);color:#081018;font-weight:600;cursor:pointer}
.row{display:flex;gap:8px;flex-wrap:wrap}.muted{color:var(--mut)}.ok{color:var(--ok)}.bad{color:var(--bad)}
#log{height:280px;overflow:auto;background:#0b1018;border:1px solid var(--line);border-radius:6px;padding:8px;white-space:pre-wrap;font:12px/1.4 ui-monospace,monospace}
table{width:100%;border-collapse:collapse}td,th{padding:6px;border-bottom:1px solid var(--line);text-align:left}
progress{width:100%;height:14px}
</style>
</head>
<body>
<header>
  <div><h1>OpenAstroTracker TinyBee</h1><div class="muted" id="wifiLine">Connecting…</div></div>
  <div class="muted">USB serial stays on 19200 baud</div>
</header>
<main>
  <section>
    <h2>Wi-Fi</h2>
    <div id="wifiDetail" class="muted">Loading status…</div>
    <label for="ssid">Station SSID</label>
    <input id="ssid" maxlength="32" autocomplete="off">
    <label for="psk">Station password (empty for an open network)</label>
    <input id="psk" maxlength="63" type="password" autocomplete="off">
    <div class="row" style="margin-top:10px"><button onclick="stopMotion()">Stop tracking / motion</button></div>
    <div class="row" style="margin-top:10px"><button onclick="saveWifi()">Save Wi-Fi and restart</button></div>
    <p class="muted">Saved in ESP32 NVS. If the station join fails, the fallback AP <b>OAT-TinyBee</b> comes back at 192.168.4.1.</p>
  </section>
  <section>
    <h2>TMC2209 UART</h2>
    <table><thead><tr><th>Axis</th><th>GPIO</th><th>Addr</th><th>Status</th><th>RMS</th><th>IRUN</th><th>µsteps</th><th>IFCNT</th><th>DRV_STATUS</th></tr></thead>
    <tbody id="drivers"><tr><td colspan="9" class="muted">Waiting for probe…</td></tr></tbody></table>
    <div class="row" style="margin-top:10px"><button onclick="probe()">Probe UART now</button></div>
  </section>
  <section>
    <h2>Web Log / Console</h2>
    <div id="log"></div>
    <label for="cmd">Meade/OAT or diagnostic command</label>
    <div class="row"><input id="cmd" placeholder=":GVP#   or   PROBE" onkeydown="if(event.key==='Enter')sendCmd()">
    <button onclick="sendCmd()">Send</button></div>
    <pre id="reply" class="muted"></pre>
  </section>
  <section>
    <h2>Firmware Update</h2>
    <p class="muted">Upload <code>oat-mks-tinybee-uart-app.bin</code>. Stop tracking and slews first. The board reboots after a verified write.</p>
    <div class="row" style="margin-top:10px"><button onclick="stopMotion()">Stop tracking / motion</button></div>
    <input id="fw" type="file" accept=".bin">
    <div class="row" style="margin-top:10px"><button onclick="uploadFw()">Upload firmware</button></div>
    <progress id="prog" max="100" value="0"></progress>
    <div id="otaMsg" class="muted"></div>
  </section>
</main>
<script>
let logSeq=0;
const logEl=document.getElementById('log');
function $(id){return document.getElementById(id)}
async function refresh(){
  try{
    const s=await (await fetch('/api/status')).json();
    $('wifiLine').textContent=(s.mode||'')+'  '+(s.ip||'')+'  RSSI '+(s.rssi??'-')+' dBm';
    $('wifiDetail').innerHTML='Mode: <b>'+s.mode+'</b><br>IP: <b>'+(s.ip||'-')+'</b><br>SSID: '+(s.ssid||'-')+
      '<br>RSSI: '+(s.rssi??'-')+' dBm<br>mDNS: oat-tinybee.local<br>AP: OAT-TinyBee / 192.168.4.1';
    const tb=$('drivers'); tb.innerHTML='';
    (s.drivers||[]).forEach(d=>{
      const tr=document.createElement('tr');
      tr.innerHTML='<td>'+d.axis+'</td><td>'+(d.pin?('GPIO'+d.pin):'-')+'</td><td>'+d.address+'</td><td class="'+(d.detected?'ok':'bad')+'">'+(d.detected?'connected':'not detected')+
        '</td><td>'+(d.detected?d.rms+' mA':'-')+'</td><td>'+(d.detected?d.irun:'-')+'</td><td>'+(d.detected?d.microsteps:'-')+
        '</td><td>'+(d.detected?d.ifcnt:'-')+'</td><td>'+(d.detected?('0x'+Number(d.drvStatus).toString(16)):'-')+'</td>';
      tb.appendChild(tr);
    });
    if(!(s.drivers||[]).length) tb.innerHTML='<tr><td colspan="9" class="muted">UART drivers are not compiled in</td></tr>';
  }catch(e){$('wifiLine').textContent='Status unavailable'}
  try{
    const r=await (await fetch('/api/log?from='+logSeq)).json();
    if(r.text){logEl.textContent+=r.text; logEl.scrollTop=logEl.scrollHeight}
    if(typeof r.seq==='number') logSeq=r.seq;
  }catch(e){}
}
async function sendCmd(){
  const cmd=$('cmd').value.trim(); if(!cmd) return;
  const body=new URLSearchParams({cmd});
  const r=await fetch('/api/cmd',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body});
  $('reply').textContent=await r.text();
  $('cmd').value='';
  refresh();
}
async function probe(){
  $('reply').textContent=await (await fetch('/api/probe',{method:'POST'})).text();
  refresh();
}
async function stopMotion(){
  let text='';
  for (const cmd of [':MT0#', ':Q#']) {
    const body=new URLSearchParams({cmd});
    const r=await fetch('/api/cmd',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body});
    text+=(await r.text())+'\n';
  }
  $('reply').textContent=text.trim();
  refresh();
}
async function saveWifi(){
  const body=new URLSearchParams({ssid:$('ssid').value,key:$('psk').value});
  const r=await fetch('/api/wifi',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body});
  alert(await r.text());
}
function uploadFw(){
  const f=$('fw').files[0]; if(!f){$('otaMsg').textContent='Choose a .bin file first'; return}
  const xhr=new XMLHttpRequest();
  xhr.open('POST','/update');
  xhr.upload.onprogress=e=>{if(e.lengthComputable)$('prog').value=Math.round(e.loaded*100/e.total)};
  xhr.onload=()=>{$('otaMsg').textContent=xhr.responseText||('HTTP '+xhr.status)};
  xhr.onerror=()=>{$('otaMsg').textContent='Upload failed'};
  const fd=new FormData(); fd.append('firmware',f,f.name);
  $('otaMsg').textContent='Uploading…';
  xhr.send(fd);
}
refresh(); setInterval(refresh,1000);
</script>
</body>
</html>
)HTML";

void jsonEscape(const char *in, char *out, size_t outSize)
{
    size_t used = 0;
    if (outSize == 0)
    {
        return;
    }
    for (; in != nullptr && *in != '\0' && used + 2 < outSize; ++in)
    {
        const char c = *in;
        if (c == '"' || c == '\\')
        {
            if (used + 3 >= outSize)
            {
                break;
            }
            out[used++] = '\\';
            out[used++] = c;
        }
        else if (static_cast<unsigned char>(c) < 0x20)
        {
            out[used++] = ' ';
        }
        else
        {
            out[used++] = c;
        }
    }
    out[used] = '\0';
}

const char *wifiModeLabel()
{
    const wifi_mode_t mode = WiFi.getMode();
    if (mode == WIFI_AP || mode == WIFI_AP_STA)
    {
        return WiFi.status() == WL_CONNECTED ? "STA+AP" : "AP";
    }
    if (WiFi.status() == WL_CONNECTED)
    {
        return "STA";
    }
    if (mode == WIFI_STA)
    {
        return "STA connecting";
    }
    return "off";
}

String currentIp()
{
    if (WiFi.status() == WL_CONNECTED)
    {
        return WiFi.localIP().toString();
    }
    const wifi_mode_t mode = WiFi.getMode();
    if (mode == WIFI_AP || mode == WIFI_AP_STA)
    {
        return WiFi.softAPIP().toString();
    }
    return String("");
}

void startMdnsIfNeeded()
{
    if (g_mdnsStarted)
    {
        return;
    }
    if (WiFi.status() != WL_CONNECTED && WiFi.getMode() != WIFI_AP && WiFi.getMode() != WIFI_AP_STA)
    {
        return;
    }
    if (MDNS.begin("oat-tinybee"))
    {
        MDNS.addService("http", "tcp", 80);
        g_mdnsStarted = true;
        tinyBeeLog("mDNS: oat-tinybee.local");
    }
}

void handleRoot()
{
    g_server.send_P(200, "text/html", kIndexHtml);
}

void handleStatus()
{
    char ssidEsc[80];
    jsonEscape(WiFi.SSID().c_str(), ssidEsc, sizeof(ssidEsc));
    String json = "{";
    json += "\"mode\":\"";
    json += wifiModeLabel();
    json += "\",\"ip\":\"";
    json += currentIp();
    json += "\",\"ssid\":\"";
    json += ssidEsc;
    json += "\",\"rssi\":";
    json += String(WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0);
    json += ",\"hostname\":\"OAT-TinyBee\",\"mdns\":\"oat-tinybee.local\",\"drivers\":";
        #if RA_DRIVER_TYPE == DRIVER_TYPE_TMC2209_UART || DEC_DRIVER_TYPE == DRIVER_TYPE_TMC2209_UART                                      \
            || AZ_DRIVER_TYPE == DRIVER_TYPE_TMC2209_UART || ALT_DRIVER_TYPE == DRIVER_TYPE_TMC2209_UART                                   \
            || FOCUS_DRIVER_TYPE == DRIVER_TYPE_TMC2209_UART
    json += mount.uartDriversJson();
        #else
    json += "[]";
        #endif
    json += "}";
    g_server.send(200, "application/json", json);
}

void handleLog()
{
    uint32_t fromSeq = 0;
    if (g_server.hasArg("from"))
    {
        fromSeq = static_cast<uint32_t>(g_server.arg("from").toInt());
    }
    char text[1800];
    const uint32_t newest = tinyBeeLogCopySince(fromSeq, text, sizeof(text));
    String json           = "{\"seq\":";
    json += String(newest);
    json += ",\"text\":\"";
    for (char *p = text; *p != '\0'; ++p)
    {
        const char c = *p;
        if (c == '"' || c == '\\')
        {
            json += '\\';
            json += c;
        }
        else if (c == '\n')
        {
            json += "\\n";
        }
        else if (static_cast<unsigned char>(c) < 0x20)
        {
            json += ' ';
        }
        else
        {
            json += c;
        }
    }
    json += "\"}";
    g_server.send(200, "application/json", json);
}

void handleCmd()
{
    String cmd = g_server.arg("cmd");
    cmd.trim();
    if (cmd.length() == 0)
    {
        g_server.send(400, "text/plain", "Empty command");
        return;
    }
    if (cmd.equalsIgnoreCase("PROBE"))
    {
        #if RA_DRIVER_TYPE == DRIVER_TYPE_TMC2209_UART || DEC_DRIVER_TYPE == DRIVER_TYPE_TMC2209_UART                                      \
            || AZ_DRIVER_TYPE == DRIVER_TYPE_TMC2209_UART || ALT_DRIVER_TYPE == DRIVER_TYPE_TMC2209_UART                                   \
            || FOCUS_DRIVER_TYPE == DRIVER_TYPE_TMC2209_UART
        mount.probeUartDrivers(false);
        g_server.send(200, "text/plain", "UART probe finished. See the log.");
        #else
        g_server.send(200, "text/plain", "UART drivers are not compiled in.");
        #endif
        return;
    }
    if (cmd[0] != ':')
    {
        cmd = ":" + cmd;
    }
    if (!cmd.endsWith("#"))
    {
        cmd += "#";
    }
    tinyBeeLogf("Web cmd %s", oat::core::wifi::isSecretCommand(cmd.c_str()) ? "<Wi-Fi key command>" : cmd.c_str());
    const char *reply = MeadeCommandProcessor::instance()->processCommand(cmd);
    g_server.send(200, "text/plain", reply != nullptr ? reply : "");
}

void handleProbe()
{
        #if RA_DRIVER_TYPE == DRIVER_TYPE_TMC2209_UART || DEC_DRIVER_TYPE == DRIVER_TYPE_TMC2209_UART                                      \
            || AZ_DRIVER_TYPE == DRIVER_TYPE_TMC2209_UART || ALT_DRIVER_TYPE == DRIVER_TYPE_TMC2209_UART                                   \
            || FOCUS_DRIVER_TYPE == DRIVER_TYPE_TMC2209_UART
    mount.probeUartDrivers(false);
    g_server.send(200, "text/plain", "UART probe finished. See the log.");
        #else
    g_server.send(200, "text/plain", "UART drivers are not compiled in.");
        #endif
}

void handleWifi()
{
    const String ssid = g_server.arg("ssid");
    const String key  = g_server.arg("key");
    if (!oat::core::wifi::isValidSsid(ssid.c_str()))
    {
        g_server.send(400, "text/plain", "SSID must be 1-32 characters.");
        return;
    }
    if (!oat::core::wifi::isValidStationKey(key.c_str()))
    {
        g_server.send(400, "text/plain", "Station password must be empty or 8-63 characters.");
        return;
    }

    wifiSettings.staging().reset();
    wifiSettings.staging().stageMode(WIFI_MODE_ATTEMPT_INFRASTRUCTURE_FAIL_TO_AP);
    wifiSettings.staging().stageNetwork(0, oat::core::wifi::WifiField::StationSsid, ssid.c_str());
    wifiSettings.staging().stageNetwork(0, oat::core::wifi::WifiField::StationKey, key.c_str());
    if (!wifiSettings.apply())
    {
        g_server.send(400, "text/plain", "Could not save Wi-Fi settings. Stop any motion and try again.");
        return;
    }
    tinyBeeLog("Wi-Fi credentials saved to NVS; restarting when the mount is idle");
    g_server.send(200, "text/plain", "Saved. The mount restarts after tracking and slews stop.");
}

void handleUpdateDone()
{
    if (g_otaOk)
    {
        g_server.send(200, "text/plain", "Update verified. Rebooting.");
        delay(200);
        ESP.restart();
        return;
    }
    g_server.send(500, "text/plain", Update.hasError() ? "Update failed verification." : "Update failed.");
}

void handleUpdateUpload()
{
    HTTPUpload &upload = g_server.upload();
    if (upload.status == UPLOAD_FILE_START)
    {
        g_otaOk         = false;
        g_otaInProgress = true;
        tinyBeeLogf("OTA start: %s", upload.filename.c_str());
        if (mount.isMoving())
        {
            tinyBeeLog("OTA refused: stop tracking and slews first");
            Update.abort();
            return;
        }
        if (!Update.begin(UPDATE_SIZE_UNKNOWN))
        {
            tinyBeeLog("OTA begin failed");
            tinyBeeLog("OTA Update.begin failed");
        }
    }
    else if (upload.status == UPLOAD_FILE_WRITE)
    {
        if (mount.isMoving())
        {
            Update.abort();
            tinyBeeLog("OTA aborted: mount started moving");
            return;
        }
        if (Update.write(upload.buf, upload.currentSize) != upload.currentSize)
        {
            tinyBeeLog("OTA write failed");
        }
    }
    else if (upload.status == UPLOAD_FILE_END)
    {
        if (Update.end(true))
        {
            g_otaOk = true;
            tinyBeeLogf("OTA success: %u bytes", upload.totalSize);
        }
        else
        {
            tinyBeeLog("OTA end/verify failed");
        }
        g_otaInProgress = false;
    }
    else if (upload.status == UPLOAD_FILE_ABORTED)
    {
        Update.abort();
        g_otaInProgress = false;
        tinyBeeLog("OTA aborted");
    }
}

void startServer()
{
    if (g_serverStarted)
    {
        return;
    }
    g_server.on("/", HTTP_GET, handleRoot);
    g_server.on("/api/status", HTTP_GET, handleStatus);
    g_server.on("/api/log", HTTP_GET, handleLog);
    g_server.on("/api/cmd", HTTP_POST, handleCmd);
    g_server.on("/api/probe", HTTP_POST, handleProbe);
    g_server.on("/api/wifi", HTTP_POST, handleWifi);
    g_server.on("/update", HTTP_POST, handleUpdateDone, handleUpdateUpload);
    g_server.begin();
    g_serverStarted = true;
    tinyBeeLog("Web UI listening on port 80");
}

void logWifiIfChanged()
{
    const wl_status_t status = WiFi.status();
    const wifi_mode_t mode   = WiFi.getMode();
    if (status == g_lastStatus && mode == g_lastMode && millis() - g_lastWifiLog < 15000UL)
    {
        return;
    }
    if (status == g_lastStatus && mode == g_lastMode)
    {
        return;
    }
    g_lastStatus  = status;
    g_lastMode    = mode;
    g_lastWifiLog = millis();
    tinyBeeLogf("Wi-Fi %s IP %s RSSI %d", wifiModeLabel(), currentIp().c_str(), WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0);
}
}  // namespace

void tinyBeePortalBegin()
{
    WiFi.setSleep(false);
    tinyBeeLogBoot("TinyBee web portal ready (starts when Wi-Fi has an address)");
}

void tinyBeePortalLoop()
{
    if (WiFi.getMode() == WIFI_MODE_NULL || wifiSettings.active().mode == WIFI_MODE_DISABLED)
    {
        return;
    }
    WiFi.setSleep(false);
    startServer();
    startMdnsIfNeeded();
    logWifiIfChanged();
    g_server.handleClient();
}

    #else  // WIFI_ENABLED

void tinyBeePortalBegin()
{
}
void tinyBeePortalLoop()
{
}

    #endif  // WIFI_ENABLED

#endif  // TinyBee
