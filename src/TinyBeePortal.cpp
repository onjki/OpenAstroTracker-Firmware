#include "../Configuration.hpp"

#if defined(ESP32) && (BOARD == BOARD_ESP32_MKS_TINYBEE)

    #include "TinyBeePortal.hpp"
    #include "TinyBeeLog.hpp"
    #include "Utility.hpp"
    #include "Mount.hpp"
    #include "MeadeCommandProcessor.hpp"
    #include "Version.h"
    #include "core/TinyBeeOtaRules.hpp"

    #if (WIFI_ENABLED == 1)
        #include "WifiControl.hpp"
        #include "WifiSettings.hpp"
        #include "core/WifiSettingsRules.hpp"

        #include <ESPmDNS.h>
        #include <Update.h>
        #include <WebServer.h>
        #include <WiFi.h>
        #include <esp_ota_ops.h>
        #include <esp_system.h>
        #include <stdio.h>
        #include <string.h>

extern Mount mount;

namespace
{
namespace ota = oat::core::tinybee_ota;

WebServer g_server(80);
bool g_serverStarted        = false;
bool g_mdnsStarted          = false;
bool g_otaInProgress        = false;
bool g_otaOk                = false;
bool g_otaRejected          = false;
bool g_otaHeaderChecked     = false;
bool g_otaUpdateStarted     = false;
bool g_otaFlashTouched      = false;
wl_status_t g_lastStatus    = WL_IDLE_STATUS;
wifi_mode_t g_lastMode      = WIFI_MODE_NULL;
unsigned long g_lastWifiLog = 0;
uint32_t g_bootId           = 0;
size_t g_otaPartitionSize   = 0;
size_t g_otaBytesWritten    = 0;
char g_otaError[160]        = {0};

const char kIndexHtml[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>STELLAR // TINYBEE</title>
<style>
:root{--bg:#07090d;--surf:#0d1117;--bar:#131922;--line:#232c3b;--txt:#e6edf3;--mut:#7d899c;--acc:#e5a93c;--tel:#4cc9f0;--ok:#2dd4a0;--bad:#f05252;--warn:#e5a93c;--inset:inset 0 1px 0 rgba(255,255,255,.06),inset 0 8px 18px rgba(0,0,0,.35);--spec:inset 0 1px 0 rgba(255,255,255,.08)}
html.nv{--bg:#000;--surf:#0a0000;--bar:#120000;--line:#3a1212;--txt:#c45a4a;--mut:#7a3030;--acc:#c43c2c;--tel:#c45a4a;--ok:#a33a2c;--bad:#e05040;--warn:#c45a4a;--inset:inset 0 1px 0 rgba(180,40,30,.12),inset 0 8px 18px rgba(0,0,0,.55);--spec:inset 0 1px 0 rgba(180,40,30,.16)}
*{box-sizing:border-box}html,body{margin:0;background:var(--bg);color:var(--txt);font:14px/1.45 system-ui,-apple-system,Segoe UI,sans-serif;overflow-x:hidden}
body{background-image:radial-gradient(1200px 600px at 50% -10%,rgba(76,201,240,.07),transparent 55%),radial-gradient(900px 500px at 100% 0,rgba(229,169,60,.05),transparent 50%)}
html.nv body{background-image:radial-gradient(900px 480px at 50% -8%,rgba(160,30,24,.16),transparent 58%)}
header{position:sticky;top:0;z-index:5;padding:10px 16px;border-bottom:1px solid var(--line);background:var(--bar);box-shadow:var(--spec);display:flex;justify-content:space-between;gap:12px;flex-wrap:wrap;align-items:center}
.brand h1{margin:0;font-size:15px;letter-spacing:.16em;font-weight:700}.brand .sub,.micro{color:var(--mut);font-size:10px;letter-spacing:.08em;text-transform:uppercase}
.badges{display:flex;gap:6px;flex-wrap:wrap;align-items:center}
.pill{border:1px solid var(--line);background:var(--surf);color:var(--txt);border-radius:2px;padding:5px 8px;font-size:11px;letter-spacing:.04em;cursor:default;box-shadow:var(--spec);font-variant-numeric:tabular-nums}
button.pill{cursor:pointer} .pill.ok{border-color:#1f6b54;color:var(--ok)} .pill.bad{border-color:#7a2a2a;color:var(--bad)} .pill.warn{border-color:#7a6230;color:var(--warn)}
html.nv .pill.ok,html.nv .pill.bad,html.nv .pill.warn{border-color:var(--line)}
main{padding:14px;display:grid;gap:12px;max-width:1120px;margin:0 auto}
section{background:var(--surf);border:1px solid var(--line);border-radius:2px;padding:12px;box-shadow:var(--inset)}
h2{margin:0 0 10px;font-size:11px;letter-spacing:.08em;text-transform:uppercase;color:var(--mut);font-weight:650}
label{display:block;margin:8px 0 4px;color:var(--mut);font-size:10px;letter-spacing:.08em;text-transform:uppercase}
input,button,textarea,select{font:inherit}input,textarea{width:100%;padding:8px 10px;border-radius:2px;border:1px solid var(--line);background:#080b10;color:var(--txt);box-shadow:inset 0 1px 2px rgba(0,0,0,.45)}
html.nv input,html.nv textarea{background:#050000}
button{padding:7px 11px;border:1px solid #8a6824;border-radius:2px;background:var(--acc);color:#140e04;font-weight:700;letter-spacing:.06em;text-transform:uppercase;font-size:11px;cursor:pointer;box-shadow:var(--spec)}
html.nv button{color:#1a0504;border-color:#6a221c}
button.secondary{background:var(--bar);color:var(--txt);border:1px solid var(--line)}
button:disabled{opacity:.55;cursor:not-allowed}
.row{display:flex;gap:8px;flex-wrap:wrap;align-items:center}.muted{color:var(--mut)}.ok{color:var(--ok)}.bad{color:var(--bad)}.warn{color:var(--warn)}
.num,td,th,#reply,#otaMsg,#fwLine{font-variant-numeric:tabular-nums}
#log{height:280px;overflow:auto;background:#080b10;border:1px solid var(--line);border-radius:2px;padding:8px;white-space:pre-wrap;font:12px/1.4 ui-monospace,SFMono-Regular,Menlo,monospace;box-shadow:inset 0 2px 8px rgba(0,0,0,.5);font-variant-numeric:tabular-nums}
html.nv #log{background:#050000;color:var(--txt)}
.tablewrap{overflow-x:auto;-webkit-overflow-scrolling:touch}table{width:100%;border-collapse:collapse;min-width:640px}td,th{padding:7px 6px;border-bottom:1px solid var(--line);text-align:left;font-size:12px}
th{color:var(--mut);font-size:10px;letter-spacing:.08em;text-transform:uppercase;font-weight:650}
.banner{display:none;margin:10px 14px 0;padding:9px 11px;border-radius:2px;border:1px solid var(--line);box-shadow:var(--spec)}
.banner.show{display:block}.banner.ok{background:#0b1c16;border-color:#1f6b54;color:var(--ok)}.banner.bad{background:#1c0c0c;border-color:#7a2a2a;color:var(--bad)}.banner.warn{background:#1c160b;border-color:#7a6230;color:var(--warn)}
html.nv .banner.ok,html.nv .banner.bad,html.nv .banner.warn{background:#140000;border-color:var(--line)}
.bar{height:8px;background:#080b10;border:1px solid var(--line);border-radius:2px;overflow:hidden;margin-top:10px;box-shadow:inset 0 1px 2px rgba(0,0,0,.5)}
.bar>span{display:block;height:100%;width:0;background:var(--acc)}
.hidden{display:none!important}#wifiCard .hint{margin:8px 0 0}code{color:var(--tel);font-family:ui-monospace,SFMono-Regular,Menlo,monospace}
@media (max-width:720px){header{padding:10px 12px}main{padding:10px}h1{font-size:13px}#log{height:220px}}
</style>
<script>try{if(localStorage.getItem('stellar-tinybee-nv')==='1')document.documentElement.classList.add('nv')}catch(e){}</script>
</head>
<body>
<header>
  <div class="brand"><h1>STELLAR // TINYBEE</h1><div class="sub" id="fwLine">MOUNT CONTROLLER · ESP32</div></div>
  <div class="badges">
    <button class="pill" id="wifiPill" type="button" onclick="toggleWifi()">Wi-Fi …</button>
    <span class="pill" id="mountPill">Mount …</span>
    <span class="pill" id="uartPill">UART …</span>
    <button class="secondary" id="nvBtn" type="button" onclick="toggleNight()">Night vision</button>
    <button class="secondary" type="button" onclick="stopMotion()">Stop motion</button>
  </div>
</header>
<div id="banner" class="banner"></div>
<main>
  <section id="wifiCard">
    <div class="row" style="justify-content:space-between">
      <h2 style="margin:0">Wi-Fi settings</h2>
      <button class="secondary" type="button" onclick="toggleWifi()">Hide</button>
    </div>
    <div id="wifiDetail" class="muted num">Loading status…</div>
    <label for="ssid">Station SSID</label>
    <input id="ssid" maxlength="32" autocomplete="off">
    <label for="psk">Station password (empty for an open network)</label>
    <input id="psk" maxlength="63" type="password" autocomplete="off">
    <div class="row" style="margin-top:10px"><button onclick="saveWifi()">Save Wi-Fi and restart</button></div>
    <p class="hint muted">Saved in ESP32 NVS. If the station join fails, the fallback AP <b>OAT-TinyBee</b> comes back at 192.168.4.1.</p>
  </section>
  <section>
    <div class="row" style="justify-content:space-between">
      <h2 style="margin:0">TMC2209 UART</h2>
      <button onclick="probe()">Probe UART now</button>
    </div>
    <div class="tablewrap">
      <table><thead><tr><th>Axis</th><th>GPIO</th><th>Addr</th><th>Status</th><th>RMS</th><th>IRUN</th><th>µsteps</th><th>IFCNT</th><th>DRV_STATUS</th></tr></thead>
      <tbody id="drivers"><tr><td colspan="9" class="muted">Waiting for probe…</td></tr></tbody></table>
    </div>
  </section>
  <section>
    <div class="row" style="justify-content:space-between">
      <h2 style="margin:0">Web Log / Console</h2>
      <div class="row">
        <label style="margin:0;display:flex;gap:6px;align-items:center"><input id="autoscroll" type="checkbox" checked style="width:auto"> Auto-scroll</label>
        <button class="secondary" type="button" onclick="clearLog()">Clear</button>
      </div>
    </div>
    <div id="log"></div>
    <label for="cmd">Meade/OAT or diagnostic command</label>
    <div class="row"><input id="cmd" placeholder=":GVP#   or   PROBE" onkeydown="if(event.key==='Enter')sendCmd()">
    <button onclick="sendCmd()">Send</button></div>
    <pre id="reply" class="muted"></pre>
  </section>
  <section>
    <h2>Firmware Update</h2>
    <p class="muted">Upload <code>oat-mks-tinybee-uart-app.bin</code>. A valid image stops tracking automatically, then the board reboots. Do not upload the merged 0x0 USB image.</p>
    <input id="fw" type="file" accept=".bin,application/octet-stream">
    <div class="row" style="margin-top:10px"><button id="otaBtn" onclick="uploadFw()">Upload firmware</button></div>
    <div class="bar"><span id="prog"></span></div>
    <div id="otaMsg" class="muted" style="margin-top:8px"></div>
    <div class="row hidden" id="retryRow" style="margin-top:8px"><button class="secondary" type="button" onclick="retryReconnect()">Retry now</button></div>
  </section>
</main>
<script>
let logSeq=0, wifiUserToggled=false, wifiOpen=true, otaBusy=false, lastStatus=null, reconnectTimer=null, reconnectStarted=0, prevBoot=null, sawDisconnect=false;
const logEl=document.getElementById('log');
function $(id){return document.getElementById(id)}
function applyNight(on){
  document.documentElement.classList.toggle('nv', !!on);
  try{localStorage.setItem('stellar-tinybee-nv', on?'1':'0')}catch(e){}
  const b=$('nvBtn'); if(b) b.textContent=on?'Day vision':'Night vision';
}
function toggleNight(){ applyNight(!document.documentElement.classList.contains('nv')); }
applyNight(document.documentElement.classList.contains('nv'));
function setBanner(kind,text){const b=$('banner'); if(!text){b.className='banner'; b.textContent=''; return} b.className='banner show '+kind; b.textContent=text}
function setWifiOpen(open){wifiOpen=open; $('wifiCard').classList.toggle('hidden', !open)}
function toggleWifi(){wifiUserToggled=true; setWifiOpen(!wifiOpen)}
function applyWifiLayout(s){
  const needs=!(s && s.mode==='STA');
  if(needs){setWifiOpen(true); wifiUserToggled=false}
  else if(!wifiUserToggled){setWifiOpen(false)}
}
function uartSummary(drivers){
  const list=drivers||[]; if(!list.length) return {text:'UART n/a', cls:''};
  const ok=list.filter(d=>d.detected).length;
  return {text:'UART '+ok+'/'+list.length, cls: ok===list.length?'ok':(ok?'warn':'bad')};
}
function mountSummary(s){
  if(s.ota_running) return {text:'OTA in progress', cls:'warn'};
  if(s.slewing) return {text:'Slewing', cls:'warn'};
  if(s.tracking) return {text:'Tracking', cls:'ok'};
  if(s.moving) return {text:'Moving', cls:'warn'};
  return {text:'Idle', cls:''};
}
function renderStatus(s){
  lastStatus=s;
  $('fwLine').textContent='MOUNT CONTROLLER · ESP32'+(s.fw_version?('  ·  '+s.fw_version):'')+(typeof s.uptime_ms==='number'?('  ·  UP '+Math.floor(s.uptime_ms/1000)+'s'):'');
  const rssi=(s.mode==='STA' && s.rssi!=null)?('  '+s.rssi+' dBm'):'';
  $('wifiPill').textContent=(s.mode||'?')+'  '+(s.ip||'-')+rssi;
  $('wifiPill').className='pill '+(s.mode==='STA'?'ok':(s.mode==='AP'?'warn':'bad'));
  const m=mountSummary(s); $('mountPill').textContent=m.text; $('mountPill').className='pill '+m.cls;
  const u=uartSummary(s.drivers); $('uartPill').textContent=u.text; $('uartPill').className='pill '+u.cls;
  $('wifiDetail').innerHTML='Mode: <b>'+(s.mode||'-')+'</b><br>IP: <b class="num">'+(s.ip||'-')+'</b><br>SSID: '+(s.ssid||'-')+
    '<br>RSSI: <span class="num">'+(s.rssi??'-')+'</span> dBm<br>mDNS: oat-tinybee.local<br>AP: OAT-TinyBee / 192.168.4.1';
  applyWifiLayout(s);
  const tb=$('drivers'); tb.innerHTML='';
  (s.drivers||[]).forEach(d=>{
    const tr=document.createElement('tr');
    tr.innerHTML='<td>'+d.axis+'</td><td>'+(d.pin?('GPIO'+d.pin):'-')+'</td><td>'+d.address+'</td><td class="'+(d.detected?'ok':'bad')+'">'+(d.detected?'connected':'not detected')+
      '</td><td>'+(d.detected?d.rms+' mA':'-')+'</td><td>'+(d.detected?d.irun:'-')+'</td><td>'+(d.detected?d.microsteps:'-')+
      '</td><td>'+(d.detected?d.ifcnt:'-')+'</td><td>'+(d.detected?('0x'+Number(d.drvStatus).toString(16)):'-')+'</td>';
    tb.appendChild(tr);
  });
  if(!(s.drivers||[]).length) tb.innerHTML='<tr><td colspan="9" class="muted">UART drivers are not compiled in</td></tr>';
}
async function fetchJson(url, timeoutMs){
  const ctrl=new AbortController();
  const t=setTimeout(()=>ctrl.abort(), timeoutMs||2500);
  try{
    const r=await fetch(url,{signal:ctrl.signal, cache:'no-store'});
    if(!r.ok) throw new Error('HTTP '+r.status);
    return await r.json();
  } finally { clearTimeout(t); }
}
async function refresh(){
  if(otaBusy) return;
  try{ renderStatus(await fetchJson('/api/status', 2500)); }
  catch(e){ $('wifiPill').textContent='Status unavailable'; $('wifiPill').className='pill bad'; }
  try{
    const r=await fetchJson('/api/log?from='+logSeq, 2500);
    if(r.text){ logEl.textContent+=r.text; if($('autoscroll').checked) logEl.scrollTop=logEl.scrollHeight; }
    if(typeof r.seq==='number') logSeq=r.seq;
  }catch(e){}
}
function clearLog(){ logEl.textContent=''; }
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
  setBanner(r.ok?'ok':'bad', await r.text());
}
function setProgress(pct, msg){
  $('prog').style.width=Math.max(0,Math.min(100,pct))+'%';
  if(msg) $('otaMsg').textContent=msg;
}
function readFirstByte(file){
  return new Promise((resolve,reject)=>{
    const reader=new FileReader();
    reader.onload=()=>{ const a=new Uint8Array(reader.result||[]); resolve(a.length?a[0]:-1); };
    reader.onerror=()=>reject(new Error('Could not read firmware file'));
    reader.readAsArrayBuffer(file.slice(0,1));
  });
}
async function validateFirmwareFile(file){
  if(!file) return 'Choose a .bin file first';
  if(!/\.bin$/i.test(file.name)) return 'Firmware must be a .bin file. Upload oat-mks-tinybee-uart-app.bin.';
  if(!file.size) return 'Firmware file is empty.';
  const first=await readFirstByte(file);
  if(first!==0xE9) return 'Not an ESP32 application image. Upload oat-mks-tinybee-uart-app.bin, not the merged 0x0 USB image.';
  return '';
}
function isFreshBoot(s, prev){
  if(!s) return false;
  if(sawDisconnect) return true;
  if(prev && s.boot_id && prev.boot_id && s.boot_id!==prev.boot_id) return true;
  if(prev && typeof s.uptime_ms==='number' && typeof prev.uptime_ms==='number' && s.uptime_ms+1500<prev.uptime_ms) return true;
  return false;
}
function stopReconnect(){ if(reconnectTimer){ clearTimeout(reconnectTimer); reconnectTimer=null; } }
async function pollReconnect(){
  const elapsed=Math.round((Date.now()-reconnectStarted)/1000);
  setProgress(100, 'Waiting for TinyBee to come back online... ('+elapsed+'s)');
  try{
    const s=await fetchJson('/api/status', 1800);
    if(isFreshBoot(s, prevBoot)){
      otaBusy=false; stopReconnect(); $('retryRow').classList.add('hidden'); $('otaBtn').disabled=false;
      logSeq=0; logEl.textContent='';
      renderStatus(s);
      setBanner('ok', 'Updated & back online!');
      setProgress(100, 'Updated & back online!');
      refresh();
      return;
    }
  }catch(e){ sawDisconnect=true; }
  if(Date.now()-reconnectStarted>90000){
    setBanner('warn', 'TinyBee has not answered yet. Check Wi-Fi, then retry.');
    $('retryRow').classList.remove('hidden');
    setProgress(100, 'Still waiting for TinyBee... ('+elapsed+'s)');
  }
  reconnectTimer=setTimeout(pollReconnect, 1500);
}
function retryReconnect(){
  reconnectStarted=Date.now();
  sawDisconnect=true;
  $('retryRow').classList.add('hidden');
  setBanner('warn', 'Waiting for TinyBee to come back online...');
  pollReconnect();
}
async function uploadFw(){
  const f=$('fw').files[0];
  $('retryRow').classList.add('hidden');
  setBanner('', '');
  let err='';
  try{ err=await validateFirmwareFile(f); }catch(e){ err=e.message||'Could not read firmware file'; }
  if(err){ $('otaMsg').textContent=err; setBanner('bad', err); setProgress(0); return; }
  try{ prevBoot=await fetchJson('/api/status', 2500); }catch(e){ prevBoot=lastStatus; }
  otaBusy=true; $('otaBtn').disabled=true; setProgress(0, 'Uploading 0%...');
  const xhr=new XMLHttpRequest();
  xhr.open('POST','/update');
  xhr.timeout=180000;
  xhr.upload.onprogress=e=>{ if(e.lengthComputable){ const pct=Math.round(e.loaded*100/e.total); setProgress(pct, 'Uploading '+pct+'%...'); } };
  xhr.upload.onload=()=>setProgress(100, 'Verifying & flashing...');
  xhr.onload=()=>{
    let msg=xhr.responseText||('HTTP '+xhr.status);
    try{ const j=JSON.parse(xhr.responseText); msg=j.error||j.message||msg; if(!j.ok && xhr.status>=400){ otaBusy=false; $('otaBtn').disabled=false; setBanner('bad', msg); setProgress(0, msg); return; } }catch(e){}
    if(xhr.status>=400){ otaBusy=false; $('otaBtn').disabled=false; setBanner('bad', msg); setProgress(0, msg); return; }
    setProgress(100, 'Rebooting TinyBee...');
    setBanner('warn', 'Firmware written. Waiting for TinyBee to reboot...');
    reconnectStarted=Date.now(); sawDisconnect=false;
    setTimeout(pollReconnect, 1200);
  };
  xhr.onerror=()=>{
    setProgress(100, 'Rebooting TinyBee...');
    setBanner('warn', 'Upload finished or the board dropped the connection. Waiting for TinyBee...');
    reconnectStarted=Date.now(); sawDisconnect=true;
    setTimeout(pollReconnect, 1200);
  };
  xhr.ontimeout=()=>{ otaBusy=false; $('otaBtn').disabled=false; setBanner('bad', 'Firmware upload timed out.'); setProgress(0, 'Firmware upload timed out.'); };
  const fd=new FormData(); fd.append('firmware', f, f.name);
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

size_t otaPartitionSize()
{
    const esp_partition_t *partition = esp_ota_get_next_update_partition(nullptr);
    return partition != nullptr ? partition->size : 0;
}

void setOtaError(ota::RejectReason reason)
{
    g_otaRejected = true;
    strncpy(g_otaError, ota::rejectMessage(reason), sizeof(g_otaError) - 1);
    g_otaError[sizeof(g_otaError) - 1] = '\0';
}

void setOtaErrorText(const char *message)
{
    g_otaRejected = true;
    strncpy(g_otaError, message != nullptr ? message : "Firmware image was rejected.", sizeof(g_otaError) - 1);
    g_otaError[sizeof(g_otaError) - 1] = '\0';
}

void abortOtaUpdate()
{
    if (g_otaUpdateStarted)
    {
        Update.abort();
        g_otaUpdateStarted = false;
    }
}

void haltMountMotion()
{
    tinyBeeLog("OTA: stopping tracking and slews");
    mount.stopSlewing(ALL_DIRECTIONS | TRACKING);
        #if (AZ_STEPPER_TYPE != STEPPER_TYPE_NONE)
    mount.stopSlewing(AZIMUTH_STEPS);
        #endif
        #if (ALT_STEPPER_TYPE != STEPPER_TYPE_NONE)
    mount.stopSlewing(ALTITUDE_STEPS);
        #endif
        #if (FOCUS_STEPPER_TYPE != STEPPER_TYPE_NONE)
    mount.stopSlewing(FOCUS_STEPS);
        #endif
}

bool waitForMountIdle(unsigned long timeoutMs)
{
    const unsigned long started = millis();
    while (mount.isMoving() && (millis() - started) < timeoutMs)
    {
        mount.loop();
        yield();
    }
    return !mount.isMoving();
}

bool mountIsSlewing()
{
    bool slewing = mount.isSlewingRAorDEC() || mount.isFindingHome() || mount.isParking();
        #if (AZ_STEPPER_TYPE != STEPPER_TYPE_NONE)
    slewing = slewing || mount.isRunningAZ();
        #endif
        #if (ALT_STEPPER_TYPE != STEPPER_TYPE_NONE)
    slewing = slewing || mount.isRunningALT();
        #endif
        #if (FOCUS_STEPPER_TYPE != STEPPER_TYPE_NONE)
    slewing = slewing || mount.isRunningFocus();
        #endif
    return slewing;
}

void sendOtaJson(int code, bool ok, const char *message)
{
    char escaped[200];
    jsonEscape(message, escaped, sizeof(escaped));
    String json = "{\"ok\":";
    json += ok ? "true" : "false";
    json += ok ? ",\"message\":\"" : ",\"error\":\"";
    json += escaped;
    json += "\"}";
    g_server.send(code, "application/json", json);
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
    json += ",\"hostname\":\"OAT-TinyBee\",\"mdns\":\"oat-tinybee.local\"";
    json += ",\"uptime_ms\":";
    json += String(millis());
    json += ",\"boot_id\":";
    json += String(g_bootId);
    json += ",\"tracking\":";
    json += mount.isTracking() ? "true" : "false";
    json += ",\"slewing\":";
    json += mountIsSlewing() ? "true" : "false";
    json += ",\"moving\":";
    json += mount.isMoving() ? "true" : "false";
    json += ",\"fw_version\":\"";
    json += VERSION;
    json += "\",\"ota_running\":";
    json += g_otaInProgress ? "true" : "false";
    json += ",\"drivers\":";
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

bool rejectIfOtaBusy()
{
    if (!g_otaInProgress)
    {
        return false;
    }
    g_server.send(409, "text/plain", "OTA update in progress.");
    return true;
}

void handleCmd()
{
    if (rejectIfOtaBusy())
    {
        return;
    }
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
    if (rejectIfOtaBusy())
    {
        return;
    }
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
    if (rejectIfOtaBusy())
    {
        return;
    }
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
    if (g_otaRejected)
    {
        abortOtaUpdate();
        g_otaInProgress = false;
        tinyBeeLogf("OTA rejected: %s", g_otaError);
        sendOtaJson(g_otaFlashTouched ? 500 : 400, false, g_otaError);
        return;
    }
    if (g_otaOk)
    {
        sendOtaJson(200, true, "Update verified. Rebooting.");
        delay(200);
        ESP.restart();
        return;
    }
    g_otaInProgress = false;
    sendOtaJson(500, false, Update.hasError() ? "Update failed verification." : "Update failed.");
}

void handleUpdateUpload()
{
    HTTPUpload &upload = g_server.upload();
    if (upload.status == UPLOAD_FILE_START)
    {
        g_otaOk            = false;
        g_otaRejected      = false;
        g_otaHeaderChecked = false;
        g_otaUpdateStarted = false;
        g_otaFlashTouched  = false;
        g_otaInProgress    = true;
        g_otaBytesWritten  = 0;
        g_otaPartitionSize = otaPartitionSize();
        g_otaError[0]      = '\0';
        tinyBeeLogf("OTA start: %s", upload.filename.c_str());
        const ota::RejectReason startReason = ota::validateStart(upload.filename.c_str(), ota::UnknownImageSize, g_otaPartitionSize);
        if (startReason != ota::RejectReason::None)
        {
            setOtaError(startReason);
            tinyBeeLogf("OTA refused before flash: %s", g_otaError);
        }
        return;
    }

    if (g_otaRejected)
    {
        return;
    }

    if (upload.status == UPLOAD_FILE_WRITE)
    {
        if (!g_otaHeaderChecked)
        {
            g_otaHeaderChecked                   = true;
            const ota::RejectReason headerReason = ota::validateFirstChunk(upload.buf, upload.currentSize, g_otaPartitionSize);
            if (headerReason != ota::RejectReason::None)
            {
                setOtaError(headerReason);
                tinyBeeLogf("OTA refused before flash: %s", g_otaError);
                return;
            }
            haltMountMotion();
            if (!waitForMountIdle(8000UL))
            {
                setOtaErrorText("Could not stop mount motion for the firmware update.");
                tinyBeeLog("OTA aborted: mount still moving after stop");
                return;
            }
            if (!Update.begin(UPDATE_SIZE_UNKNOWN))
            {
                setOtaErrorText("Could not start the OTA write.");
                tinyBeeLog("OTA Update.begin failed");
                return;
            }
            g_otaUpdateStarted = true;
            g_otaFlashTouched  = true;
        }

        g_otaBytesWritten += upload.currentSize;
        const ota::RejectReason progressReason = ota::validateProgress(g_otaBytesWritten, g_otaPartitionSize);
        if (progressReason != ota::RejectReason::None)
        {
            abortOtaUpdate();
            setOtaError(progressReason);
            tinyBeeLogf("OTA aborted: %s", g_otaError);
            return;
        }
        if (Update.write(upload.buf, upload.currentSize) != upload.currentSize)
        {
            abortOtaUpdate();
            setOtaErrorText("OTA write failed.");
            tinyBeeLog("OTA write failed");
        }
        return;
    }

    if (upload.status == UPLOAD_FILE_END)
    {
        if (!g_otaHeaderChecked)
        {
            setOtaError(ota::RejectReason::Empty);
            g_otaInProgress = false;
            return;
        }
        const ota::RejectReason finishedReason = ota::validateFinished(upload.totalSize, g_otaPartitionSize);
        if (finishedReason != ota::RejectReason::None)
        {
            abortOtaUpdate();
            setOtaError(finishedReason);
            g_otaInProgress = false;
            return;
        }
        if (g_otaUpdateStarted && Update.end(true))
        {
            g_otaOk = true;
            tinyBeeLogf("OTA success: %u bytes", upload.totalSize);
        }
        else
        {
            abortOtaUpdate();
            setOtaErrorText("Update failed verification.");
            tinyBeeLog("OTA end/verify failed");
        }
        g_otaInProgress = false;
        return;
    }

    if (upload.status == UPLOAD_FILE_ABORTED)
    {
        abortOtaUpdate();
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
    g_bootId = esp_random();
    if (g_bootId == 0)
    {
        g_bootId = 1;
    }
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
