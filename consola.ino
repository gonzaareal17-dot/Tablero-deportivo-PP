#include <LedControl.h>
#include <TM1637Display.h>

// Conexiones MAX7219 basadas en tu esquema: DIN=11, CLK=13, LOAD=12
LedControl lc = LedControl(11,13,12,1);

//---------------- MARCADOR ----------------
const int MAS_LOCAL   = 2;
const int MENOS_LOCAL = 3;
const int MAS_VIS     = 4;
const int MENOS_VIS   = 5;

int local = 0;
int visitante = 0;

bool estadoML_ant  = HIGH;
bool estadoMEL_ant = HIGH;
bool estadoMV_ant  = HIGH;
bool estadoMEV_ant = HIGH;

//---------------- TM1637 ----------------
// Conexiones TM1637 basadas en tu esquema: CLK=7, DIO=6
#define CLK 7
#define DIO 6

TM1637Display display(CLK, DIO);

unsigned long tiempoAnterior = 0;
int minutos = 0;
int segundos = 0;

// Variable para actualizar el display solo cuando el tiempo cambie
int ultimoValorMostrado = -1; 

//-----------------------------------------

void mostrarMarcador()
{
    lc.setDigit(0, 0, local / 10, false);
    lc.setDigit(0, 1, local % 10, false);
    lc.setDigit(0, 2, visitante / 10, false);
    lc.setDigit(0, 3, visitante % 10, false);
}

void mostrarTiempo()
{
    int valor = minutos * 100 + segundos;
    
    // Solo enviamos datos al TM1637 si el tiempo realmente cambió.
    // Esto evita que Proteus se sature y se apaguen los displays.
    if (valor != ultimoValorMostrado) 
    {
        display.showNumberDecEx(valor, 0b01000000, true);
        ultimoValorMostrado = valor;
    }
}

void setup()
{
    // Configuración de botones con Pull-Up interno
    pinMode(MAS_LOCAL, INPUT_PULLUP);
    pinMode(MENOS_LOCAL, INPUT_PULLUP);
    pinMode(MAS_VIS, INPUT_PULLUP);
    pinMode(MENOS_VIS, INPUT_PULLUP);

    // Inicialización del MAX7219 (Marcador)
    lc.shutdown(0, false);
    lc.setIntensity(0, 8);
    lc.clearDisplay(0);

    // Inicialización del TM1637 (Reloj)
    display.setBrightness(7);

    // Forzar el encendido inicial de las pantallas
    mostrarMarcador();
    mostrarTiempo();
}

void loop()
{
    //---------------- MARCADOR ----------------
    bool ML  = digitalRead(MAS_LOCAL);
    bool MEL = digitalRead(MENOS_LOCAL);
    bool MV  = digitalRead(MAS_VIS);
    bool MEV = digitalRead(MENOS_VIS);

    if (estadoML_ant == HIGH && ML == LOW)
    {
        if (local < 99) local++;
        mostrarMarcador();
    }

    if (estadoMEL_ant == HIGH && MEL == LOW)
    {
        if (local > 0) local--;
        mostrarMarcador();
    }

    if (estadoMV_ant == HIGH && MV == LOW)
    {
        if (visitante < 99) visitante++;
        mostrarMarcador();
    }

    if (estadoMEV_ant == HIGH && MEV == LOW)
    {
        if (visitante > 0) visitante--;
        mostrarMarcador();
    }

    estadoML_ant  = ML;
    estadoMEL_ant = MEL;
    estadoMV_ant  = MV;
    estadoMEV_ant = MEV;

    //---------------- TEMPORIZADOR ASCENDENTE ----------------
    if (minutos < 45)
    {
        if (millis() - tiempoAnterior >= 1000)
        {
            tiempoAnterior = millis();
            segundos++;

            if (segundos == 60)
            {
                segundos = 0;
                minutos++;
            }

            mostrarTiempo();
        }
    }

    // Pequeño delay para estabilizar las lecturas de los botones y la simulación
    delay(10); 
}
