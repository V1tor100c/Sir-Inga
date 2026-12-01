// Teste dos dois LEDs de status da placa (GPIO4 e GPIO2, ativos em alto).
#include <Arduino.h>

#include "../../main/config.h"

void setup() {
  pinMode(Config::PIN_ENABLE_MOTOR_N, OUTPUT);
  digitalWrite(Config::PIN_ENABLE_MOTOR_N, Config::NIVEL_MOTOR_DESABILITADO);
  pinMode(Config::PIN_LED_STATUS_1, OUTPUT);
  pinMode(Config::PIN_LED_STATUS_2, OUTPUT);
  digitalWrite(Config::PIN_LED_STATUS_1, LOW);
  digitalWrite(Config::PIN_LED_STATUS_2, LOW);
  Serial.begin(115200);
  Serial.println("Teste LEDs: GPIO4 e GPIO2 piscam alternadamente.");
}

void loop() {
  digitalWrite(Config::PIN_LED_STATUS_1, HIGH);
  digitalWrite(Config::PIN_LED_STATUS_2, LOW);
  delay(500);
  digitalWrite(Config::PIN_LED_STATUS_1, LOW);
  digitalWrite(Config::PIN_LED_STATUS_2, HIGH);
  delay(500);
}
