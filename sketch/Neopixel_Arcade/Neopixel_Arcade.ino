// ============================================================
// Neopixel_Arcade - Giochi di luce per cabinato arcade
// Autore: Massimiliano Sandrin - eMGi.it - Licenza MIT
// Ultima modifica: 13/12/2026
// Arduino UNO + 4 strisce WS2812B da 50 pixel
// Pin 4 = striscia in alto, poi 5, 6, 7 (in basso)
// 29 effetti eseguiti in sequenza casuale, durata casuale 2-8 s
// Alimentazione: LM2596 a 5V (max ~2A continui) -> limite 1800 mA
// Libreria richiesta: FastLED (Gestione librerie -> "FastLED")
//
// Per disattivare un effetto: togli il suo case dallo switch e
// abbassa NUM_EFFECTS (gli effetti devono restare numerati 0..N-1).
// ============================================================

#include <FastLED.h>

#define NUM_ROWS   4
#define NUM_COLS   50
#define NUM_LEDS   (NUM_ROWS * NUM_COLS)

#define PIN_ROW0   4    // striscia in alto
#define PIN_ROW1   5
#define PIN_ROW2   6
#define PIN_ROW3   7    // striscia in basso

// 0 = tutte le strisce partono dallo stesso lato (cablaggio dritto)
// 1 = righe dispari (1 e 3) montate al contrario (cablaggio a serpentina)
#define SERPENTINA 0

#define BRIGHTNESS     150
// LM2596: 3A di picco ma ~2A continui reali (col dissipatore).
// 1800 mA per i LED + margine per Arduino sullo stesso rail.
#define MAX_MILLIAMPS  1800

CRGB leds[NUM_LEDS];

// ------------------------------------------------------------
// Indice pixel: riga r (0 = alto), colonna c (0 = inizio striscia)
// ------------------------------------------------------------
uint16_t XY(uint8_t r, uint8_t c) {
#if SERPENTINA
  if (r & 1) c = NUM_COLS - 1 - c;
#endif
  return (uint16_t)r * NUM_COLS + c;
}

// Scrittura sicura: coordinate fuori dal pannello vengono ignorate.
// Usare SEMPRE queste due funzioni quando r/c derivano da calcoli.
inline void setPix(int16_t r, int16_t c, const CRGB &col) {
  if (r < 0 || r >= NUM_ROWS || c < 0 || c >= NUM_COLS) return;
  leds[XY((uint8_t)r, (uint8_t)c)] = col;
}

inline void addPix(int16_t r, int16_t c, const CRGB &col) {
  if (r < 0 || r >= NUM_ROWS || c < 0 || c >= NUM_COLS) return;
  leds[XY((uint8_t)r, (uint8_t)c)] += col;
}

#define NUM_EFFECTS 29
int8_t lastEffect = -1;

void setup() {
  FastLED.addLeds<WS2812B, PIN_ROW0, GRB>(leds, 0 * NUM_COLS, NUM_COLS);
  FastLED.addLeds<WS2812B, PIN_ROW1, GRB>(leds, 1 * NUM_COLS, NUM_COLS);
  FastLED.addLeds<WS2812B, PIN_ROW2, GRB>(leds, 2 * NUM_COLS, NUM_COLS);
  FastLED.addLeds<WS2812B, PIN_ROW3, GRB>(leds, 3 * NUM_COLS, NUM_COLS);

  FastLED.setBrightness(BRIGHTNESS);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, MAX_MILLIAMPS);
  FastLED.clear(true);

  // Seed a 32 bit dal rumore di A0 (lasciare A0 scollegato!)
  uint32_t seed = 0;
  for (uint8_t i = 0; i < 32; i++) {
    seed = (seed << 1) | (analogRead(A0) & 0x01);
    delay(1);
  }
  randomSeed(seed ^ micros());
}

