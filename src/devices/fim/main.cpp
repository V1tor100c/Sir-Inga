// Teste isolado dos dois fins de curso; o motor permanece desabilitado.
// Na placa: GPIO39/J_END1 e inferior; GPIO34/J_END2 e superior. Ativo em LOW.
#include <Arduino.h>

#include "../../main/config.h"

namespace {
struct ChaveFim {
  uint8_t pino;
  uint8_t led;
  const char *nome;
  bool estadoEstavel;
  bool leituraAnterior;
  uint32_t ultimaMudancaMs;
  uint32_t acionamentos;
};

constexpr uint32_t kDebounceMs = 50;
ChaveFim chaves[] = {
    {Config::PIN_FIM_INFERIOR, Config::PIN_LED_STATUS_2, "J_END1 / inferior",
     false, false, 0, 0},
    {Config::PIN_FIM_SUPERIOR, Config::PIN_LED_STATUS_1, "J_END2 / superior",
     false, false, 0, 0},
};

bool lerAtivado(uint8_t pino) {
  return digitalRead(pino) == Config::NIVEL_ATIVO_FIM;
}
}  // namespace

void setup() {
  pinMode(Config::PIN_ENABLE_MOTOR_N, OUTPUT);
  digitalWrite(Config::PIN_ENABLE_MOTOR_N, Config::NIVEL_MOTOR_DESABILITADO);
  pinMode(Config::PIN_FIM_INFERIOR, Config::MODO_FIM);
  pinMode(Config::PIN_FIM_SUPERIOR, Config::MODO_FIM);
  pinMode(Config::PIN_LED_STATUS_1, OUTPUT);
  pinMode(Config::PIN_LED_STATUS_2, OUTPUT);

  Serial.begin(115200);
  delay(300);
  Serial.println("Teste dos fins de curso; motor desabilitado. Pressione e solte cada chave.");
  const uint32_t agora = millis();
  for (ChaveFim &chave : chaves) {
    chave.estadoEstavel = chave.leituraAnterior = lerAtivado(chave.pino);
    chave.ultimaMudancaMs = agora;
    digitalWrite(chave.led, chave.estadoEstavel ? HIGH : LOW);
    Serial.printf("%s GPIO%u: %s\n", chave.nome, chave.pino,
                  chave.estadoEstavel ? "ACIONADO" : "livre");
  }
}

void loop() {
  const uint32_t agora = millis();
  for (ChaveFim &chave : chaves) {
    const bool leitura = lerAtivado(chave.pino);
    if (leitura != chave.leituraAnterior) {
      chave.leituraAnterior = leitura;
      chave.ultimaMudancaMs = agora;
    }

    if (leitura != chave.estadoEstavel &&
        (uint32_t)(agora - chave.ultimaMudancaMs) >= kDebounceMs) {
      chave.estadoEstavel = leitura;
      if (leitura) ++chave.acionamentos;
      digitalWrite(chave.led, leitura ? HIGH : LOW);
      Serial.printf("%s: %s (acionamentos: %lu)\n", chave.nome,
                    leitura ? "ACIONADO" : "livre",
                    static_cast<unsigned long>(chave.acionamentos));
    }
  }
  delay(2);
}
