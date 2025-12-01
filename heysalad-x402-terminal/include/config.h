/**
 * HeySalad x402 Payment Terminal - Configuration
 * 
 * Copyright (c) 2025 HEYSALAD PAYMENTS LTD
 * Author: Peter Machona
 * 
 * This software is licensed under the HeySalad Non-Commercial Open Source License.
 * See LICENSE file for details. Commercial use requires a separate license.
 * 
 * HeySalad® is a registered trademark of SALADHR TECHNOLOGY LTD (UK00004063403)
 */

#pragma once

#include <array>
#include <cstdint>
#include <Arduino.h>

namespace Config {

constexpr const char* VERSION = "1.0.0";

// ============ Payment Terminal Assets ============
constexpr const char* IDLE_IMAGE = "/assets/HSK-STANDARD.rgb565";
constexpr const char* ACTIVE_IMAGE = "/assets/HSK-SPEEDY.rgb565";
constexpr const char* ERROR_IMAGE = "/assets/HSK-SHOCKED.rgb565";

// ============ WiFi Configuration ============
struct WifiNetwork {
    const char* ssid;
    const char* password;
};

constexpr std::array<WifiNetwork, 3> WIFI_NETWORKS{{
    {"YOUR_WIFI_SSID_1", "YOUR_WIFI_PASSWORD_1"},
    {"YOUR_WIFI_SSID_2", "YOUR_WIFI_PASSWORD_2"},
    {"YOUR_WIFI_SSID_3", "YOUR_WIFI_PASSWORD_3"}
}};

struct AccessPointConfig {
    const char* ssid;
    const char* password;
    uint8_t channel;
    uint8_t max_connections;
};

constexpr AccessPointConfig AP_CONFIG{
    "HeySalad-Terminal",
    "heysalad123",
    6,
    4
};

// ============ x402 Payment API ============
struct PaymentApiConfig {
    const char* base_url;
    const char* terminal_id;
    float default_amount;
    uint32_t timeout_ms;
    uint32_t poll_interval_ms;
};

constexpr PaymentApiConfig PAYMENT_API{
    "https://YOUR_WORKER_NAME.YOUR_SUBDOMAIN.workers.dev",  // Replace with your deployed API URL
    "your-terminal-001",  // Replace with your terminal ID
    5.00f,
    300000,
    2000
};

// ============ BLE Configuration ============
struct BleConfig {
    bool enabled;
    const char* device_name;
    const char* service_uuid;
    const char* rx_char_uuid;
    const char* tx_char_uuid;
};

constexpr BleConfig BLE_CONFIG{
    true,
    "HeySalad-Pay",
    "6E400001-B5A3-F393-E0A9-E50E24DCCA9E",
    "6E400002-B5A3-F393-E0A9-E50E24DCCA9E",
    "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"
};

// ============ Display Configuration (GC9A01A Round) ============
struct DisplayConfig {
    uint16_t width;
    uint16_t height;
    int dc_pin;
    int cs_pin;
    int rst_pin;
    int bl_pin;
    int sck_pin;
    int mosi_pin;
};

constexpr DisplayConfig DISPLAY_CONFIG{
    240,
    240,
    4,     // D3
    2,     // D1
    -1,    // Not connected
    45,    // Backlight
    7,     // SCK - GPIO7
    9      // MOSI - GPIO9
};

// ============ GPIO Configuration ============
struct GpioConfig {
    int button_pin;
    int led_pin;
    int buzzer_pin;
    bool led_enabled;
    bool buzzer_enabled;
    uint16_t buzzer_frequency;
};

constexpr GpioConfig GPIO_CONFIG{
    0,      // Boot button
    3,      // D2 - LED
    5,      // D4 - Buzzer
    true,
    true,
    2000
};

// ============ QR Code Configuration ============
struct QRConfig {
    uint8_t version;
    uint8_t ecc_level;
    uint16_t module_size;
    uint16_t margin;
};

constexpr QRConfig QR_CONFIG{
    6,
    0,
    4,
    8
};

// ============ Display Colors (RGB565) ============
namespace Colors {
    constexpr uint16_t BLACK     = 0x0000;
    constexpr uint16_t WHITE     = 0xFFFF;
    constexpr uint16_t RED       = 0xF800;
    constexpr uint16_t GREEN     = 0x07E0;
    constexpr uint16_t BLUE      = 0x001F;
    constexpr uint16_t YELLOW    = 0xFFE0;
    constexpr uint16_t CYAN      = 0x07FF;
    constexpr uint16_t ORANGE    = 0xFD20;
    constexpr uint16_t GRAY      = 0x8410;
    constexpr uint16_t HEYSALAD_RED    = 0xE800;
    constexpr uint16_t HEYSALAD_PINK   = 0xFD14;
    constexpr uint16_t HEYSALAD_LIGHT  = 0xFEB9;
}

// ============ Payment States ============
enum class PaymentState : uint8_t {
    Idle = 0,
    Creating,
    ShowingQR,
    Polling,
    Success,
    Failed,
    Timeout
};

// ============ WiFi Setup Portal HTML ============
constexpr const char* SETUP_HTML = R"rawliteral(
<!DOCTYPE html>
<html><head>
<meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>HeySalad Terminal Setup</title>
<style>
*{box-sizing:border-box}
body{font-family:-apple-system,sans-serif;margin:0;background:linear-gradient(135deg,#ffd0cd,#faa09a);min-height:100vh;padding:1rem}
.container{max-width:400px;margin:0 auto}
header{text-align:center;padding:2rem 0;color:#fff}
header h1{margin:0;font-size:2rem;text-shadow:0 2px 4px rgba(0,0,0,.2)}
.card{background:#fff;border-radius:16px;padding:1.5rem;margin-bottom:1rem;box-shadow:0 8px 30px rgba(0,0,0,.15)}
h2{margin:0 0 1rem;color:#ed4c4c;font-size:1.2rem}
label{display:block;font-size:.9rem;color:#666;margin-bottom:.5rem}
input,select{width:100%;padding:.75rem;border:2px solid #faa09a;border-radius:10px;font-size:1rem;margin-bottom:1rem}
input:focus{outline:none;border-color:#ed4c4c}
button{width:100%;padding:1rem;border:none;border-radius:10px;font-size:1rem;font-weight:600;cursor:pointer}
.btn-primary{background:linear-gradient(135deg,#ed4c4c,#d43c3c);color:#fff}
.btn-secondary{background:#f5f5f5;color:#333;margin-top:.5rem}
.btn-scan{background:#faa09a;color:#fff;margin-bottom:1rem}
.wifi-list{max-height:200px;overflow-y:auto;border:1px solid #eee;border-radius:10px;margin-bottom:1rem}
.wifi-item{padding:.75rem 1rem;border-bottom:1px solid #eee;cursor:pointer;display:flex;justify-content:space-between}
.wifi-item:hover{background:#ffd0cd}
.status{padding:.75rem;border-radius:8px;margin-bottom:1rem;font-size:.9rem}
.status.success{background:#d4edda;color:#155724}
.status.error{background:#f8d7da;color:#721c24}
.hidden{display:none}
</style>
</head><body>
<div class="container">
<header><h1>🥗 HeySalad Terminal</h1><p>Setup & Configuration</p></header>
<div id="statusMsg" class="status hidden"></div>
<div class="card">
<h2>📶 WiFi Configuration</h2>
<button class="btn-scan" onclick="scanWifi()">Scan Networks</button>
<div id="wifiList" class="wifi-list hidden"></div>
<label>Network Name (SSID)</label>
<input type="text" id="ssid" placeholder="Enter WiFi name">
<label>Password</label>
<input type="password" id="password" placeholder="Enter WiFi password">
<button class="btn-primary" onclick="saveWifi()">Connect to WiFi</button>
</div>
<div class="card">
<h2>💳 Payment Settings</h2>
<label>API URL</label>
<input type="url" id="apiUrl" placeholder="https://your-api.workers.dev">
<label>Terminal ID</label>
<input type="text" id="terminalId" placeholder="terminal-001">
<label>Default Amount ($)</label>
<input type="number" id="defaultAmount" step="0.01" min="0.01" placeholder="5.00">
<button class="btn-primary" onclick="savePayment()">Save Payment Settings</button>
</div>
<div class="card">
<h2>📊 Current Status</h2>
<div id="currentStatus">Loading...</div>
<button class="btn-secondary" onclick="loadStatus()">Refresh Status</button>
</div>
<div class="card">
<h2>🔄 Device Actions</h2>
<button class="btn-secondary" onclick="reboot()">Reboot Device</button>
</div>
</div>
<script>
async function scanWifi(){
try{const r=await fetch('/api/wifi/scan');const d=await r.json();const list=document.getElementById('wifiList');list.innerHTML='';
if(d.networks&&d.networks.length){d.networks.forEach(n=>{const div=document.createElement('div');div.className='wifi-item';
div.innerHTML='<span>'+n.ssid+'</span><span>'+n.rssi+' dBm</span>';div.onclick=()=>{document.getElementById('ssid').value=n.ssid;};
list.appendChild(div);});list.classList.remove('hidden');}else{showMsg('No networks found','info');}}catch(e){showMsg('Scan failed','error');}}
async function saveWifi(){const ssid=document.getElementById('ssid').value;const pass=document.getElementById('password').value;
if(!ssid){showMsg('Please enter SSID','error');return;}
try{const r=await fetch('/api/settings',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({wifi_ssid:ssid,wifi_password:pass})});
const d=await r.json();if(d.success){showMsg('WiFi saved! Reconnecting...','success');setTimeout(()=>location.reload(),3000);}
else{showMsg('Failed to save','error');}}catch(e){showMsg('Error: '+e.message,'error');}}
async function savePayment(){const data={};const url=document.getElementById('apiUrl').value;const tid=document.getElementById('terminalId').value;
const amt=parseFloat(document.getElementById('defaultAmount').value);if(url)data.api_url=url;if(tid)data.terminal_id=tid;if(amt>0)data.default_amount=amt;
try{const r=await fetch('/api/settings',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(data)});
const d=await r.json();if(d.success){showMsg('Settings saved!','success');}else{showMsg('Failed','error');}}catch(e){showMsg('Error','error');}}
async function loadStatus(){try{const r=await fetch('/api/status');const d=await r.json();let html='<p><b>WiFi:</b> '+(d.network?.ssid||'AP Mode')+'</p>';
html+='<p><b>IP:</b> '+(d.network?.ip||'-')+'</p><p><b>State:</b> '+(d.payment_state||'idle')+'</p>';
document.getElementById('currentStatus').innerHTML=html;document.getElementById('apiUrl').value=d.api_url||'';
document.getElementById('terminalId').value=d.terminal_id||'';document.getElementById('defaultAmount').value=d.default_amount||5;}catch(e){}}
async function reboot(){if(!confirm('Reboot device?'))return;try{await fetch('/api/reboot',{method:'POST'});showMsg('Rebooting...','info');}catch(e){}}
function showMsg(msg,type){const el=document.getElementById('statusMsg');el.textContent=msg;el.className='status '+type;el.classList.remove('hidden');setTimeout(()=>el.classList.add('hidden'),5000);}
loadStatus();
</script>
</body></html>
)rawliteral";

// ============ Web UI (minimal) ============
constexpr const char* HTML_TEMPLATE = R"rawliteral(
<!DOCTYPE html>
<html><head>
<meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>HeySalad Terminal</title>
<style>
body{font-family:sans-serif;margin:0;background:#ffd0cd}
header{background:#ed4c4c;color:#fff;padding:1rem;text-align:center}
main{padding:1rem;max-width:400px;margin:0 auto}
.card{background:#fff;border-radius:16px;padding:1.5rem;margin-bottom:1rem;box-shadow:0 4px 12px rgba(0,0,0,.1)}
h2{margin:0 0 1rem;color:#ed4c4c}
input{width:100%;padding:.75rem;border:2px solid #faa09a;border-radius:8px;font-size:1.2rem;text-align:center;box-sizing:border-box;margin-bottom:1rem}
button{width:100%;padding:1rem;border:none;border-radius:8px;background:#ed4c4c;color:#fff;font-size:1rem;cursor:pointer}
button:hover{background:#d43c3c}
.status{background:#f5f5f5;border-radius:8px;padding:1rem}
.row{display:flex;justify-content:space-between;padding:.5rem 0;border-bottom:1px solid #eee}
.row:last-child{border:none}
#qr{text-align:center;padding:1rem}
#qr img{max-width:200px}
.success{background:#d4edda;color:#155724}
.error{background:#f8d7da;color:#721c24}
.pending{background:#fff3cd;color:#856404}
</style>
</head><body>
<header><h1>HeySalad Terminal</h1><p>x402 USDC Payments</p></header>
<main>
<div class="card">
<h2>Create Payment</h2>
<input type="number" id="amt" value="5.00" min="0.01" max="10000" step="0.01" placeholder="Amount">
<button onclick="pay()">Create Payment</button>
</div>
<div class="card" id="pc" style="display:none">
<h2>Scan to Pay</h2>
<div id="qr"></div>
<div class="status" id="ps">
<div class="row"><span>Status</span><span id="st">Waiting...</span></div>
<div class="row"><span>ID</span><span id="pid">-</span></div>
</div>
<button onclick="cancel()" style="margin-top:1rem;background:#faa09a">Cancel</button>
</div>
<div class="card">
<h2>Status</h2>
<div class="status">
<div class="row"><span>WiFi</span><span id="wifi">-</span></div>
<div class="row"><span>IP</span><span id="ip">-</span></div>
<div class="row"><span>State</span><span id="state">Idle</span></div>
</div>
</div>
</main>
<script src="https://cdn.jsdelivr.net/npm/qrcode-generator@1.4.4/qrcode.min.js"></script>
<script>
let pi=null,id=null;
async function status(){try{const r=await fetch('/api/status'),d=await r.json();document.getElementById('wifi').textContent=d.network?.ssid||'AP';document.getElementById('ip').textContent=d.network?.ip||'-';document.getElementById('state').textContent=d.payment_state||'Idle';}catch(e){}}
async function pay(){const a=parseFloat(document.getElementById('amt').value);try{const r=await fetch('/api/payment/create',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({amount:a,description:'Terminal'})});const d=await r.json();if(d.success){id=d.data.payment_id;show(d.data);poll();}}catch(e){alert(e);}}
function show(p){document.getElementById('pc').style.display='block';document.getElementById('pid').textContent=p.payment_id.substring(0,8)+'...';const q=qrcode(0,'L');q.addData(p.qr_data||location.origin+'/pay/'+p.payment_id);q.make();document.getElementById('qr').innerHTML=q.createImgTag(4);}
function poll(){if(pi)clearInterval(pi);pi=setInterval(async()=>{if(!id)return;try{const r=await fetch('/api/payment/'+id),d=await r.json(),s=d.data?.status;const el=document.getElementById('st'),ps=document.getElementById('ps');if(s==='completed'){el.textContent='PAID!';ps.className='status success';clearInterval(pi);setTimeout(cancel,3000);}else if(s==='expired'||s==='failed'){el.textContent=s;ps.className='status error';clearInterval(pi);}else{el.textContent='Waiting...';ps.className='status pending';}}catch(e){}},2000);}
function cancel(){if(pi)clearInterval(pi);id=null;document.getElementById('pc').style.display='none';document.getElementById('qr').innerHTML='';}
setInterval(status,5000);status();
</script>
</body></html>
)rawliteral";

}  // namespace Config