void loop() {
  // Scegli un effetto diverso dal precedente
  int8_t e;
  do {
    e = random(NUM_EFFECTS);
  } while (e == lastEffect);
  lastEffect = e;

  unsigned long durata = random(2000, 8001);  // 2-8 secondi

  FastLED.clear(true);

  switch (e) {
    case 0:  rainbowWave(durata);   break;
    case 1:  cometScan(durata);     break;
    case 2:  theaterChase(durata);  break;
    case 3:  colorWipe(durata);     break;
    case 4:  fireRows(durata);      break;
    case 5:  pacmanChase(durata);   break;
    case 6:  vuMeter(durata);       break;
    case 7:  matrixRain(durata);    break;
    case 8:  breathe(durata);       break;
    case 9:  confetti(durata);      break;
    case 10: snakeTrail(durata);    break;
    case 11: fireworks(durata);     break;
    case 12: twinkleStars(durata);  break;
    case 13: sinelonRows(durata);   break;
    case 14: paletteWaves(durata);  break;
    case 15: checkerBlink(durata);  break;
    case 16: spaceInvaders(durata); break;
    case 17: pongMatch(durata);     break;
    case 18: plasma(durata);        break;
    case 19: juggle(durata);        break;
    case 20: bpmPulse(durata);      break;
    case 21: lightning(durata);     break;
    case 22: policeStrobe(durata);  break;
    case 23: ripple(durata);        break;
    case 24: barberPole(durata);    break;
    case 25: tetrisStack(durata);   break;
    case 26: warpStars(durata);     break;
    case 27: dnaHelix(durata);      break;
    case 28: glitchBands(durata);   break;
  }
}

// ------------------------------------------------------------
// 0) Arcobaleno che scorre orizzontalmente
// ------------------------------------------------------------
void rainbowWave(unsigned long dur) {
  unsigned long t0 = millis();
  uint8_t offset = 0;
  while (millis() - t0 < dur) {
    for (uint8_t r = 0; r < NUM_ROWS; r++) {
      for (uint8_t c = 0; c < NUM_COLS; c++) {
        leds[XY(r, c)] = CHSV(offset + c * 5 + r * 32, 255, 255);
      }
    }
    FastLED.show();
    offset += 3;
    delay(20);
  }
}

// ------------------------------------------------------------
// 1) Comete che rimbalzano (stile Supercar), una per riga
// ------------------------------------------------------------
void cometScan(unsigned long dur) {
  unsigned long t0 = millis();
  uint8_t hue = random(256);
  while (millis() - t0 < dur) {
    fadeToBlackBy(leds, NUM_LEDS, 45);
    for (uint8_t r = 0; r < NUM_ROWS; r++) {
      // onda triangolare sfasata per riga
      uint16_t t = (millis() / 12 + r * 25) % (2 * (NUM_COLS - 1));
      uint8_t pos = (t < NUM_COLS) ? t : (2 * (NUM_COLS - 1) - t);
      setPix(r, pos, CHSV(hue + r * 40, 255, 255));
    }
    FastLED.show();
    delay(10);
  }
}

// ------------------------------------------------------------
// 2) Theater chase (luci da insegna, tipo tendone del circo)
// ------------------------------------------------------------
void theaterChase(unsigned long dur) {
  unsigned long t0 = millis();
  uint8_t hue = random(256);
  uint8_t step = 0;
  while (millis() - t0 < dur) {
    for (uint8_t r = 0; r < NUM_ROWS; r++) {
      for (uint8_t c = 0; c < NUM_COLS; c++) {
        leds[XY(r, c)] = ((c + step + r) % 3 == 0) ? CRGB(CHSV(hue, 255, 255)) : CRGB(CRGB::Black);
      }
    }
    FastLED.show();
    step++;
    if (step % 15 == 0) hue += 40;   // cambia colore ogni tanto
    delay(80);
  }
}

// ------------------------------------------------------------
// 3) Color wipe: righe che si riempiono in direzioni alternate
// ------------------------------------------------------------
void colorWipe(unsigned long dur) {
  unsigned long t0 = millis();
  while (millis() - t0 < dur) {
    CRGB col = CHSV(random(256), 255, 255);
    for (uint8_t c = 0; c < NUM_COLS && (millis() - t0 < dur); c++) {
      for (uint8_t r = 0; r < NUM_ROWS; r++) {
        // righe pari da sinistra, dispari da destra
        uint8_t cc = (r % 2 == 0) ? c : (NUM_COLS - 1 - c);
        leds[XY(r, cc)] = col;
      }
      FastLED.show();
      delay(15);
    }
  }
}

