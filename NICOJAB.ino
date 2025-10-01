#include <Servo.h>
#include <LiquidCrystal_I2C.h>

// --- Objetos Servo ---
Servo servo1; // Válvula soda cáustica (0°=cerrado, 90°=abierto)
Servo servo2; // Boca del recipiente (0°=cerrado, 90°=abierto)
Servo servo3; 
// --- Pines ---
const int btn1 = 2;         // Botón START/Reset
const int btn2 = 9;         // Botón OK para aceite
const int pinSensor = 3;    // Sensor de agua
const int mot1A = 5;        // Motor pin A
const int mot1B = 6;        // Motor pin B
const int buzzer = 8;       // Buzzer

LiquidCrystal_I2C lcd(0x27, 16, 2);  // Dirección I2C 0x27, LCD 16x2

// --- Variables de estado ---
bool procesoCompleto = false;
bool reinicioSolicitado = false;

// --- Funciones ---
void finalizarProceso() {
  for (int i = 0; i < 3; i++) {
    digitalWrite(buzzer, HIGH);
    delay(500);
    digitalWrite(buzzer, LOW);
    delay(300);
  }
  
  lcd.clear();
  lcd.print("LISTO! Retirar");
  lcd.setCursor(0, 1);
  lcd.print("START: Reiniciar");
  
  procesoCompleto = true;
}

void reiniciarMaquina() {
  servo1.write(180);
  servo2.write(180);
  servo3.write(180);
  digitalWrite(mot1A, LOW);
  digitalWrite(mot1B, LOW);
  digitalWrite(buzzer, LOW);
  
  lcd.clear();
  lcd.print("Reiniciando...");
  delay(1000);
  
  procesoCompleto = false;
  reinicioSolicitado = false;
  
  lcd.clear();
  lcd.print("Presione START");
}

// --- Movimiento de servos con mensajes ---
void moverServo(Servo &servo, int angulo, const char* msg) {
  lcd.clear();
  lcd.print(msg);
  servo.write(angulo);
  delay(2000); // Espera para ver el movimiento
}

void ejecutarCiclo() {
  reinicioSolicitado = false;

  // --- Fase Agua con lógica invertida ---
  lcd.clear();
  lcd.print("Ingrese agua...");
  // Antes: esperaba HIGH = agua
  // Ahora: espera LOW = agua
  while (digitalRead(pinSensor) == HIGH) {  
    if (digitalRead(btn1)) {
      reinicioSolicitado = true;
      return;
    }
    delay(50);
  }
  
  // --- Fase Soda Caustica ---
  
  moverServo(servo2, 180, "Cerrando valvula");
  moverServo(servo1, 60, "Agregando soda");
  moverServo(servo1, 180, "Cerrando valvula");
  
  // --- Mezclado inicial ---
  lcd.clear();
  lcd.print("Mezclando (2m)");
  digitalWrite(mot1A, HIGH);
  digitalWrite(mot1B, LOW);
  
  unsigned long startTime = millis();
  while (millis() - startTime < 5000) {
    if (digitalRead(btn1)) {
      reinicioSolicitado = true;
      break;
    }
    delay(50);
  }
  digitalWrite(mot1A, LOW);
  if (reinicioSolicitado) return;
  
  // --- Fase Aceite ---
  lcd.clear();
  lcd.print("Agregue aceite");
  lcd.setCursor(0, 1);
  lcd.print("OK: Continuar");
 moverServo(servo3, 0, "Abriendo boquilla");

  
    
  
  
  while (digitalRead(btn2) == LOW) {
    if (digitalRead(btn1)) {
      reinicioSolicitado = true;
      break;
    }
    delay(50);
  }
  moverServo(servo3, 0, "Cerrando boquilla");
  if (reinicioSolicitado) return;
  
  // --- Mezcla final ---
  lcd.clear();
  lcd.print("Mezcla final (5m)");
  digitalWrite(mot1A, HIGH);
  digitalWrite(mot1B, LOW);
  
  startTime = millis();
  while (millis() - startTime < 10000) {
    if (digitalRead(btn1)) {
      reinicioSolicitado = true;
      break;
    }
    delay(50);
  }
  digitalWrite(mot1A, LOW);
  if (reinicioSolicitado) return;
  
  finalizarProceso();
}

void setup() {
  Serial.begin(9600);
  pinMode(btn1, INPUT);
  pinMode(btn2, INPUT);
  pinMode(mot1A, OUTPUT);
  pinMode(mot1B, OUTPUT);
  pinMode(pinSensor, INPUT);
  pinMode(buzzer, OUTPUT);

  servo1.attach(4);
  servo2.attach(7);
  servo3.attach(12);

  lcd.init();
  lcd.backlight();

  servo1.write(180);
  delay(100);
  servo2.write(180);
  delay(100);
  servo3.write(180);
delay(100);
  lcd.print("Presione START");
}

void loop() {
  if (reinicioSolicitado) {
    reiniciarMaquina();
    return;
  }
  
  if (digitalRead(btn1) && !procesoCompleto) {
    servo2.write(0);
    delay(200);
    ejecutarCiclo();
  }
  
  if (procesoCompleto && digitalRead(btn1)) {
    delay(200);
    reiniciarMaquina();
  }
  
  delay(50);
}