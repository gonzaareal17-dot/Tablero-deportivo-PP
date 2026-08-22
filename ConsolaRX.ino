#include <Adafruit_NeoPixel.h>
#include <SPI.h>
#include <RF24.h>

RF24 radio(9, 10);

const byte direccion[6] = "00001"; 

struct DatosTablero {
  int local;
  int visitante;
  int periodos;
  int minutos;
  int segundos;
};

DatosTablero datosRecibidos;

#define NUMPIXELS 248
#define PINLED 3

Adafruit_NeoPixel Pixel = Adafruit_NeoPixel(NUMPIXELS, PINLED, NEO_GRB + NEO_KHZ800);
// usamos la misma secuencia de tpm2024 "sieteseg" con algunas modificaciones, nosotros trabajamos con los datos, no con los pulsos
int sieteseg(byte numero, int contadordeleds, byte ledsxseg, byte r, byte g, byte b) {
  byte digito[10] = {
    0b01111110, 0b01000010, 0b10110110, 0b11100110,
    0b11001010, 0b11101100, 0b11111100, 0b01000110,
    0b11111110, 0b11001110
  };
// recorrido que realiza, para identificar cuando termina un segmento y un digito (establecerlo apagado o encendido dependiendo "digito")
  for (byte segmento = 1; segmento < 8; segmento++) {
    bool encendido = bitRead(digito[numero], segmento);
    for (byte i = 0; i < ledsxseg; i++) {
      if (encendido) {
        Pixel.setPixelColor(contadordeleds, Pixel.Color(r, g, b));
      } else {
        Pixel.setPixelColor(contadordeleds, Pixel.Color(0, 0, 0));
      }
      contadordeleds++;
    }
  }
  return contadordeleds;
}

void MOSTRARTABLERO() {
  Pixel.clear();
// desarmamos los datos en unidades y decenas para mostrarlos por digitos, esto se hace porque disponemos de las tiras en serie
  int dec_M = datosRecibidos.minutos / 10;
  int uni_M = datosRecibidos.minutos % 10;
  int dec_S = datosRecibidos.segundos / 10;
  int uni_S = datosRecibidos.segundos % 10;

  int dec_L = datosRecibidos.local / 10;
  int uni_L = datosRecibidos.local % 10;
  int dec_V = datosRecibidos.visitante / 10;
  int uni_V = datosRecibidos.visitante % 10;
// seleccion del color y la cantidad de leds que contiene cada digito
  sieteseg(dec_V, 0,   4, 0, 0, 255); 
  sieteseg(uni_V, 28,  4, 0, 0, 255); 
  sieteseg(datosRecibidos.periodos, 56, 3, 0, 0, 255); 
  sieteseg(uni_L, 77,  4, 0, 0, 255); 
  sieteseg(dec_L, 105, 4, 0, 0, 255); 
  sieteseg(uni_S, 133, 4, 0, 0, 255); 
  sieteseg(dec_S, 161, 4, 0, 0, 255); 

  Pixel.setPixelColor(189, Pixel.Color(0, 0, 255));
  Pixel.setPixelColor(190, Pixel.Color(0, 0, 255));

  sieteseg(uni_M, 191, 4, 0, 0, 255); 
  sieteseg(dec_M, 219, 4, 0, 0, 255); 

  Pixel.show();
}

void setup() {
  Pixel.begin();
  Pixel.setBrightness(100);
  Pixel.clear();
  Pixel.show();

  if (radio.begin()) {
    radio.setAutoAck(false); 
    radio.openReadingPipe(1, direccion);
    radio.setPALevel(RF24_PA_LOW); 
    radio.startListening();
  }
}

void loop() {
  if (radio.available()) {
    radio.read(&datosRecibidos, sizeof(datosRecibidos));
    MOSTRARTABLERO();
  }
}