// ------------------------------------------------------------
// 4) Fuoco orizzontale, una fiamma indipendente per riga
// ------------------------------------------------------------
void fireRows(unsigned long dur) {
  static byte heat[NUM_ROWS][NUM_COLS];
  memset(heat, 0, sizeof(heat));
  unsigned long t0 = millis();
  while (millis() - t0 < dur) {
    for (uint8_t r = 0; r < NUM_ROWS; r++) {
      // raffreddamento
      for (uint8_t c = 0; c < NUM_COLS; c++) {
        heat[r][c] = qsub8(heat[r][c], random(0, 12));
      }
      // il calore si propaga da sinistra verso destra
      for (int8_t c = NUM_COLS - 1; c >= 2; c--) {
        heat[r][c] = (heat[r][c - 1] + heat[r][c - 2] + heat[r][c - 2]) / 3;
      }
      // scintille casuali all'inizio della riga
      if (random(256) < 130) {
        uint8_t c = random(4);
        heat[r][c] = qadd8(heat[r][c], random(160, 255));
      }
      for (uint8_t c = 0; c < NUM_COLS; c++) {
        leds[XY(r, c)] = HeatColor(heat[r][c]);
      }
    }
    FastLED.show();
    delay(30);
  }
}

// ------------------------------------------------------------
// 5) Pac-Man che mangia i puntini inseguito dai fantasmi
// ------------------------------------------------------------
void pacmanChase(unsigned long dur) {
  const CRGB ghost[4] = { CRGB(255, 0, 0), CRGB(255, 80, 160),
                          CRGB(0, 255, 255), CRGB(255, 120, 0) };
  unsigned long t0 = millis();
  int16_t pos = -12;
  uint8_t frame = 0;
  while (millis() - t0 < dur) {
    FastLED.clear();
    for (uint8_t r = 0; r < NUM_ROWS; r++) {
      // puntini davanti a Pac-Man
      for (uint8_t c = 0; c < NUM_COLS; c++) {
        if ((int16_t)c > pos && c % 5 == 2) leds[XY(r, c)] = CRGB(60, 60, 40);
      }
      // Pac-Man (giallo, lampeggia per simulare la bocca)
      if (frame % 2 == 0) setPix(r, pos, CRGB(255, 220, 0));
      // fantasmi al seguito
      setPix(r, pos - 4 - 2 * r, ghost[r]);
    }
    FastLED.show();
    frame++;
    pos++;
    if (pos > NUM_COLS + 12) pos = -12;
    delay(70);
  }
}

// ------------------------------------------------------------
// 6) VU meter: barre che pulsano dal centro verso i lati
// ------------------------------------------------------------
void vuMeter(unsigned long dur) {
  unsigned long t0 = millis();
  uint8_t level[NUM_ROWS] = { 10, 14, 8, 12 };
  while (millis() - t0 < dur) {
    FastLED.clear();
    for (uint8_t r = 0; r < NUM_ROWS; r++) {
      // random walk del livello (2 - NUM_COLS/2)
      int16_t l = (int16_t)level[r] + random(-4, 5);
      level[r] = constrain(l, 2, NUM_COLS / 2);
      for (uint8_t i = 0; i < level[r]; i++) {
        // verde -> giallo -> rosso man mano che si allarga
        CRGB col = CHSV(map(i, 0, NUM_COLS / 2, 96, 0), 255, 255);
        setPix(r, NUM_COLS / 2 + i, col);
        setPix(r, NUM_COLS / 2 - 1 - i, col);
      }
    }
    FastLED.show();
    delay(60);
  }
}

// ------------------------------------------------------------
// 7) Pioggia in verticale (gocce che cadono dalla riga in alto)
// ------------------------------------------------------------
void matrixRain(unsigned long dur) {
  const uint8_t MAX_DROPS = 12;
  int8_t  dropRow[MAX_DROPS];
  uint8_t dropCol[MAX_DROPS];
  uint8_t dropHue[MAX_DROPS];
  for (uint8_t i = 0; i < MAX_DROPS; i++) dropRow[i] = -1;  // inattiva

  unsigned long t0 = millis();
  while (millis() - t0 < dur) {
    fadeToBlackBy(leds, NUM_LEDS, 90);
    for (uint8_t i = 0; i < MAX_DROPS; i++) {
      if (dropRow[i] < 0) {
        // nuova goccia con una certa probabilita'
        if (random(10) < 3) {
          dropRow[i] = 0;
          dropCol[i] = random(NUM_COLS);
          dropHue[i] = random(256);
        }
      } else {
        setPix(dropRow[i], dropCol[i], CHSV(dropHue[i], 200, 255));
        dropRow[i]++;
        if (dropRow[i] >= NUM_ROWS) dropRow[i] = -1;
      }
    }
    FastLED.show();
    delay(70);
  }
}

