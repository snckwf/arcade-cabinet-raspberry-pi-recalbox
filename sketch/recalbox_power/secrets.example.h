// secrets.example.h - copia questo file in secrets.h e metti i tuoi dati.
// secrets.h non va mai pubblicato.
#pragma once
#include <WiFi.h>

const char* WIFI_SSID = "IL_TUO_SSID";
const char* WIFI_PASS = "LA_TUA_PASSWORD";
const char* HOSTNAME  = "recalbox-power";
const char* OTA_PASS  = "LA_TUA_PASSWORD_OTA";

IPAddress   RECALBOX_IP(192, 168, 1, 100);   // IP del Raspberry Pi con Recalbox

const char* MQTT_HOST = "192.168.1.101";     // IP del broker MQTT / Home Assistant
const char* MQTT_USER = "IL_TUO_UTENTE_MQTT";
const char* MQTT_PASS = "LA_TUA_PASSWORD_MQTT";

// IP fisso dell'ESP32 (usato solo se USE_STATIC_IP = 1)
#define USE_STATIC_IP 0
IPAddress STATIC_IP  (192, 168, 1, 102);
IPAddress STATIC_GW  (192, 168, 1, 1);
IPAddress STATIC_MASK(255, 255, 255, 0);
IPAddress STATIC_DNS (192, 168, 1, 1);
