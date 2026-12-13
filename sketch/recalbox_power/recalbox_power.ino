/* ============================================================================
   recalbox_power.ino  -  Controllo Recalbox (Raspberry Pi 5) con ESP32
   ----------------------------------------------------------------------------
   Autore: Massimiliano Sandrin - eMGi.it - Licenza MIT
   Ultima modifica: 13/12/2026
   Board    : ESP32 DevKit v1 (30 pin)  -  Arduino IDE, core esp32 >= 2.0.x
   Libreria : PubSubClient (Nick O'Leary) >= 2.8   [solo se USE_MQTT = 1]

   Cosa fa
     POWER  : impulso sul connettore J2 del Pi 5   -> accende / spegne
     RESET  : impulso su GPIO2 del Pi (pin 3)      -> reset gioco / riavvio
              richiede system.power.switch=PIN356PUSHRESET in recalbox.conf
     STATO  : linea 3V3 del Pi (alimentato) + test porta 22 (sistema avviato)
     2 pulsanti fisici: pressione breve = azione corta, lunga = azione lunga
     Pagina web + API REST + MQTT con autodiscovery Home Assistant + OTA

   Tutti i collegamenti verso il Pi passano da optoisolatori PC817:
   nessuna massa in comune, niente back-powering quando il Pi e' spento.
   L'ESP32 va alimentato con un SUO alimentatore, non dal Pi, altrimenti
   quando il Pi e' spento l'ESP32 e' morto e non lo puo' riaccendere.
   ============================================================================ */

#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>

#define USE_MQTT 1
#if USE_MQTT
  #include <PubSubClient.h>
#endif

// ============================== CONFIGURAZIONE ==============================
#include "secrets.h"   // copia secrets.example.h in secrets.h e inserisci i tuoi dati

const uint16_t RECALBOX_PORT = 22;      // SSH: risponde solo a sistema avviato
const uint16_t MQTT_PORT = 1883;
const char*    MQTT_BASE = "recalbox_power";

// IP fisso: imposta USE_STATIC_IP a 1 e gli indirizzi in secrets.h
#ifndef USE_STATIC_IP
  #define USE_STATIC_IP 0
#endif

// ================================== PIN =====================================
const uint8_t PIN_OPTO_POWER = 25;   // -> PC817 #1 -> J2 del Pi 5
const uint8_t PIN_OPTO_RESET = 26;   // -> PC817 #2 -> pin 3 (GPIO2) del Pi
const uint8_t PIN_SENSE      = 27;   // <- PC817 #3 dalla 3V3 del Pi (LOW = ON)
const uint8_t PIN_BTN_POWER  = 32;   // pulsante fisico verso GND
const uint8_t PIN_BTN_RESET  = 33;   // pulsante fisico verso GND
const uint8_t PIN_LED        = 2;    // LED blu onboard DevKit v1

// =============================== TEMPI (ms) =================================
const uint16_t PULSE_POWER_SHORT = 300;    // accensione / spegnimento pulito
const uint16_t PULSE_POWER_LONG  = 6000;   // spegnimento forzato
const uint16_t PULSE_RESET_SHORT = 200;    // reset del gioco
const uint16_t PULSE_RESET_LONG  = 3000;   // riavvio Recalbox
const uint16_t BTN_LONG_MS       = 1000;   // soglia pressione lunga
const uint16_t BTN_DEBOUNCE_MS   = 40;
const uint32_t CHECK_EVERY_MS    = 10000;  // intervallo test porta SSH

// ============================= STATO GLOBALE ================================
WebServer server(80);
#if USE_MQTT
  WiFiClient   mqttNet;
  PubSubClient mqtt(mqttNet);
  uint32_t     lastMqttTry = 0;
#endif

bool     piPowered = false;          // dalla linea 3V3 del Pi
bool     piOnline  = false;          // dalla porta 22
uint32_t lastCheck = 0;
char     lastAction[32] = "-";

struct Pulse { uint8_t pin; uint32_t endAt; bool active; };
Pulse pulsePower = { PIN_OPTO_POWER, 0, false };
Pulse pulseReset = { PIN_OPTO_RESET, 0, false };