// ------------------------------------------------------------
// 8) Respiro: tutto il pannello pulsa cambiando lentamente colore
// ------------------------------------------------------------
void breathe(unsigned long dur) {
  unsigned long t0 = millis();
  uint8_t hue = random(256);
  while (millis() - t0 < dur) {
    uint8_t v = beatsin8(12, 30, 255);   // 12 respiri al minuto
    fill_solid(leds, NUM_LEDS, CHSV(hue, 255, v));
    FastLED.show();
    hue += 1;
    delay(20);
  }
}

// ------------------------------------------------------------
// 9) Coriandoli: lampi colorati casuali che si dissolvono
// ------------------------------------------------------------
void confetti(unsigned long dur) {
  unsigned long t0 = millis();
  while (millis() - t0 < dur) {
    fadeToBlackBy(leds, NUM_LEDS, 12);
    for (uint8_t i = 0; i < 4; i++) {
      leds[random(NUM_LEDS)] = CHSV(random(256), 200 + random(56), 255);
    }
    FastLED.show();
    delay(25);
  }
}

// ------------------------------------------------------------
// 10) Serpente: percorre tutte le righe a serpentina con coda
// ------------------------------------------------------------
void snakeTrail(unsigned long dur) {
  unsigned long t0 = millis();
  uint16_t p = 0;
  uint8_t hue = random(256);
  while (millis() - t0 < dur) {
    fadeToBlackBy(leds, NUM_LEDS, 30);
    // percorso a serpentina: righe pari ->, righe dispari <-
    uint8_t r = p / NUM_COLS;
    uint8_t c = (r % 2 == 0) ? (p % NUM_COLS) : (NUM_COLS - 1 - p % NUM_COLS);
    setPix(r, c, CHSV(hue, 255, 255));
    p++;
    if (p >= NUM_LEDS) { p = 0; hue += 60; }
    FastLED.show();
    delay(12);
  }
}

// ------------------------------------------------------------
// 11) Fuochi d'artificio: esplosioni che si allargano
// ------------------------------------------------------------
void fireworks(unsigned long dur) {
  unsigned long t0 = millis();
  while (millis() - t0 < dur) {
    int16_t er  = random(NUM_ROWS);
    int16_t ec  = random(8, NUM_COLS - 8);
    uint8_t hue = random(256);
    // esplosione: raggio crescente sulla riga colpita e su quelle vicine
    for (uint8_t raggio = 0; raggio < 12 && (millis() - t0 < dur); raggio++) {
      fadeToBlackBy(leds, NUM_LEDS, 70);
      for (int16_t rr = er - 1; rr <= er + 1; rr++) {
        if (rr < 0 || rr >= NUM_ROWS) continue;
        uint8_t rad = (rr == er) ? raggio : raggio / 2;  // righe vicine piu' corte
        uint8_t v = 255 - raggio * 18;
        setPix(rr, ec - rad, CHSV(hue + raggio * 6, 255, v));
        setPix(rr, ec + rad, CHSV(hue + raggio * 6, 255, v));
      }
      // scintille residue  <-- QUI stava il bug: colonna poteva essere negativa
      if (random(10) < 4) addPix(er, ec + random(-10, 11), CHSV(hue, 100, 150));
      FastLED.show();
      delay(35);
    }
    // dissolvenza tra un'esplosione e l'altra
    for (uint8_t i = 0; i < 8 && (millis() - t0 < dur); i++) {
      fadeToBlackBy(leds, NUM_LEDS, 60);
      FastLED.show();
      delay(25);
    }
  }
}

