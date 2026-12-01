// Teste do buzzer ativo da placa (GPIO32, nivel alto = toca).
#include <Arduino.h>

#include "../../main/config.h"

void setup() {
  pinMode(Config::PIN_ENABLE_MOTOR_N, OUTPUT);
  digitalWrite(Config::PIN_ENABLE_MOTOR_N, Config::NIVEL_MOTOR_DESABILITADO);
  pinMode(Config::PIN_BUZZER, OUTPUT);
  digitalWrite(Config::PIN_BUZZER, LOW);
  Serial.begin(115200);
  delay(300);
  Serial.println("Teste do buzzer: sequencia curta-curta-longa a cada 3 s.");
}

void loop() {
  constexpr uint16_t kPulsosMs[] = {100, 100, 500};
  for (uint16_t duracao : kPulsosMs) {
    digitalWrite(Config::PIN_BUZZER, HIGH);
    delay(duracao);
    digitalWrite(Config::PIN_BUZZER, LOW);
    delay(150);
  }
  delay(3000);
}
