# recalbox_power — collegamenti

ESP32 DevKit v1 → Recalbox (Raspberry Pi 5)
Tutto isolato con optoisolatori PC817: nessuna massa in comune tra ESP32 e Pi.

## Distinta materiali

| Q.tà | Componente |
|---|---|
| 1 | ESP32 DevKit v1 (30 pin) |
| 3 | Optoisolatore PC817 (oppure 1× PC847 quadruplo) |
| 3 | Resistenza 220 Ω 1/4 W (LED opto lato ESP32) |
| 1 | Resistenza 1 kΩ 1/4 W (LED opto #3 lato Pi) |
| 2 | Pulsante momentaneo NO Ø12 mm da pannello |
| 1 | Alimentatore USB 5 V per l'ESP32 (**separato dal Pi**) |
| — | Cavi Dupont femmina, millefori o PCB |

## 1 — POWER (connettore J2 del Pi 5)

Il J2 è la coppia di pad tra il connettore della batteria RTC e il bordo scheda.
Cortocircuitarli = premere il pulsante di alimentazione onboard.

    ESP32 GPIO25 ──[220Ω]── (1)anodo   PC817 #1   collettore(4) ── J2 pad "segnale"
    ESP32 GND    ────────── (2)catodo             emettitore(3) ── J2 pad "GND"

Per capire quale pad è GND: multimetro in continuità tra un pad e una massa nota
del Pi (pin 6 del GPIO). Se al primo tentativo non funziona, inverti i due fili
del lato collettore/emettitore.

## 2 — RESET (GPIO2 del Pi, pin 3)

Richiede in `/recalbox/share/system/recalbox.conf`:

    system.power.switch=PIN356PUSHRESET

Collegamento:

    ESP32 GPIO26 ──[220Ω]── (1)anodo   PC817 #2   collettore(4) ── Pi pin 3 (GPIO2)
    ESP32 GND    ────────── (2)catodo             emettitore(3) ── Pi pin 9 (GND)

GPIO2 ha il pull-up da 1,8 kΩ integrato sulla scheda: non serve altro.

## 3 — SENSE (rilevamento "Pi alimentato")

    Pi pin 1 (3V3) ──[1kΩ]── (1)anodo  PC817 #3  collettore(4) ── ESP32 GPIO27
    Pi pin 6 (GND) ───────── (2)catodo           emettitore(3) ── ESP32 GND

GPIO27 è configurato INPUT_PULLUP: **LOW = Pi alimentato**.
Quando il Pi è spento la 3V3 cade, l'opto si apre, il pin va HIGH.

## 4 — Pulsanti fisici sull'ESP32

    GPIO32 ── pulsante POWER ── GND
    GPIO33 ── pulsante RESET ── GND

Pressione **breve** = azione corta, pressione **≥ 1 s** = azione lunga
(l'azione lunga scatta subito al raggiungimento del secondo, senza aspettare
il rilascio).

## Riepilogo azioni

| Comando | Impulso | Effetto sul Recalbox |
|---|---|---|
| power_short | 300 ms su J2 | accende se spento, spegne in modo pulito se acceso |
| power_long | 6000 ms su J2 | spegnimento forzato (**può corrompere la SD**) |
| reset_short | 200 ms su GPIO2 | reset del gioco in corso |
| reset_long | 3000 ms su GPIO2 | riavvio di Recalbox |

## Configurazione sketch

Copia `secrets.example.h` in `secrets.h` e inserisci:

- `WIFI_SSID` / `WIFI_PASS`
- `MQTT_HOST` / `MQTT_USER` / `MQTT_PASS` (o `#define USE_MQTT 0` per disattivarlo)
- `RECALBOX_IP` (IP del Raspberry Pi)
- `USE_STATIC_IP` a 1 se vuoi l'IP fisso dell'ESP32

Librerie da installare: **PubSubClient** (Nick O'Leary) ≥ 2.8.

## Uso

- Pagina web: `http://recalbox-power.local/` (o l'IP dell'ESP32)
- API REST: `/api/cmd?a=power_short|power_long|reset_short|reset_long`, `/api/status`
- MQTT: comandi su `recalbox_power/cmd`, stati su `recalbox_power/powered`,
  `recalbox_power/online`, `recalbox_power/last`
- Home Assistant: le entità compaiono da sole via autodiscovery
  (4 button + 2 binary_sensor sotto il dispositivo "Recalbox Power")
- OTA: hostname `recalbox-power`, password `OTA_PASS` scelta in secrets.h

## Avvertenze

1. **Alimenta l'ESP32 con un suo alimentatore.** Se lo alimenti dal Pi, quando
   il Pi è spento l'ESP32 è spento e non lo può riaccendere.
2. Su Raspberry Pi 5 la funzione `PIN356PUSHRESET` di Recalbox usava
   `RPi.GPIO`, che non supporta il chip RP1. Sulle versioni vecchie (9.2.3)
   serviva sostituirla con `rpi-lgpio`. Da verificare sulla versione che installi.
3. GPIO2 e GPIO3 del Pi sono SDA1/SCL1: incompatibili con periferiche I2C.

Ultima modifica: 13/12/2026