// ------------------------------------------------------------
// 12) Cielo stellato: stelline fredde che brillano e svaniscono
// ------------------------------------------------------------
void twinkleStars(unsigned long dur) {
  unsigned long t0 = millis();
  while (millis() - t0 < dur) {
    fadeToBlackBy(leds, NUM_LEDS, 6);   // dissolvenza lenta
    if (random(10) < 6) {
      // bianco caldo, bianco freddo o azzurrino
      uint8_t tipo = random(3);
      CRGB col = (tipo == 0) ? CRGB(255, 220, 180) :
                 (tipo == 1) ? CRGB(220, 220, 255) : CRGB(120, 160, 255);
      leds[random(NUM_LEDS)] = col;
    }
    FastLED.show();
    delay(35);
  }
}

// ------------------------------------------------------------
// 13) Sinelon: punti sinusoidali con scia, velocita' diverse
// ------------------------------------------------------------
void sinelonRows(unsigned long dur) {
  unsigned long t0 = millis();
  uint8_t hue = random(256);
  while (millis() - t0 < dur) {
    fadeToBlackBy(leds, NUM_LEDS, 25);
    for (uint8_t r = 0; r < NUM_ROWS; r++) {
      uint8_t pos = beatsin16(20 + r * 7, 0, NUM_COLS - 1, 0, r * 8192);
      setPix(r, pos, CHSV(hue + r * 50, 255, 255));
    }
    FastLED.show();
    hue += 1;
    delay(15);
  }
}

// ------------------------------------------------------------
// 14) Onde di colore con palette (lava, oceano, foresta, party)
// ------------------------------------------------------------
void paletteWaves(unsigned long dur) {
  CRGBPalette16 pal;
  switch (random(4)) {
    case 0: pal = LavaColors_p;   break;
    case 1: pal = OceanColors_p;  break;
    case 2: pal = ForestColors_p; break;
    case 3: pal = PartyColors_p;  break;
  }
  unsigned long t0 = millis();
  uint8_t idx = 0;
  while (millis() - t0 < dur) {
    for (uint8_t r = 0; r < NUM_ROWS; r++) {
      for (uint8_t c = 0; c < NUM_COLS; c++) {
        leds[XY(r, c)] = ColorFromPalette(pal, idx + c * 4 + r * 24, 255, LINEARBLEND);
      }
    }
    FastLED.show();
    idx += 2;
    delay(25);
  }
}

// ------------------------------------------------------------
// 15) Scacchiera lampeggiante: blocchi alternati a due colori
// ------------------------------------------------------------
void checkerBlink(unsigned long dur) {
  const uint8_t BLOCCO = 5;   // larghezza blocchi in pixel
  unsigned long t0 = millis();
  uint8_t hue = random(256);
  uint8_t step = 0;
  while (millis() - t0 < dur) {
    for (uint8_t r = 0; r < NUM_ROWS; r++) {
      for (uint8_t c = 0; c < NUM_COLS; c++) {
        bool a = ((c / BLOCCO) + r + step) % 2 == 0;
        leds[XY(r, c)] = a ? CHSV(hue, 255, 255) : CHSV(hue + 128, 255, 255);
      }
    }
    FastLED.show();
    step++;
    if (step % 6 == 0) hue += 32;
    delay(300);
  }
}

// ============================================================
//  EFFETTI AGGIUNTI (13 effetti)
// ============================================================

// ------------------------------------------------------------
// 16) Space Invaders: formazione che avanza a scatti
// ------------------------------------------------------------
void spaceInvaders(unsigned long dur) {
  unsigned long t0 = millis();
  int8_t base = 0;
  int8_t dir = 1;
  uint8_t frame = 0;
  int8_t shotCol = -1, shotRow = 0;
  while (millis() - t0 < dur) {
    FastLED.clear();
    for (uint8_t r = 0; r < NUM_ROWS; r++) {
      CRGB col = (r == 0) ? CRGB(255, 0, 255) :
                 (r == 1) ? CRGB(0, 255, 255) :
                 (r == 2) ? CRGB(0, 255, 0)   : CRGB(255, 255, 0);
      for (uint8_t k = 0; k < 9; k++) {
        int16_t c = base + 3 + k * 5;
        // due "zampe" che si alternano: animazione della marcia
        if (frame & 1) { setPix(r, c, col); setPix(r, c + 2, col); }
        else           { setPix(r, c + 1, col); }
      }
    }
    // cannone e colpo
    setPix(NUM_ROWS - 1, NUM_COLS - 1, CRGB(255, 255, 255));
    if (shotCol < 0) {
      if (random(10) < 3) { shotCol = NUM_COLS - 2; shotRow = random(NUM_ROWS); }
    } else {
      setPix(shotRow, shotCol, CRGB(255, 255, 255));
      setPix(shotRow, shotCol + 1, CRGB(80, 80, 80));
      shotCol -= 3;
      if (shotCol < 0) shotCol = -1;
    }
    FastLED.show();
    frame++;
    base += dir;
    if (base > 4 || base < -4) dir = -dir;
    delay(140);
  }
}

