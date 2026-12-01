// Teste de bancada do DRV8825: uma volta avancando e outra recuando.
// DIR alto avanca o embolo. O teste para no fim de curso da direcao ou em nFAULT.
#include <Arduino.h>

#include "../../main/config.h"

namespace {
constexpr float kVoltasPorSegundo = 0.5f;
constexpr uint32_t kPulsosPorVolta =
    static_cast<uint32_t>(Config::passos_por_volta_motor) * Config::microsteps;
constexpr uint32_t kPeriodoPassoUs =
    static_cast<uint32_t>(1000000.0f / (kVoltasPorSegundo * kPulsosPorVolta));

bool falhaDriverAtiva() {
  return digitalRead(Config::PIN_FALHA_DRIVER_N) == Config::NIVEL_FALHA_DRIVER;
}

bool fimDaDirecaoAtivo(bool avancando) {
  const uint8_t pinoFim = avancando ? Config::PIN_FIM_INFERIOR
                                    : Config::PIN_FIM_SUPERIOR;
  return digitalRead(pinoFim) == Config::NIVEL_ATIVO_FIM;
}

bool girarUmaVolta(bool avancando) {
  digitalWrite(Config::PIN_DIR,
               avancando ? Config::NIVEL_DIR_AVANCO
                         : (Config::NIVEL_DIR_AVANCO == HIGH ? LOW : HIGH));
  delayMicroseconds(5);  // DRV8825 exige DIR estavel antes do proximo STEP.

  for (uint32_t passo = 0; passo < kPulsosPorVolta; ++passo) {
    if (falhaDriverAtiva()) {
      Serial.printf("nFAULT ativo no passo %lu\n", static_cast<unsigned long>(passo));
      return false;
    }
    if (fimDaDirecaoAtivo(avancando)) {
      Serial.printf("Fim de curso da direcao ativo no passo %lu\n",
                    static_cast<unsigned long>(passo));
      return false;
    }

    digitalWrite(Config::PIN_STEP, HIGH);
    delayMicroseconds(3);
    digitalWrite(Config::PIN_STEP, LOW);
    delayMicroseconds(kPeriodoPassoUs - 3);
  }
  return true;
}

void desabilitarMotor() {
  digitalWrite(Config::PIN_ENABLE_MOTOR_N, Config::NIVEL_MOTOR_DESABILITADO);
  digitalWrite(Config::PIN_STEP, LOW);
  digitalWrite(Config::PIN_LED_STATUS_1, LOW);
  digitalWrite(Config::PIN_LED_STATUS_2, LOW);
}
}  // namespace

void setup() {
  // Mantem o driver desabilitado durante a configuracao dos demais pinos.
  pinMode(Config::PIN_ENABLE_MOTOR_N, OUTPUT);
  digitalWrite(Config::PIN_ENABLE_MOTOR_N, Config::NIVEL_MOTOR_DESABILITADO);
  pinMode(Config::PIN_STEP, OUTPUT);
  digitalWrite(Config::PIN_STEP, LOW);
  pinMode(Config::PIN_DIR, OUTPUT);
  pinMode(Config::PIN_FALHA_DRIVER_N, Config::MODO_FALHA_DRIVER);
  pinMode(Config::PIN_FIM_SUPERIOR, Config::MODO_FIM);
  pinMode(Config::PIN_FIM_INFERIOR, Config::MODO_FIM);
  pinMode(Config::PIN_LED_STATUS_1, OUTPUT);
  pinMode(Config::PIN_LED_STATUS_2, OUTPUT);

  Serial.begin(115200);
  delay(300);
  Serial.printf("Teste DRV8825: %lu micropassos/volta a %.1f volta/s\n",
                static_cast<unsigned long>(kPulsosPorVolta), kVoltasPorSegundo);
  Serial.printf("nFAULT inicial: %s\n", falhaDriverAtiva() ? "ATIVO" : "livre");
  if (falhaDriverAtiva()) {
    Serial.println("Confira VM=12 V, corrente do driver e cabos do motor.");
  }
}

void loop() {
  if (falhaDriverAtiva()) {
    desabilitarMotor();
    delay(500);
    return;
  }

  digitalWrite(Config::PIN_ENABLE_MOTOR_N, Config::NIVEL_MOTOR_HABILITADO);
  delay(5);

  Serial.println("Avancando uma volta (DIR alto)");
  digitalWrite(Config::PIN_LED_STATUS_2, HIGH);
  const bool avancou = girarUmaVolta(true);
  digitalWrite(Config::PIN_LED_STATUS_2, LOW);
  delay(500);

  if (avancou && !falhaDriverAtiva()) {
    Serial.println("Recuando uma volta (DIR baixo)");
    digitalWrite(Config::PIN_LED_STATUS_1, HIGH);
    girarUmaVolta(false);
    digitalWrite(Config::PIN_LED_STATUS_1, LOW);
  }

  desabilitarMotor();
  Serial.printf("nFAULT final: %s\n\n", falhaDriverAtiva() ? "ATIVO" : "livre");
  delay(2000);
}
