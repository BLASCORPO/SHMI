#include <Adafruit_NeoPixel.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>

// =====================
// CONFIGURACIÓN HARDWARE
// =====================
#define NUM_LEDS 10
#define PIN_LEDS 6

Adafruit_NeoPixel strip(NUM_LEDS, PIN_LEDS, NEO_GRB + NEO_KHZ800);
Adafruit_SSD1306 display(128, 64, &Wire);

// valores 0..1
float powerUsage  = 0.0;
float itemUsage   = 0.0;
String itemName   = "No data";

float clamp01(float x) {
  if (x < 0.0) return 0.0;
  if (x > 1.0) return 1.0;
  return x;
}

// gradiente verde→amarillo→rojo según t (0..1)
uint32_t colorFromUsage(float t) {
  t = clamp01(t);
  uint8_t r, g, b;
  b = 0;

  if (t <= 0.5) {
    float k = t / 0.5;   // 0..1
    r = (uint8_t)(255 * k);
    g = 255;
  } else {
    float k = (t - 0.5) / 0.5; // 0..1
    r = 255;
    g = (uint8_t)(255 * (1.0 - k));
  }
  return strip.Color(r, g, b);
}

void setup() {
  Serial.begin(115200);

  strip.begin();
  strip.show();

  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.display();
}

void loop() {
  // -------- leer línea: power;itemUsage;itemName --------
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');

    int s1 = line.indexOf(';');
    int s2 = line.indexOf(';', s1 + 1);

    if (s1 > 0 && s2 > s1) {
      String sPower = line.substring(0, s1);
      String sItemUsage = line.substring(s1 + 1, s2);
      String sName = line.substring(s2 + 1);

      powerUsage = clamp01(sPower.toFloat());
      itemUsage  = clamp01(sItemUsage.toFloat());
      itemName   = sName;

      // limitar longitud del nombre para que quepa en pantalla
      if (itemName.length() > 16) {
        itemName = itemName.substring(0, 16);
      }
    }
  }

  // -------- LEDs: barra según powerUsage --------
  int leds_on = (int)(powerUsage * NUM_LEDS + 0.5);
  if (leds_on < 0) leds_on = 0;
  if (leds_on > NUM_LEDS) leds_on = NUM_LEDS;

  strip.clear();
  uint32_t col = colorFromUsage(powerUsage);
  for (int i = 0; i < leds_on; i++) {
    strip.setPixelColor(i, col);
  }
  strip.show();

  // -------- OLED --------
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  // Línea 1: potencia
  display.setTextSize(2);
  display.setCursor(0, 0);
  display.print("P:");
  display.print((int)(powerUsage * 100));
  display.print("%");

  // Línea 2: nombre del item
  display.setTextSize(1);
  display.setCursor(0, 24);
  display.print(itemName);

  // Línea 3: uso del item
  display.setTextSize(2);
  display.setCursor(0, 40);
  display.print("U:");
  display.print((int)(itemUsage * 100));
  display.print("%");

  display.display();

  delay(80);
}
