# Arcade cabinet with Raspberry Pi 5 and Recalbox

> 📖 **Full article with step-by-step explanations (in Italian):**  
> **[Cabinato arcade con Raspberry Pi 5 e Recalbox - www.emgi.it](https://www.emgi.it/2026/12/13/cabinato-arcade-raspberry-pi-5-recalbox/)**
>
> More electronics, Arduino, ESP32, Home Assistant and 3D printing projects at **[www.emgi.it](https://www.emgi.it)**

![Arcade cabinet with Raspberry Pi 5 and Recalbox](images/cover.png)

A **two-player upright arcade cabinet** made of 18 mm pine boards, with a **Raspberry Pi 5** running Recalbox (compatible with Recalbox), a 17.3" monitor, 2×50 W audio, **WS2812B LED lights** driven by an Arduino Uno and a **clean power on/off button** (optionally controlled by an ESP32 from your phone and Home Assistant). All control panels, trims and edge profiles are **3D printed**. The cabinet sits on a base unit with wheels and the two parts come apart with two toggle latches. The base unit holds **no electronics**: a removable shelf splits it into an upper storage space for controllers and cables and a lower compartment to keep anything out of sight. All electronics, power supplies included, sit inside the cabinet.

## What's in this repository

| Folder | What it contains |
|---|---|
| [`docs/`](docs/) | 4 assembly guides as HTML pages (in Italian, with a picture for every step) and 4 wiring diagrams |
| [`stl/`](stl/) | All printed parts, in 4 folders; `_xN` in the name = how many to print |
| [`sketch/`](sketch/) | `Neopixel_Arcade` (Arduino Uno, 4×50 WS2812B, 29 light effects) and the **optional** `recalbox_power` (ESP32 + PC817: power, reset, web page, MQTT/Home Assistant, OTA) |

## What it does

- **2 players**: 8-way joystick, 4 action buttons, L1 on the front, START and SELECT (coin) each, plus a central **HOTKEY** button
- **Raspberry Pi 5 with Recalbox**: arcade, consoles and home computers in one menu
- **2×50 W amplifier** and two 160 mm speakers in the head
- **4 WS2812B strips** in the marquee with 29 random light effects
- **2 front USB ports** for USB controllers (also with analog sticks) or phone charging
- **Ethernet or WiFi**: Ethernet is faster to copy games and music
- **Clean shutdown with the button**: Recalbox runs from a microSD card and cutting power while it writes can corrupt it. The button is wired to the Pi 5 power header (J2): a short press powers on or shuts down cleanly, a 6 s press forces it off
- **Optional ESP32**: presses J2 through a PC817 optocoupler and reads the Pi state, so you can also power the cabinet on and off from a web page, your phone or Home Assistant (MQTT). The cabinet works fine without it

## What you can play

Recalbox brings many emulators into one menu. On a cabinet like this the best ones are **MAME and FinalBurn Neo** (the old coin-op games from bars and arcades), **Neo Geo**, 8/16-bit consoles (NES, SNES, Master System, Mega Drive, PC Engine), PlayStation and Saturn (use a USB controller in the front ports for analog sticks) and home computers (C64, Amiga, ZX Spectrum). ROMs are not included: use only games you own. Joystick, controller and audio setup are explained in the [Recalbox article (in Italian)](https://www.emgi.it/2026/10/04/recalbox-raspberry-pi-guida-installazione-scraper-retroachievements/).

## Where to buy the electronics

- **Amazon**: higher prices, fast delivery.
- **AliExpress**: much lower prices (joysticks, buttons, LED strips, LM2596, ESP32, amplifier), long delivery; EU warehouses or bundle deals avoid customs duties.

Rough total: 600-800 EUR, about 190 EUR of it for the wood.

## Raspberry Pi 5 case

Use an **aluminium case** that works as a heatsink: inside the cabinet the Pi 5 gets little fresh air. The printed `porta_raspberry_con_ventola` holder (with a 40 mm fan) fits my case; if yours is different, measure it with a caliper and redesign the holder, for example in FreeCAD with help from Claude. Edge profiles are **glued** with black silicone, held with masking tape while it cures.

## Button mapping

| Button | Encoder input | Recalbox |
|---|---|---|
| Lower row left / right | 2 / 1 | B / A |
| Upper row left / right | 4 / 3 | Y / X |
| Front button | 5 | L1 |
| Service 1 / 2 | 9 / 10 | SELECT / START |
| Central button (P1 only) | 12 | HOTKEY |

HOTKEY + START quits the game, HOTKEY + B opens the RetroArch menu, HOTKEY + Y / X saves / loads.

Last modified: 15/12/2026

## Getting started

1. Cut the 21 pine boards (1000×400×18) and 5 battens (40×20×2000) following [guide 1](https://www.emgi.it/wp-content/uploads/2026/12/cabinato-arcade-guida-1-legno.html) (`docs/guida_1_legno.html`), glue with black silicone and screw with 3.5×35 countersunk screws, always pre-drilling 3 mm. Where two boards meet only edge to edge (cabinet base/wedge/side, floor, roof, base top), reinforce the joint from the inside with 150 mm batten offcuts screwed from the batten into the wood (10 in total: 6 from the leftover battens, 4 from a sixth batten; shown in guide 1). Spray-paint the outside black (outdoors).
2. Print the parts in `stl/` (colors and settings in `docs/guida_2_pezzi_stampati.html`; bumpers in TPU).
3. Mount the components and wire everything with guides 3 and 4.
4. Only if you add the optional ESP32: for `recalbox_power`, copy `secrets.example.h` to `secrets.h` and fill in your data (never publish `secrets.h`).
5. Install Recalbox: see the [Recalbox article (in Italian)](https://www.emgi.it/2026/10/04/recalbox-raspberry-pi-guida-installazione-scraper-retroachievements/).

💡 **You don't need to know how to program: ask Claude.** Attach the sketches to a chat with Claude and ask for help to configure, compile and upload them, one step at a time.

Want a home-made controller for the front USB ports? See the [USB controller with Raspberry Pico (in Italian)](https://www.emgi.it/2026/10/20/controller-usb-raspberry-pico-recalbox-stampato-3d/).

## License

- Code: [MIT](LICENSE)
- 3D models, diagrams, guides and images: [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)

Recalbox, Raspberry Pi and Arduino are trademarks of their owners; this project is only compatible with them.

---

**Author:** Massimiliano Sandrin - **[eMGi.it](https://www.emgi.it)** · Questions and comments below the article on the website.