struct Button { uint8_t pin; uint32_t downAt; bool down; bool fired; };
Button btnPower = { PIN_BTN_POWER, 0, false, false };
Button btnReset = { PIN_BTN_RESET, 0, false, false };

// prototipi
bool handleAction(const String& a);
void publishState();
void refreshStatus();

// ======================== IMPULSI (non bloccanti) ===========================
void startPulse(Pulse &p, uint16_t ms, const char* label) {
  if (p.active) return;                       // impulso gia' in corso
  digitalWrite(p.pin, HIGH);
  p.endAt  = millis() + ms;
  p.active = true;
  strncpy(lastAction, label, sizeof(lastAction) - 1);
  lastAction[sizeof(lastAction) - 1] = '\0';
  Serial.printf("[AZIONE] %s (%u ms)\n", label, ms);
}

void servicePulse(Pulse &p) {
  if (p.active && (int32_t)(millis() - p.endAt) >= 0) {
    digitalWrite(p.pin, LOW);
    p.active = false;
  }
}

void doPowerShort() { startPulse(pulsePower, PULSE_POWER_SHORT, "power breve"); }
void doPowerLong()  { startPulse(pulsePower, PULSE_POWER_LONG,  "power lungo"); }
void doResetShort() { startPulse(pulseReset, PULSE_RESET_SHORT, "reset breve"); }
void doResetLong()  { startPulse(pulseReset, PULSE_RESET_LONG,  "reset lungo"); }

bool handleAction(const String& a) {
  if (a == "power_short") { doPowerShort(); return true; }
  if (a == "power_long")  { doPowerLong();  return true; }
  if (a == "reset_short") { doResetShort(); return true; }
  if (a == "reset_long")  { doResetLong();  return true; }
  return false;
}

// ================================ PULSANTI ==================================
void serviceButton(Button &b, void (*shortFn)(), void (*longFn)()) {
  bool     pressed = (digitalRead(b.pin) == LOW);
  uint32_t now     = millis();

  if (pressed && !b.down) {                       // fronte di discesa
    b.down   = true;
    b.fired  = false;
    b.downAt = now;
  }
  else if (pressed && b.down && !b.fired && (now - b.downAt) >= BTN_LONG_MS) {
    longFn();                                     // scatta a 1 s, senza aspettare
    b.fired = true;
  }
  else if (!pressed && b.down) {                  // rilascio
    if (!b.fired && (now - b.downAt) >= BTN_DEBOUNCE_MS) shortFn();
    b.down  = false;
    b.fired = false;
  }
}

// ========================= STATO DEL RECALBOX ===============================
bool testPort() {
  WiFiClient c;
  bool ok = c.connect(RECALBOX_IP, RECALBOX_PORT, 2000);
  c.stop();
  return ok;
}

void refreshStatus() {
  bool powered = (digitalRead(PIN_SENSE) == LOW);
  bool online  = testPort();
  bool changed = (powered != piPowered) || (online != piOnline);
  piPowered = powered;
  piOnline  = online;
  digitalWrite(PIN_LED, piOnline ? HIGH : LOW);
  if (changed) {
    Serial.printf("[STATO] alimentato=%d avviato=%d\n", piPowered, piOnline);
    publishState();
  }
}