// ------------------------------------------------------------
// 17) Pong: pallina che rimbalza tra due racchette
// ------------------------------------------------------------
void pongMatch(unsigned long dur) {
  unsigned long t0 = millis();
  int8_t bc = NUM_COLS / 2, br = random(NUM_ROWS);
  int8_t dc = (random(2) ? 1 : -1);
  while (millis() - t0 < dur) {
    fadeToBlackBy(leds, NUM_LEDS, 60);
    // racchette (2 pixel) sui due bordi, inseguono la pallina
    for (uint8_t k = 0; k < 2; k++) {
      setPix(br, k, CRGB(0, 120, 255));
      setPix(br, NUM_COLS - 1 - k, CRGB(255, 60, 0));
    }
    setPix(br, bc, CRGB(255, 255, 255));
    bc += dc * 2;
    if (bc >= NUM_COLS - 2) { bc = NUM_COLS - 2; dc = -1; br = random(NUM_ROWS); }
    if (bc <= 1)            { bc = 1;            dc =  1; br = random(NUM_ROWS); }
    FastLED.show();
    delay(35);
  }
}

// ------------------------------------------------------------
// 18) Plasma: macchie di colore che si deformano
// ------------------------------------------------------------
void plasma(unsigned long dur) {
  unsigned long t0 = millis();
  uint8_t t = 0;
  while (millis() - t0 < dur) {
    for (uint8_t r = 0; r < NUM_ROWS; r++) {
      for (uint8_t c = 0; c < NUM_COLS; c++) {
        uint8_t v = sin8(c * 7 + t) / 2 + sin8(c * 3 - t * 2 + r * 50) / 2;
        leds[XY(r, c)] = CHSV(v + t, 220, 255);
      }
    }
    FastLED.show();
    t += 3;
    delay(20);
  }
}

// ------------------------------------------------------------
// 19) Juggle: otto punti che si rincorrono a velocita' diverse
// ------------------------------------------------------------
void juggle(unsigned long dur) {
  unsigned long t0 = millis();
  while (millis() - t0 < dur) {
    fadeToBlackBy(leds, NUM_LEDS, 30);
    uint8_t hue = 0;
    for (uint8_t i = 0; i < 8; i++) {
      uint8_t pos = beatsin16(i * 3 + 7, 0, NUM_COLS - 1);
      setPix(i % NUM_ROWS, pos, CHSV(hue, 200, 255));
      hue += 32;
    }
    FastLED.show();
    delay(15);
  }
}

// ------------------------------------------------------------
// 20) BPM: onda pulsante a tempo con palette che scorre
// ------------------------------------------------------------
void bpmPulse(unsigned long dur) {
  CRGBPalette16 pal = PartyColors_p;
  unsigned long t0 = millis();
  uint8_t hue = 0;
  while (millis() - t0 < dur) {
    uint8_t beat = beatsin8(70, 64, 255);
    for (uint8_t r = 0; r < NUM_ROWS; r++) {
      for (uint8_t c = 0; c < NUM_COLS; c++) {
        leds[XY(r, c)] = ColorFromPalette(pal, hue + c * 2,
                                          beat - hue + (c * 8) + r * 10);
      }
    }
    FastLED.show();
    hue++;
    delay(18);
  }
}

// ------------------------------------------------------------
// 21) Temporale: buio, lampi bianchi improvvisi
// ------------------------------------------------------------
void lightning(unsigned long dur) {
  unsigned long t0 = millis();
  while (millis() - t0 < dur) {
    fadeToBlackBy(leds, NUM_LEDS, 120);
    if (random(10) < 3) {
      uint8_t r  = random(NUM_ROWS);
      uint8_t c0 = random(NUM_COLS - 10);
      uint8_t len = random(6, 20);
      uint8_t v  = random(150, 255);
      for (uint8_t k = 0; k < len; k++) {
        setPix(r, c0 + k, CRGB(v, v, qadd8(v, 40)));
        if (random(4) == 0) setPix(r + 1, c0 + k, CRGB(v / 3, v / 3, v / 2));
      }
      FastLED.show();
      delay(random(20, 60));
      fadeToBlackBy(leds, NUM_LEDS, 200);
    }
    FastLED.show();
    delay(random(40, 200));
  }
}

