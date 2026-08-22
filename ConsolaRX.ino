#include <LedControl.h>
#include <TM1637Display.h>
#include <TimeLib.h>
#include <SPI.h>
#include <RF24.h>

#define CLK 3
#define DIO 2

RF24 radio(9, 10);
const byte direccion[6] = "00001"; 
// estructuramos los datos del tablero (los que son enviados) y le declaramos una variable, para ahorrar filas
struct DatosTablero {
  int local;
  int visitante;
  int periodos; 
  int minutos;
  int segundos;
};
DatosTablero datosEn;

TM1637Display reloj(CLK, DIO);

int minutosConfig = 0;
int duracionPeriodo = 0;
time_t finalperiodo = 0;
time_t tiempoPausadoRestante = 0;
//establecemos booleanas para identificar si el reloj esta cronometrando o en pausa, para los 3 casos del boton INICIO
bool cronometro = false;
bool enPausa = false;

LedControl lc = LedControl(4, 6, 5, 1);
int periodos = 1;

const int MASLOCAL = 7;
const int MENOSLOCAL = A0;
const int MASVIS = A1;
const int MENOSVIS = A2;
const int MAS10 = A3;
const int MAS5 = A4;
const int INICIO = A5;

int local = 0;
int visitante = 0;

//Establecemos una booleana de estado alto, para que funcione por flancos negativos y podamos mantener presionado.
bool MLANT = HIGH;
bool MELANT = HIGH;
bool MVANT = HIGH;
bool MEVANT = HIGH;
bool M10ANT = HIGH;
bool M5ANT = HIGH;
bool INIANT = HIGH;

void enviar(int mins, int segs) {
  datosEn.local = local;
  datosEn.visitante = visitante;
  datosEn.periodos = periodos;
  datosEn.minutos = mins;
  datosEn.segundos = segs;

  bool exito = radio.write(&datosEn, sizeof(datosEn));

  if (exito) {
    Serial.println("-> Datos ENVIADOS");
  } else {
    Serial.println("-> ERROR NO ENVIADO");
  }
}

void MARCADOR() {
  lc.setDigit(0, 1, local / 10, false);
  lc.setDigit(0, 0, local % 10, false);

  lc.setDigit(0, 3, visitante / 10, false);
  lc.setDigit(0, 2, visitante % 10, false);

  lc.setDigit(0, 4, periodos, false);

  enviar(minutosConfig, 0);
}

void TIEMPO(int mins, int segs) {
  int mostrar = (mins * 100) + segs;
  reloj.showNumberDecEx(mostrar, 0b01000000, true);

  enviar(mins, segs);
}

void setup() {
  Serial.begin(9600);
// establecemos como "INPUT_PULLUP" para poder disminuir el sketch (activa las resistencias de arduino).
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

  if (radio.begin()) {
    radio.setAutoAck(false); 
    radio.openWritingPipe(direccion);
    radio.setPALevel(RF24_PA_LOW);
    radio.stopListening();
    Serial.println("TX Lista");
  } else {
    Serial.println("Error iniciando TX");
  }

  MARCADOR();
  TIEMPO(0, 0);
}

void loop() {
//establecemos otra booleana para no repetir filas
  bool ML = digitalRead(MASLOCAL);
  bool MEL = digitalRead(MENOSLOCAL);
  bool MV = digitalRead(MASVIS);
  bool MEV = digitalRead(MENOSVIS);

  bool M10 = digitalRead(MAS10); 
  bool M5 = digitalRead(MAS5);
  bool INI = digitalRead(INICIO);
// secuencia del marcador local-visitante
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
// configuracion del tiempo
  if (!cronometro) {
    if (M10 == LOW && M10ANT == HIGH) {
      minutosConfig += 10;
      duracionPeriodo = minutosConfig;
      TIEMPO(minutosConfig, 0);
    }
    if (M5 == LOW && M5ANT == HIGH) {
      minutosConfig += 5;
      duracionPeriodo = minutosConfig;
      TIEMPO(minutosConfig, 0);
    }
  }
// los 3 casos del boton inicio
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
//declaramos las booleanas iguales a su estado anterior, para que si lee dos estados altos no actue
  MLANT = ML;
  MELANT = MEL;
  MVANT = MV;
  MEVANT = MEV;
  M10ANT = M10;
  M5ANT = M5;
  INIANT = INI;

  delay(50);

  if (cronometro) {
    time_t tiemporeal = now();
    
    if (tiemporeal < finalperiodo) {
      time_t tiemporestante = finalperiodo - tiemporeal;
      int Minutos = tiemporestante / 60;
      int Segundos = tiemporestante % 60;
      TIEMPO(Minutos, Segundos);
    } else {
      cronometro = false;
      enPausa = false;
      
      TIEMPO(0, 0);
      periodos++;
      
      if (periodos > 9) periodos = 9;
      
      MARCADOR();
    }
  }
}
