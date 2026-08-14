#include <LedControl.h>
#include <TM1637Display.h>
#include <TimeLib.h>

#define CLK 3
#define DIO 2

TM1637Display reloj(CLK, DIO);

int minutosConfig = 0;
int duracionPeriodo = 0;
time_t finalperiodo = 0;
time_t tiempoPausadoRestante = 0;

bool cronometro = false;
bool enPausa = false;

LedControl lc = LedControl(4, 6, 5, 1);
int periodos = 1;

const int MASLOCAL = 7;
const int MENOSLOCAL = 8;
const int MASVIS = 9;
const int MENOSVIS = A0;
const int MAS10 = A1;
const int MAS5 = A2;
const int INICIO = A3;

int local = 0;
int visitante = 0;

bool MLANT = HIGH;
bool MELANT = HIGH;
bool MVANT = HIGH;
bool MEVANT = HIGH;
bool M10ANT = HIGH;
bool M5ANT = HIGH;
bool INIANT = HIGH;

void MARCADOR() {
  lc.setDigit(0, 1, local / 10, false);
  lc.setDigit(0, 0, local % 10, false);

  lc.setDigit(0, 3, visitante / 10, false);
  lc.setDigit(0, 2, visitante % 10, false);

  lc.setDigit(0, 4, periodos, false);
}

void MOSTRAR_TIEMPO(int mins, int segs) {
  int mostrar = (mins * 100) + segs;
  reloj.showNumberDecEx(mostrar, 0b01000000, true);
}

void setup() {
  pinMode(MASLOCAL, INPUT_PULLUP);
  pinMode(MENOSLOCAL, INPUT_PULLUP);
  pinMode(MASVIS, INPUT_PULLUP);
  pinMode(MENOSVIS, INPUT_PULLUP);

  pinMode(MAS10, INPUT_PULLUP);
  pinMode(MAS5, INPUT_PULLUP);
  pinMode(INICIO, INPUT_PULLUP);

  lc.shutdown(0, false);
  lc.setScanLimit(0, 4);
  lc.setIntensity(0, 4);
  lc.clearDisplay(0);

  reloj.setBrightness(5);
  setTime(0, 0, 0, 1, 1, 2026);

  MARCADOR();
  MOSTRAR_TIEMPO(0, 0);
}

void loop() {

  bool ML = digitalRead(MASLOCAL);
  bool MEL = digitalRead(MENOSLOCAL);
  bool MV = digitalRead(MASVIS);
  bool MEV = digitalRead(MENOSVIS);

  bool M10 = digitalRead(MAS10);
  bool M5 = digitalRead(MAS5);
  bool INI = digitalRead(INICIO);

  if (ML == LOW && MLANT == HIGH) {
    if (local < 99) local++;
    MARCADOR();
  }
  if (MEL == LOW && MELANT == HIGH) {
    if (local > 0) local--;
    MARCADOR();
  }
  if (MV == LOW && MVANT == HIGH) {
    if (visitante < 99) visitante++;
    MARCADOR();
  }
  if (MEV == LOW && MEVANT == HIGH) {
    if (visitante > 0) visitante--;
    MARCADOR();
  }

  if (!cronometro) {
    if (M10 == LOW && M10ANT == HIGH) {
      minutosConfig += 10;
      duracionPeriodo = minutosConfig;
      MOSTRAR_TIEMPO(minutosConfig, 0);
    }
    if (M5 == LOW && M5ANT == HIGH) {
      minutosConfig += 5;
      duracionPeriodo = minutosConfig;
      MOSTRAR_TIEMPO(minutosConfig, 0);
    }
  }

  if (INI == LOW && INIANT == HIGH) {
    if (!cronometro) {
      if (!enPausa) {
        if (minutosConfig == 0 && duracionPeriodo > 0) {
          minutosConfig = duracionPeriodo; 
        }
        if (minutosConfig > 0) {
          MARCADOR();
          finalperiodo = now() + (minutosConfig * 60);
          cronometro = true;
          minutosConfig = 0;
        }
      } 
      else {
        finalperiodo = now() + tiempoPausadoRestante;
        cronometro = true;
        enPausa = false;
      }
    } else {
      tiempoPausadoRestante = finalperiodo - now();
      cronometro = false;
      enPausa = true;
    }
  }

  MLANT = ML;
  MELANT = MEL;
  MVANT = MV;
  MEVANT = MEV;
  M10ANT = M10;
  M5ANT = M5;
  INIANT = INI;

  delay(150);
  if (cronometro) {
    time_t tiemporeal = now();
    
    if (tiemporeal < finalperiodo) {
      time_t tiemporestante = finalperiodo - tiemporeal;
      int Minutos = tiemporestante / 60;
      int Segundos = tiemporestante % 60;
      MOSTRAR_TIEMPO(Minutos, Segundos);
    } else {
      cronometro = false;
      enPausa = false;
      
      MOSTRAR_TIEMPO(0, 0);
      periodos++;
      
      if (periodos > 9) periodos = 9;
      
      MARCADOR();

    }
  }
}