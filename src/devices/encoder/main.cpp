// Teste passivo do AS5040: gire o eixo a mao com o motor desabilitado.
// O esperado e aproximadamente 1024 contagens entre pulsos consecutivos de Index.
#include <Arduino.h>

#include "../../main/config.h"

namespace {
// Decoder x4 usado no exemplo validado da placa.
constexpr int8_t kTabelaQuadratura[16] = {
    0, -1, 1, 0, 1, 0, 0, -1,
    -1, 0, 0, 1, 0, 1, -1, 0};

volatile int32_t contagemEncoder = 0;
volatile uint32_t contagemIndex = 0;
volatile int32_t contagemNoUltimoIndex = 0;
volatile uint32_t errosQuadratura = 0;
volatile uint8_t estadoAB = 0;

void IRAM_ATTR interrupcaoAB() {
  const uint8_t novoEstado =
      (digitalRead(Config::PIN_ENCODER_EIXO_A) << 1) |
      digitalRead(Config::PIN_ENCODER_EIXO_B);
  if (novoEstado == estadoAB) return;

  const int8_t delta = kTabelaQuadratura[(estadoAB << 2) | novoEstado];
  if (delta == 0) ++errosQuadratura;
  contagemEncoder += delta;
  estadoAB = novoEstado;
}

void IRAM_ATTR interrupcaoIndex() {
  contagemNoUltimoIndex = contagemEncoder;
  ++contagemIndex;
}
}  // namespace

void setup() {
  pinMode(Config::PIN_ENABLE_MOTOR_N, OUTPUT);
  digitalWrite(Config::PIN_ENABLE_MOTOR_N, Config::NIVEL_MOTOR_DESABILITADO);
  pinMode(Config::PIN_ENCODER_EIXO_A, INPUT);
  pinMode(Config::PIN_ENCODER_EIXO_B, INPUT);
  pinMode(Config::PIN_ENCODER_EIXO_INDEX, INPUT);

  Serial.begin(115200);
  delay(300);
  estadoAB = (digitalRead(Config::PIN_ENCODER_EIXO_A) << 1) |
             digitalRead(Config::PIN_ENCODER_EIXO_B);
  attachInterrupt(digitalPinToInterrupt(Config::PIN_ENCODER_EIXO_A), interrupcaoAB, CHANGE);
  attachInterrupt(digitalPinToInterrupt(Config::PIN_ENCODER_EIXO_B), interrupcaoAB, CHANGE);
  attachInterrupt(digitalPinToInterrupt(Config::PIN_ENCODER_EIXO_INDEX), interrupcaoIndex, RISING);

  Serial.println("Teste AS5040: motor desabilitado; gire o eixo lentamente a mao.");
  Serial.printf("A=%d B=%d Index=%d; CSn do modulo deve estar ligado ao GND.\n",
                digitalRead(Config::PIN_ENCODER_EIXO_A),
                digitalRead(Config::PIN_ENCODER_EIXO_B),
                digitalRead(Config::PIN_ENCODER_EIXO_INDEX));
  Serial.println("Uma volta deve produzir cerca de 1024 contagens e um pulso Index.");
}

void loop() {
  static uint32_t indiceAnterior = 0;
  static uint32_t errosAnteriores = 0;
  static uint32_t ultimaImpressaoMs = 0;
  static int32_t contagemAnterior = 0;
  static int32_t posicaoIndexAnterior = 0;

  int32_t contagem;
  int32_t posicaoIndex;
  uint32_t indices;
  uint32_t erros;
  noInterrupts();
  contagem = contagemEncoder;
  posicaoIndex = contagemNoUltimoIndex;
  indices = contagemIndex;
  erros = errosQuadratura;
  interrupts();

  const uint32_t agoraMs = millis();
  if ((contagem != contagemAnterior || indices != indiceAnterior || erros != errosAnteriores) &&
      (uint32_t)(agoraMs - ultimaImpressaoMs) >= 200) {
    const int32_t delta = contagem - contagemAnterior;
    const int32_t contagensPorVolta =
        static_cast<int32_t>(Config::TRANSICOES_ENCODER_POR_VOLTA);
    const int32_t angulo = ((contagem % contagensPorVolta) + contagensPorVolta) %
                           contagensPorVolta;
    Serial.printf("contagem=%ld delta=%ld voltas=%.3f angulo=%.1f graus Index=%lu",
                  static_cast<long>(contagem), static_cast<long>(delta),
                  contagem / static_cast<float>(Config::TRANSICOES_ENCODER_POR_VOLTA),
                  angulo * 360.0f / Config::TRANSICOES_ENCODER_POR_VOLTA,
                  static_cast<unsigned long>(indices));
    if (indices != indiceAnterior) {
      if (indiceAnterior == 0) {
        Serial.printf(" (primeiro Index em %ld)", static_cast<long>(posicaoIndex));
      } else {
        Serial.printf(" (delta Index %ld; esperado +/-1024)",
                      static_cast<long>(posicaoIndex - posicaoIndexAnterior));
      }
    }
    Serial.printf(" erros=%lu\n", static_cast<unsigned long>(erros));
    contagemAnterior = contagem;
    indiceAnterior = indices;
    if (indices != 0) posicaoIndexAnterior = posicaoIndex;
    errosAnteriores = erros;
    ultimaImpressaoMs = agoraMs;
  }
  delay(2);
}
