#include <Adafruit_NeoPixel.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>

// =====================
// CONFIG HW
// =====================
#define NUM_LEDS 10
#define PIN_LEDS 6

#define BUTTON_MODE_PIN 2   // boton para cambiar pantalla
#define BUTTON_ITEM_PIN 3   // libre de momento

Adafruit_NeoPixel strip(NUM_LEDS, PIN_LEDS, NEO_GRB + NEO_KHZ800);
Adafruit_SSD1306 display(128, 64, &Wire);

// =====================
// ESTADO
// =====================

// Potencia
float powerUsage   = 0.0;   // 0..1
float powerConsMW  = 0.0;   // MW consumidos
float powerCapMW   = 0.0;   // MW capacidad
float powerRisk    = 0.0;   // 0..1

// Modo de pantalla:
// 0 = grafica + %
// 1 = info detallada (use/cons/cap/marg/risk)
uint8_t mode = 0;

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
// SERIAL
// =====================
// Formato esperado:
// P,<usage>,<consMW>,<capMW>,<risk>
void handleSerial() {
  if (!Serial.available()) return;

  String line = Serial.readStringUntil('\n');
  line.trim();
  if (line.length() < 2) return;

  if (!line.startsWith("P,")) return;

  int c1 = line.indexOf(',', 0);        // despues de 'P'
  int c2 = line.indexOf(',', c1 + 1);   // despues de usage
  int c3 = line.indexOf(',', c2 + 1);   // despues de consMW
  int c4 = line.indexOf(',', c3 + 1);   // despues de capMW

  if (c1 < 0 || c2 < 0 || c3 < 0 || c4 < 0) return;

  String sUsage = line.substring(c1 + 1, c2);
  String sCons  = line.substring(c2 + 1, c3);
  String sCap   = line.substring(c3 + 1, c4);
  String sRisk  = line.substring(c4 + 1);

  powerUsage  = clamp01(sUsage.toFloat());
  powerConsMW = sCons.toFloat();
  powerCapMW  = sCap.toFloat();
  powerRisk   = clamp01(sRisk.toFloat());

  addSample(powerUsage);
}


// =====================
// BOTONES
// =====================
void handleButtons() {
  bool m = digitalRead(BUTTON_MODE_PIN);
  bool i = digitalRead(BUTTON_ITEM_PIN); // sin uso ahora

  // Boton de modo: alterna pantalla principal / info
  if (lastModeButtonState == HIGH && m == LOW) {
    mode = (mode + 1) % 2;   // 0,1
  }

  lastModeButtonState = m;
  lastItemButtonState = i;
}


// =====================
// GRAFICA DE POTENCIA
// =====================
void drawPowerGraph() {
  if (histCount < 2) return;

  uint8_t count = histCount;
  uint8_t start = (histIndex + HIST_SIZE - count) % HIST_SIZE;

  int prevX = 0;
  int prevY = 63 - (powerHist[start] * 24 / 255);

  for (uint8_t i = 1; i < count; i++) {
    uint8_t idx = (start + i) % HIST_SIZE;
    int x = map(i, 0, HIST_SIZE - 1, 0, 127);
    int y = 63 - (powerHist[idx] * 24 / 255);

    display.drawLine(prevX, prevY, x, y, SSD1306_WHITE);
    prevX = x;
    prevY = y;
  }
}


// =====================
// PANTALLAS
// =====================

// Pantalla 0: % grande + grafica + rayo mejorado
void drawPowerScreenMain() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  // Porcentaje MUY grande
  display.setTextSize(4);           // antes 3
  display.setCursor(0, 0);
  display.print((int)(powerUsage * 100));
  display.print("%");

  // Texto pequeño "POWER"
  display.setTextSize(1);
  display.setCursor(0, 34);
  display.print("POWER");

  // Rayo mejorado (mas grande y limpio)
  int x0 = 96;
  int y0 = 2;
  display.drawLine(x0,    y0,  x0+10, y0+20, SSD1306_WHITE);
  display.drawLine(x0+10, y0+20, x0+4,  y0+20, SSD1306_WHITE);
  display.drawLine(x0+4,  y0+20, x0+14, y0+44, SSD1306_WHITE);
  display.drawLine(x0+14, y0+44, x0+6,  y0+32, SSD1306_WHITE);

  // Grafica abajo (mantenemos la misma)
  drawPowerGraph();

  display.display();
}

// Pantalla 1: uso grande + numeros de cons/cap/marg/risk
void drawPowerScreenInfo() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  float usagePct = powerUsage * 100.0;
  float riskPct  = powerRisk * 100.0;
  float marginMW = powerCapMW - powerConsMW;

  // Uso grande arriba
  display.setTextSize(3);
  display.setCursor(0, 0);
  display.print((int)usagePct);
  display.print("%");

  // Datos en pequeño debajo
  display.setTextSize(1);

  display.setCursor(0, 26);
  display.print("Cons: ");
  display.print(powerConsMW, 1);
  display.print(" MW");

  display.setCursor(0, 36);
  display.print("Cap : ");
  display.print(powerCapMW, 1);
  display.print(" MW");

  display.setCursor(0, 46);
  display.print("Marg: ");
  display.print(marginMW, 1);
  display.print(" MW");

  display.setCursor(0, 56);
  display.print("Risk: ");
  display.print((int)riskPct);
  display.print("%");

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
    while (1);  // bloqueo si no hay pantalla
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

  // LEDs de potencia
  int leds_on = (int)(powerUsage * NUM_LEDS + 0.5);
  if (leds_on < 0) leds_on = 0;
  if (leds_on > NUM_LEDS) leds_on = NUM_LEDS;

  strip.clear();
  uint32_t col = colorFromUsage(powerUsage);
  for (int i = 0; i < leds_on; i++) {
    strip.setPixelColor(i, col);
  }
  strip.show();

  // Pantallas
  if (mode == 0) {
    drawPowerScreenMain();
  } else {
    drawPowerScreenInfo();
  }

  delay(50);
}