// ------------------------------------------------------------
// 22) Lampeggianti polizia: rosso e blu alternati
// ------------------------------------------------------------
void policeStrobe(unsigned long dur) {
  unsigned long t0 = millis();
  uint8_t fase = 0;
  while (millis() - t0 < dur) {
    FastLED.clear();
    bool sinistra = (fase / 3) & 1;
    // doppio flash rapido su un lato, poi sull'altro
    if ((fase % 3) != 2) {
      for (uint8_t r = 0; r < NUM_ROWS; r++) {
        for (uint8_t c = 0; c < NUM_COLS / 2; c++) {
          uint8_t cc = sinistra ? c : (NUM_COLS / 2 + c);
          leds[XY(r, cc)] = sinistra ? CRGB(255, 0, 0) : CRGB(0, 0, 255);
        }
      }
    }
    FastLED.show();
    fase++;
    delay(70);
  }
}

// ------------------------------------------------------------
// 23) Onda circolare: cerchi che si allargano da un punto
// ------------------------------------------------------------
void ripple(unsigned long dur) {
  unsigned long t0 = millis();
  while (millis() - t0 < dur) {
    int8_t cr = random(NUM_ROWS);
    int8_t cc = random(NUM_COLS);
    uint8_t hue = random(256);
    for (uint8_t rad = 0; rad < 26 && (millis() - t0 < dur); rad++) {
      fadeToBlackBy(leds, NUM_LEDS, 40);
      for (int8_t r = 0; r < NUM_ROWS; r++) {
        int8_t dr = (r > cr) ? (r - cr) : (cr - r);
        int8_t resto = rad - dr * 3;          // le righe pesano di piu'
        if (resto < 0) continue;
        uint8_t v = 255 - rad * 9;
        setPix(r, cc - resto, CHSV(hue + rad * 3, 220, v));
        setPix(r, cc + resto, CHSV(hue + rad * 3, 220, v));
      }
      FastLED.show();
      delay(30);
    }
  }
}

// ------------------------------------------------------------
// 24) Palo del barbiere: strisce diagonali che scorrono
// ------------------------------------------------------------
void barberPole(unsigned long dur) {
  unsigned long t0 = millis();
  uint8_t step = 0;
  uint8_t hue = random(256);
  while (millis() - t0 < dur) {
    for (uint8_t r = 0; r < NUM_ROWS; r++) {
      for (uint8_t c = 0; c < NUM_COLS; c++) {
        uint8_t banda = ((c + r * 3 + step) / 4) % 3;
        leds[XY(r, c)] = (banda == 0) ? CRGB(CHSV(hue, 255, 255)) :
                         (banda == 1) ? CRGB(200, 200, 200) : CRGB(CRGB::Black);
      }
    }
    FastLED.show();
    step++;
    delay(60);
  }
}

// ------------------------------------------------------------
// 25) Tetris orizzontale: blocchi che si impilano sulla destra
// ------------------------------------------------------------
void tetrisStack(unsigned long dur) {
  uint8_t pieno[NUM_ROWS] = { 0, 0, 0, 0 };
  int8_t  pos[NUM_ROWS];
  uint8_t lung[NUM_ROWS], colore[NUM_ROWS];
  for (uint8_t r = 0; r < NUM_ROWS; r++) {
    pos[r] = 0; lung[r] = random(2, 5); colore[r] = random(256);
  }
  unsigned long t0 = millis();
  while (millis() - t0 < dur) {
    FastLED.clear();
    for (uint8_t r = 0; r < NUM_ROWS; r++) {
      // pila gia' formata (a destra)
      for (uint8_t k = 0; k < pieno[r]; k++) {
        setPix(r, NUM_COLS - 1 - k, CHSV(colore[r] + k * 9, 220, 200));
      }
      // pezzo in caduta
      for (uint8_t k = 0; k < lung[r]; k++) {
        setPix(r, pos[r] + k, CHSV(colore[r], 255, 255));
      }
      pos[r]++;
      if (pos[r] + lung[r] >= NUM_COLS - pieno[r]) {
        pieno[r] += lung[r];
        pos[r] = 0;
        lung[r] = random(2, 5);
        colore[r] += 40;
        if (pieno[r] >= NUM_COLS - 4) {
          // riga completa: lampeggio e ripartenza
          for (uint8_t f = 0; f < 3; f++) {
            for (uint8_t c = 0; c < NUM_COLS; c++) leds[XY(r, c)] = CRGB(255, 255, 255);
            FastLED.show(); delay(45);
            for (uint8_t c = 0; c < NUM_COLS; c++) leds[XY(r, c)] = CRGB::Black;
            FastLED.show(); delay(45);
          }
          pieno[r] = 0;
        }
      }
    }
    FastLED.show();
    delay(55);
  }
}

