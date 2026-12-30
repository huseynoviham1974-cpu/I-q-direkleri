// Ilham 1 - 4 isiq direyi paneli (ESP32-C6)
#include <WiFi.h>
#include <WebServer.h>
#include "driver/gpio.h"

// ---------- AYARLAR ----------
const char* WIFI_AD    = "Ilham 1";
const char* WIFI_PAROL = "direk2026";   // deyisin, en azi 8 simvol
const bool  AKTIV_LOW  = true;          // rele tersine isleyirse false yazin
const int   PINLER[4]  = {18, 19, 6, 7};
const unsigned long ARALIQ_MS = 500;    // releler arasi fasile
// -----------------------------

WebServer server(80);
bool hedef[4]  = {false, false, false, false};
bool indiki[4] = {false, false, false, false};
unsigned long sonDeyisme = 0;

const char SEHIFE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="az"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>İlham 1</title>
<style>
*{box-sizing:border-box}
body{margin:0;padding:20px;background:#14202b;color:#f2f5f7;font-family:sans-serif}
main{max-width:460px;margin:auto}
h1{margin:0 0 4px;font-size:28px}
#d{margin:0 0 20px;color:#a9bac8}
.g{display:grid;grid-template-columns:1fr 1fr;gap:12px}
button{border:0;border-radius:14px;color:#f2f5f7;background:#263a4a;font-size:18px;padding:18px}
.p{min-height:120px}
.p b{display:block;font-size:26px;margin-top:10px}
.p.on{background:#ffc940;color:#14202b}
.h{margin-top:12px}
</style></head><body><main>
<h1>İlham 1</h1><p id="d">Qoşulur...</p>
<div class="g" id="g"></div>
<div class="g h"><button id="a1">Hamısını yandır</button><button id="a0">Hamısını söndür</button></div>
</main><script>
const g=document.getElementById('g'),d=document.getElementById('d');
let st=[0,0,0,0],nov=0;
const bs=st.map((_,i)=>{const b=document.createElement('button');b.className='p';
b.onclick=()=>get('/set?n='+(i+1)+'&s='+(st[i]?0:1));g.appendChild(b);return b;});
const ciz=()=>bs.forEach((b,i)=>{b.className='p'+(st[i]?' on':'');
b.innerHTML='Dirək '+(i+1)+'<b>'+(st[i]?'YANIR':'SÖNÜB')+'</b>';});
const get=async u=>{const m=++nov;const c=new AbortController();const t=setTimeout(()=>c.abort(),3000);
try{const r=await fetch(u,{signal:c.signal,cache:'no-store'});if(!r.ok)throw 0;const j=await r.json();
if(m===nov){st=j;ciz();d.textContent='Bağlıdır';}}
catch(e){if(m===nov)d.textContent='Əlaqə yoxdur';}
clearTimeout(t);};
document.getElementById('a1').onclick=()=>get('/set?n=0&s=1');
document.getElementById('a0').onclick=()=>get('/set?n=0&s=0');
ciz();get('/state');setInterval(()=>get('/state'),4000);
</script></body></html>)HTML";

void releYaz(int i, bool yan);
void veziyyetGonder();
void deyis();
void anaSehife();

void releYaz(int i, bool yan) {
  digitalWrite(PINLER[i], (yan != AKTIV_LOW) ? HIGH : LOW);
  indiki[i] = yan;
}

void veziyyetGonder() {
  String s = "[";
  for (int i = 0; i < 4; i++) {
    if (i) s += ",";
    s += hedef[i] ? "1" : "0";
  }
  s += "]";
  server.send(200, "application/json", s);
}

void deyis() {
  int n = server.arg("n").toInt();      // 0 = hamisi, 1-4 = direk
  String s = server.arg("s");
  if (!server.hasArg("n") || n < 0 || n > 4 || (s != "0" && s != "1")) {
    server.send(400, "text/plain", "Sehv emr");
    return;
  }
  for (int i = 0; i < 4; i++) {
    if (n == 0 || n == i + 1) hedef[i] = (s == "1");
  }
  veziyyetGonder();
}

void anaSehife() {
  server.send_P(200, "text/html; charset=utf-8", SEHIFE);
}

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < 4; i++) {
    gpio_set_level((gpio_num_t)PINLER[i], AKTIV_LOW ? 1 : 0);
    pinMode(PINLER[i], OUTPUT);
    releYaz(i, false);
  }
  WiFi.mode(WIFI_AP);
  WiFi.softAP(WIFI_AD, WIFI_PAROL);
  Serial.println(WiFi.softAPIP());

  server.on("/", anaSehife);
  server.on("/state", veziyyetGonder);
  server.on("/set", deyis);
  server.begin();
}

void loop() {
  server.handleClient();
  // Releleri bir-bir, fasile ile deyisir
  if (millis() - sonDeyisme >= ARALIQ_MS) {
    for (int i = 0; i < 4; i++) {
      if (indiki[i] != hedef[i]) {
        releYaz(i, hedef[i]);
        sonDeyisme = millis();
        break;
      }
    }
  }
  delay(2);
}