// ============================== PAGINA WEB ==================================
const char PAGE[] PROGMEM = R"HTML(<!doctype html><html lang=it><head>
<meta charset=utf-8><meta name=viewport content="width=device-width,initial-scale=1">
<title>Recalbox</title><style>
body{font-family:system-ui,sans-serif;background:#14161a;color:#e8e8ea;margin:0;
padding:24px;max-width:520px}h1{font-size:20px;margin:0 0 4px}
small{color:#9aa0a6}.s{display:flex;gap:10px;margin:18px 0;flex-wrap:wrap}
.p{padding:6px 12px;border-radius:999px;font-size:13px;background:#23262d}
.on{background:#1d4a2a;color:#7ee29b}.off{background:#4a1d1d;color:#e29b9b}
button{width:100%;padding:16px;margin:8px 0;font-size:16px;border:0;
border-radius:10px;background:#2b6cb0;color:#fff;cursor:pointer}
button:active{opacity:.6}button.d{background:#8a3b3b}
#la{color:#9aa0a6;font-size:13px;margin-top:16px}
</style></head><body>
<h1>Recalbox</h1><small>controllo accensione</small>
<div class=s><span class=p id=pw>alimentazione ?</span>
<span class=p id=ol>sistema ?</span></div>
<button onclick="c('power_short')">Accendi / Spegni</button>
<button onclick="c('reset_short')">Reset gioco</button>
<button onclick="c('reset_long')">Riavvia Recalbox</button>
<button class=d onclick="if(confirm('Spegnimento forzato: puo corrompere la SD. Procedo?'))c('power_long')">Spegnimento forzato</button>
<div id=la>ultima azione: -</div>
<script>
function c(x){fetch('/api/cmd?a='+x).then(function(){setTimeout(s,400)})}
function s(){fetch('/api/status').then(function(r){return r.json()}).then(function(j){
pw.className='p '+(j.powered?'on':'off');
pw.textContent='alimentazione '+(j.powered?'ON':'OFF');
ol.className='p '+(j.online?'on':'off');
ol.textContent='sistema '+(j.online?'avviato':'fermo');
la.textContent='ultima azione: '+j.last})}
s();setInterval(s,3000);
</script></body></html>)HTML";

void handleRoot() { server.send_P(200, "text/html", PAGE); }

void handleStatus() {
  char buf[160];
  snprintf(buf, sizeof(buf), "{\"powered\":%s,\"online\":%s,\"last\":\"%s\"}",
           piPowered ? "true" : "false", piOnline ? "true" : "false", lastAction);
  server.send(200, "application/json", buf);
}

void handleCmd() {
  if (handleAction(server.arg("a"))) server.send(200, "application/json", "{\"ok\":true}");
  else                               server.send(400, "application/json", "{\"ok\":false}");
}

// ================ MQTT + AUTODISCOVERY HOME ASSISTANT =======================
#if USE_MQTT

String topicOf(const char* leaf) { return String(MQTT_BASE) + "/" + leaf; }

String deviceBlock() {
  return String("\"device\":{\"identifiers\":[\"") + MQTT_BASE +
         "\"],\"name\":\"Recalbox Power\",\"manufacturer\":\"eMGi.it\","
         "\"model\":\"ESP32 DevKit v1\"}";
}

void publishBig(const String& t, const String& payload) {
  mqtt.beginPublish(t.c_str(), payload.length(), true);
  mqtt.print(payload);
  mqtt.endPublish();
}

void discoveryButton(const char* id, const char* name, const char* icon) {
  String cfg = String("{\"name\":\"") + name + "\","
             + "\"unique_id\":\"" + MQTT_BASE + "_" + id + "\","
             + "\"command_topic\":\"" + topicOf("cmd") + "\","
             + "\"payload_press\":\"" + id + "\","
             + "\"icon\":\"mdi:" + icon + "\","
             + "\"availability_topic\":\"" + topicOf("status") + "\","
             + deviceBlock() + "}";
  publishBig(String("homeassistant/button/") + MQTT_BASE + "_" + id + "/config", cfg);
}

void discoverySensor(const char* id, const char* name, const char* devclass) {
  String cfg = String("{\"name\":\"") + name + "\","
             + "\"unique_id\":\"" + MQTT_BASE + "_" + id + "\","
             + "\"state_topic\":\"" + topicOf(id) + "\","
             + "\"device_class\":\"" + devclass + "\","
             + "\"availability_topic\":\"" + topicOf("status") + "\","
             + deviceBlock() + "}";
  publishBig(String("homeassistant/binary_sensor/") + MQTT_BASE + "_" + id + "/config", cfg);
}

void publishDiscovery() {
  discoveryButton("power_short", "Recalbox accendi/spegni",      "power");
  discoveryButton("power_long",  "Recalbox spegnimento forzato", "power-off");
  discoveryButton("reset_short", "Recalbox reset gioco",         "restart");
  discoveryButton("reset_long",  "Recalbox riavvia",             "restart-alert");
  discoverySensor("powered", "Recalbox alimentato", "power");
  discoverySensor("online",  "Recalbox avviato",    "connectivity");
}

void publishState() {
  if (!mqtt.connected()) return;
  mqtt.publish(topicOf("powered").c_str(), piPowered ? "ON" : "OFF", true);
  mqtt.publish(topicOf("online").c_str(),  piOnline  ? "ON" : "OFF", true);
  mqtt.publish(topicOf("last").c_str(),    lastAction,               true);
}

void mqttCallback(char* t, byte* p, unsigned int len) {
  String payload;
  for (unsigned int i = 0; i < len; i++) payload += (char)p[i];
  Serial.printf("[MQTT] %s -> %s\n", t, payload.c_str());
  handleAction(payload);
}

void mqttConnect() {
  if (mqtt.connected() || (millis() - lastMqttTry) < 5000) return;
  lastMqttTry = millis();
  String lwt = topicOf("status");
  if (mqtt.connect(HOSTNAME, MQTT_USER, MQTT_PASS, lwt.c_str(), 0, true, "offline")) {
    mqtt.publish(lwt.c_str(), "online", true);
    mqtt.subscribe(topicOf("cmd").c_str());
    publishDiscovery();
    publishState();
    Serial.println("[MQTT] connesso");
  }
}

#else   // ---- MQTT disattivato: stub per non rompere le chiamate ----
void publishState() {}
#endif

// ================================= SETUP ====================================
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n[BOOT] recalbox_power");

  pinMode(PIN_OPTO_POWER, OUTPUT); digitalWrite(PIN_OPTO_POWER, LOW);
  pinMode(PIN_OPTO_RESET, OUTPUT); digitalWrite(PIN_OPTO_RESET, LOW);
  pinMode(PIN_LED,        OUTPUT); digitalWrite(PIN_LED,        LOW);
  pinMode(PIN_SENSE,      INPUT_PULLUP);
  pinMode(PIN_BTN_POWER,  INPUT_PULLUP);
  pinMode(PIN_BTN_RESET,  INPUT_PULLUP);

  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  WiFi.setSleep(false);
#if USE_STATIC_IP
  WiFi.config(STATIC_IP, STATIC_GW, STATIC_MASK, STATIC_DNS);
#endif
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("[WiFi] connessione");
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - t0) < 20000) {
    delay(300);
    Serial.print('.');
  }
  Serial.printf("\n[WiFi] IP %s\n", WiFi.localIP().toString().c_str());

  if (MDNS.begin(HOSTNAME)) MDNS.addService("http", "tcp", 80);

  ArduinoOTA.setHostname(HOSTNAME);
  ArduinoOTA.setPassword(OTA_PASS);
  ArduinoOTA.begin();

  server.on("/",           handleRoot);
  server.on("/api/status", handleStatus);
  server.on("/api/cmd",    handleCmd);
  server.begin();
  Serial.printf("[WEB] http://%s.local/\n", HOSTNAME);

#if USE_MQTT
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(mqttCallback);
  mqtt.setBufferSize(1024);          // le config di discovery superano i 256 B
#endif

  refreshStatus();
}

// ================================== LOOP ====================================
void loop() {
  ArduinoOTA.handle();
  server.handleClient();

  servicePulse(pulsePower);
  servicePulse(pulseReset);

  serviceButton(btnPower, doPowerShort, doPowerLong);
  serviceButton(btnReset, doResetShort, doResetLong);

#if USE_MQTT
  mqttConnect();
  mqtt.loop();
#endif

  if ((millis() - lastCheck) >= CHECK_EVERY_MS) {
    lastCheck = millis();
    refreshStatus();
  }

  if (WiFi.status() != WL_CONNECTED) {
    static uint32_t lastRetry = 0;
    if ((millis() - lastRetry) > 15000) {
      lastRetry = millis();
      Serial.println("[WiFi] riconnessione");
      WiFi.reconnect();
    }
  }
}