// ------------------------------------------------------------
// 26) Velocita' luce: stelle che sfrecciano con la scia
// ------------------------------------------------------------
void warpStars(unsigned long dur) {
  const uint8_t N = 10;
  uint16_t p[N];       // posizione in 1/16 di pixel
  uint8_t  vel[N], rr[N], hue[N];
  for (uint8_t i = 0; i < N; i++) {
    p[i] = random(NUM_COLS * 16);
    vel[i] = random(6, 40);
    rr[i] = random(NUM_ROWS);
    hue[i] = random(256);
  }
  unsigned long t0 = millis();
  while (millis() - t0 < dur) {
    fadeToBlackBy(leds, NUM_LEDS, 55);
    for (uint8_t i = 0; i < N; i++) {
      p[i] += vel[i];
      if (p[i] >= NUM_COLS * 16) {
        p[i] = 0; rr[i] = random(NUM_ROWS); vel[i] = random(6, 40); hue[i] = random(256);
      }
      uint8_t c = p[i] / 16;
      // piu' e' veloce, piu' e' luminosa
      setPix(rr[i], c, CHSV(hue[i], 120, 128 + vel[i] * 3));
    }
    FastLED.show();
    delay(20);
  }
}

// ------------------------------------------------------------
// 27) Doppia elica: due onde che si incrociano
// ------------------------------------------------------------
void dnaHelix(unsigned long dur) {
  unsigned long t0 = millis();
  uint8_t t = 0;
  while (millis() - t0 < dur) {
    FastLED.clear();
    for (uint8_t c = 0; c < NUM_COLS; c++) {
      uint8_t s = sin8(c * 12 + t);
      uint8_t r1 = map(s, 0, 255, 0, NUM_ROWS - 1);
      uint8_t r2 = (NUM_ROWS - 1) - r1;
      // legami tra i due filamenti
      if (c % 4 == 0) {
        uint8_t a = (r1 < r2) ? r1 : r2;
        uint8_t b = (r1 < r2) ? r2 : r1;
        for (uint8_t r = a; r <= b; r++) setPix(r, c, CRGB(30, 30, 30));
      }
      setPix(r1, c, CRGB(0, 200, 255));
      setPix(r2, c, CRGB(255, 40, 120));
    }
    FastLED.show();
    t += 5;
    delay(30);
  }
}

// ------------------------------------------------------------
// 28) Glitch: bande di disturbo tipo monitor che perde il segnale
// ------------------------------------------------------------
void glitchBands(unsigned long dur) {
  unsigned long t0 = millis();
  uint8_t hue = random(256);
  while (millis() - t0 < dur) {
    if (random(10) < 2) {
      // frame di "segnale perso"
      fill_solid(leds, NUM_LEDS, CHSV(0, 0, random(60, 200)));
    } else {
      for (uint8_t r = 0; r < NUM_ROWS; r++) {
        uint8_t c = 0;
        while (c < NUM_COLS) {
          uint8_t len = random(2, 12);
          CRGB col = (random(4) == 0) ? CRGB(CRGB::Black)
                                      : CRGB(CHSV(hue + random(60), 255, random(80, 255)));
          for (uint8_t k = 0; k < len && c < NUM_COLS; k++, c++) leds[XY(r, c)] = col;
        }
      }
    }
    FastLED.show();
    hue += 7;
    delay(random(30, 120));
  }
}
