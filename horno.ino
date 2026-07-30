#include <LiquidCrystal.h>

#define MAX6675_SO 2
#define MAX6675_CS 3
#define MAX6675_SCK 4

#define RELAY_A 5
#define RELAY_B 6

#define DISP_RS 8
#define DISP_EN 7
#define DISP_D4 9
#define DISP_D5 10
#define DISP_D6 11
#define DISP_D7 12

#define CHECK   A2 // Potenciometro para seleccionar la temperatura

#define SEL_TEMP   A6 // Potenciometro para seleccionar la temperatura
#define SEL_TIEMPO A7 // Potenciometro para seleccionar el tiempo

boolean prenderResistenciaA = true; //Resistencia superior
boolean encendidaResistenciaA = false;
boolean prenderResistenciaB = true; //Resistencia inferior
boolean encendidaResistenciaB = false;
int temperaturaSeleccionada; //variable que almacena la lectura analógica del potenciometro
int tiempoSeleccionado; //variable que almacena la lectura analógica del potenciometro
int vCheck;
double temperaturaHorno;
int controlTiempo = 0;
int estado;
int tiempoRestante = 0;

String txtTiempoObjetivo = "";
String txtBHoraRest = "";
String txtBMinRest = "";
String txtBSegRest = "";

String txtBHoraSel = "";
String txtBMinSel = "";

LiquidCrystal lcd(DISP_RS, DISP_EN, DISP_D4, DISP_D5, DISP_D6, DISP_D7);

void setup() {

  lcd.begin(16, 2);
  lcd.print("Horno vers. 1.0.0");
  
  Serial.begin(9600);
  pinMode(RELAY_A, OUTPUT);
  pinMode(RELAY_B, OUTPUT);

  pinMode(MAX6675_CS, OUTPUT);
  pinMode(MAX6675_SO, INPUT);
  pinMode(MAX6675_SCK, OUTPUT);

  digitalWrite(RELAY_A, LOW);
  digitalWrite(RELAY_B, LOW);
}

void loop() {
  uint16_t v;

  // leer la temperatura deseada (indicada por potenciometro)
  temperaturaSeleccionada = map(analogRead(SEL_TEMP), 0, 1023, 0, 350) / 10;
  temperaturaSeleccionada *= 10;
  tiempoSeleccionado = map(analogRead(SEL_TIEMPO), 0, 1023, 0, 240) /10;
  tiempoSeleccionado *= 10;
  vCheck = analogRead(CHECK);
  
  Serial.print("Temp s:");
  Serial.print(temperaturaSeleccionada);
  Serial.print(" Min s:");
  Serial.print(tiempoSeleccionado);
  Serial.print("CHK:");
  Serial.print(vCheck);
  
  // verificar la temperatura en el horno

  if(controlTiempo % 60 == 0) {
    if (controlTiempo % 120 == 0 ) {
      digitalWrite(MAX6675_CS, LOW);
    } else {
      v = shiftIn(MAX6675_SO, MAX6675_SCK, MSBFIRST);
      v <<= 8;
      v |= shiftIn(MAX6675_SO, MAX6675_SCK, MSBFIRST);
      digitalWrite(MAX6675_CS, HIGH);
    }

    if (v & 0x4)
    {
      Serial.print("Sonda Desconectada\n");
    }
    estado = v & 0x7;
    Serial.print(" Estado:");
    Serial.print(estado);
    Serial.print(" Total:");
    Serial.print(v);
  
    // The lower three bits (0,1,2) are discarded status bits
    v >>= 3;
    temperaturaHorno = v * 0.25;
    Serial.print(" Temperatura:");
    Serial.print(temperaturaHorno);
  }
    
  // prender las resistencias hasta que la temperatura del horno logre la temperatura deseada
  // Se revisa cada 60.000 milisegundos = 1 minuto
  if ((tiempoSeleccionado - (controlTiempo / 10)) > 0) {
    if(controlTiempo % 600 == 0) {
      if (temperaturaSeleccionada > temperaturaHorno) {
        if (prenderResistenciaA) {
          Serial.print("Prende resistencia A\n");
          digitalWrite(RELAY_A, HIGH);
          encendidaResistenciaA = true;
        } else {
          encendidaResistenciaA = false;
        }
        if (prenderResistenciaB) {
          Serial.print("Prende resistencia B\n");
          digitalWrite(RELAY_B, HIGH);
          encendidaResistenciaB = true;
        } else {
          encendidaResistenciaB = false;
        }
      } else {
        Serial.print("\nApaga resistencia A\n");
        digitalWrite(RELAY_A, LOW);
        encendidaResistenciaA = false;

        Serial.print("\nApaga resistencia B\n");      
        digitalWrite(RELAY_B, LOW);
        encendidaResistenciaB = false;
      }
    }
  } else {
    if(controlTiempo % 60 == 0) {
      Serial.print("\nApaga resistencia A\n");
      digitalWrite(RELAY_A, LOW);
      encendidaResistenciaA = false;
  
      Serial.print("\nApaga resistencia B\n");      
      digitalWrite(RELAY_B, LOW);
      encendidaResistenciaB = false;
    }
  }
  delay(100);
  controlTiempo++;
  Serial.print(" O");
  Serial.print(controlTiempo / 600);
  Serial.print(":");
  Serial.print((controlTiempo % 600 ) / 10);
  Serial.print("\n");
  
  // escribir el estado de operación en la pantalla
  lcd.setCursor(0, 0);
  lcd.print(temperaturaHorno,1);
  lcd.write(byte(223));
  lcd.print("C");
  lcd.print(" -> ");
  lcd.print(temperaturaSeleccionada);
  lcd.write(byte(223));
  lcd.print("C ");
  lcd.setCursor(0, 1);
  tiempoRestante = tiempoSeleccionado - (controlTiempo / 10);
  if (tiempoRestante > 0) {
    if (tiempoRestante / 60 < 10) {
      txtBHoraRest = "0";
    } else {
      txtBHoraRest = "";      
    }

    if (tiempoRestante % 60 < 10) {
      txtBMinRest = "0";
    } else {
      txtBMinRest = "";      
    }
    
    txtTiempoObjetivo = String(String(txtBHoraRest) + String(tiempoRestante / 60) + ":" + String(txtBMinRest) + String(tiempoRestante % 60));
    lcd.print(txtTiempoObjetivo);
  } else {
    lcd.print(" FIN ");
  }

  if (tiempoSeleccionado / 60 < 10) {
    txtBHoraSel = "0";
  } else {
    txtBHoraSel = "";      
  }

  if (tiempoSeleccionado % 60 < 10) {
    txtBMinSel = "0";
  } else {
    txtBMinSel = "";      
  }

  lcd.print(" -> ");
  txtTiempoObjetivo = String(String(txtBHoraSel) + String(tiempoSeleccionado / 60) + ":" + String(txtBMinSel) + String(tiempoSeleccionado % 60));
  lcd.print(txtTiempoObjetivo);
}
