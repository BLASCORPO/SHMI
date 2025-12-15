#include <Adafruit_NeoPixel.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>

// =====================
// CONFIG HW
// =====================
#define NUM_LEDS 10
#define PIN_LEDS 6

#define BUTTON_MODE_PIN 2
#define BUTTON_ITEM_PIN 3

Adafruit_NeoPixel strip(NUM_LEDS, PIN_LEDS, NEO_GRB + NEO_KHZ800);
Adafruit_SSD1306 display(128, 64, &Wire);

// =====================
// ESTADO
// =====================
float powerUsage = 0.0;

// Items
float ironProdSec = 0.0;
float ironConsSec = 0.0;
float ironUsage   = 0.0;

float copperProdSec = 0.0;
float copperConsSec = 0.0;
float copperUsage   = 0.0;

// Modo
uint8_t mode = 0;  // 0 = power, 1 = items
bool showIron = true;

bool lastModeButtonState = HIGH;
bool lastItemButtonState = HIGH;

// =====================
// HISTORIAL PARA LA GRAFICA
// =====================
#define HIST_SIZE 48
uint8_t powerHist[HIST_SIZE];
uint8_t histCount = 0;
uint8_t histIndex = 0;


// =====================
// UTILS
// =====================
float clamp01(float x) {
  if (x < 0) return 0;
  if (x > 1) return 1;
  return x;
}

uint32_t colorFromUsage(float t) {
  t = clamp01(t);
  uint8_t r, g;
  if (t <= 0.5) {
    float k = t * 2;
    r = (uint8_t)(255 * k);
    g = 255;
  } else {
    float k = (t - 0.5) * 2;
    r = 255;
    g = (uint8_t)(255 * (1.0 - k));
  }
  return strip.Color(r, g, 0);
}

void addSample(float v) {
  uint8_t scaled = (uint8_t)(clamp01(v) * 255);
  powerHist[histIndex] = scaled;

  histIndex = (histIndex + 1) % HIST_SIZE;
  if (histCount < HIST_SIZE) histCount++;
}


// =====================
// SERIAL – MISMA VERSION QUE FUNCIONABA
// =====================
void handleSerial() {
  if (!Serial.available()) return;

  String line = Serial.readStringUntil('\n');
  line.trim();
  if (line.length() < 5) return;

  int c1 = line.indexOf(',');
  int c2 = line.indexOf(',', c1 + 1);
  int c3 = line.indexOf(',', c2 + 1);
  int c4 = line.indexOf(',', c3 + 1);
  int c5 = line.indexOf(',', c4 + 1);
  int c6 = line.indexOf(',', c5 + 1);

  if (c1 < 0 || c2 < 0 || c3 < 0 || c4 < 0 || c5 < 0 || c6 < 0)
    return;

  powerUsage    = clamp01(line.substring(0, c1).toFloat());

  ironProdSec   = line.substring(c1+1, c2).toFloat();
  ironConsSec   = line.substring(c2+1, c3).toFloat();
  ironUsage     = clamp01(line.substring(c3+1, c4).toFloat());

  copperProdSec = line.substring(c4+1, c5).toFloat();
  copperConsSec = line.substring(c5+1, c6).toFloat();
  copperUsage   = clamp01(line.substring(c6+1).toFloat());

  addSample(powerUsage);
}


// =====================
// BOTONES
// =====================
void handleButtons() {
  bool m = digitalRead(BUTTON_MODE_PIN);
  bool i = digitalRead(BUTTON_ITEM_PIN);

  if (lastModeButtonState == HIGH && m == LOW) {
    mode = (mode + 1) % 2;
  }

  if (mode == 1 && lastItemButtonState == HIGH && i == LOW) {
    showIron = !showIron;
  }

  lastModeButtonState = m;
  lastItemButtonState = i;
}


// =====================
// DIBUJO DE LA GRAFICA
// =====================
void drawPowerGraph() {
  if (histCount < 2) return;

  uint8_t count = histCount;
  uint8_t start = (histIndex + HIST_SIZE - count) % HIST_SIZE;

  int prevX = 0;
  int prevY = 63 - (powerHist[start] * 24 / 255);

  for (uint8_t i = 1; i < count; i++) {
    uint8_t idx = (start + i) % HIST_SIZE;
    int x = map(i, 0, HIST_SIZE-1, 0, 127);
    int y = 63 - (powerHist[idx] * 24 / 255);

    display.drawLine(prevX, prevY, x, y, SSD1306_WHITE);
    prevX = x;
    prevY = y;
  }
}


// =====================
// PANTALLAS
// =====================

void drawPowerScreen() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  // PORCENTAJE GRANDE
  display.setTextSize(3);
  display.setCursor(0, 0);
  display.print((int)(powerUsage * 100));
  display.print("%");

  // Subtitulo
  display.setTextSize(1);
  display.setCursor(0, 28);
  display.print("POWER");

  // Rayo nuevo
  // (pequeno, simple y centrado)
  int rx = 104;
  display.drawLine(rx,  8, rx+6, 22, SSD1306_WHITE);
  display.drawLine(rx+6,22, rx+2,22, SSD1306_WHITE);
  display.drawLine(rx+2,22, rx+8,38, SSD1306_WHITE);

  // Grafica abajo
  drawPowerGraph();

  display.display();
}


void drawItemScreen() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  const char* name;
  float p, c, u;

  if (showIron) {
    name = "Iron";
    p = ironProdSec;
    c = ironConsSec;
    u = ironUsage;
  } else {
    name = "Copper";
    p = copperProdSec;
    c = copperConsSec;
    u = copperUsage;
  }

  display.setTextSize(2);
  display.setCursor(0, 0);
  display.print(name);

  display.setTextSize(1);
  display.setCursor(0, 24); display.print("Prod: "); display.print(p, 2); display.print("/s");
  display.setCursor(0, 36); display.print("Cons: "); display.print(c, 2); display.print("/s");
  display.setCursor(0, 48); display.print("Uso : ");  display.print((int)(u * 100)); display.print("%");

  display.display();
}


// =====================
// SETUP / LOOP
// =====================
void setup() {
  Serial.begin(115200);

  strip.begin();
  strip.show();

  pinMode(BUTTON_MODE_PIN, INPUT_PULLUP);
  pinMode(BUTTON_ITEM_PIN, INPUT_PULLUP);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    while (1);
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print("Panel Satis init");
  display.display();
}

void loop() {
  handleSerial();
  handleButtons();

  // LEDs de potencia (igual que antes)
  int leds_on = (int)(powerUsage * NUM_LEDS + 0.5);
  if (leds_on < 0) leds_on = 0;
  if (leds_on > NUM_LEDS) leds_on = NUM_LEDS;

  strip.clear();
  uint32_t col = colorFromUsage(powerUsage);
  for (int i = 0; i < leds_on; i++)
    strip.setPixelColor(i, col);
  strip.show();

  if (mode == 0) drawPowerScreen();
  else           drawItemScreen();

  delay(50);
}
