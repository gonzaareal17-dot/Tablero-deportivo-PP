#include <Adafruit_NeoPixel.h>

#define PINLED 3
#define NUMLED 248

Adafruit_NeoPixel tiraled = Adafruit_NeoPixel(NUMLED, PINLED, NEO_GRB + NEO_KHZ800);

void setup() {
  tiraled.begin();
  tiraled.show();
}
void loop() {
  colorfull(tiraled.Color(255, 0, 0));
  delay(1000);
  colorfull(tiraled.Color(0, 255, 0));
  delay(1000);
  colorfull(tiraled.Color(0, 0, 255));
  delay(1000);
}
void colorfull(uint32_t colores) {
  for (int i = 0; i < NUMLED; i++) {
    tiraled.setPixelColor(i, colores);
  }
  tiraled.show();
}