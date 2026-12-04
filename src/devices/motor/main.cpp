// Teste manual do DRV8825: cada pressionamento inicia o proximo sentido;
// outro pressionamento para. O fim de curso da direcao tambem para o motor.
#include <Arduino.h>

#include "../../main/config.h"

namespace {
constexpr float kVoltasPorSegundo = 0.5f;
constexpr uint32_t kPulsosPorVolta =
    static_cast<uint32_t>(Config::passos_por_volta_motor) * Config::microsteps;
constexpr uint32_t kFrequenciaAlvoHz =
    static_cast<uint32_t>(kVoltasPorSegundo * kPulsosPorVolta);
constexpr uint32_t kFrequenciaPartidaHz = 100;
constexpr uint32_t kAceleracaoHzPorSegundo = 500;
constexpr uint32_t kLarguraPulsoStepUs = 3;

bool motorMovendo = false;
bool sentidoAvancoAtual = true;
bool proximoSentidoAvanco = true;
bool stepAlto = false;
uint32_t inicioMovimentoMs = 0;
uint32_t frequenciaAtualHz = 0;
uint32_t proximaBordaStepUs = 0;

uint8_t leituraAnteriorBotao = HIGH;
uint8_t estadoEstavelBotao = HIGH;
uint32_t instanteUltimaMudancaBotaoMs = 0;

bool falhaDriverAtiva() {
  return digitalRead(Config::PIN_FALHA_DRIVER_N) == Config::NIVEL_FALHA_DRIVER;
}

bool fimSuperiorAtivo() {
  return digitalRead(Config::PIN_FIM_SUPERIOR) == Config::NIVEL_ATIVO_FIM;
}

bool fimInferiorAtivo() {
  return digitalRead(Config::PIN_FIM_INFERIOR) == Config::NIVEL_ATIVO_FIM;
}

// Retorna true uma vez por pressionamento confirmado pelo debounce.
bool pressionamentoNovo(uint32_t agoraMs) {
  const uint8_t leituraAtual = digitalRead(Config::PIN_BOTAO);
  if (leituraAtual != leituraAnteriorBotao) {
    leituraAnteriorBotao = leituraAtual;
    instanteUltimaMudancaBotaoMs = agoraMs;
  }

  if (leituraAtual == estadoEstavelBotao ||
      (uint32_t)(agoraMs - instanteUltimaMudancaBotaoMs) < Config::DEBOUNCE_MS) {
    return false;
  }

  estadoEstavelBotao = leituraAtual;
  return estadoEstavelBotao == Config::NIVEL_PRESSIONADO_BOTAO;
}

void atualizarLeds() {
  digitalWrite(Config::PIN_LED_STATUS_2,
               motorMovendo && sentidoAvancoAtual ? HIGH : LOW);
  digitalWrite(Config::PIN_LED_STATUS_1,
               motorMovendo && !sentidoAvancoAtual ? HIGH : LOW);
}

void pararMotor(const char *motivo, bool inverterProximoSentido) {
  digitalWrite(Config::PIN_STEP, LOW);
  digitalWrite(Config::PIN_ENABLE_MOTOR_N, Config::NIVEL_MOTOR_DESABILITADO);
  motorMovendo = false;
  stepAlto = false;
  frequenciaAtualHz = 0;
  if (inverterProximoSentido) {
    proximoSentidoAvanco = !sentidoAvancoAtual;
  }
  atualizarLeds();
  Serial.println(motivo);
}

bool iniciarMotor() {
  if (falhaDriverAtiva()) {
    Serial.println("Nao iniciou: nFAULT ativo; confira driver e alimentacao.");
    return false;
  }

  const bool superiorAtivo = fimSuperiorAtivo();
  const bool inferiorAtivo = fimInferiorAtivo();
  if (superiorAtivo && inferiorAtivo) {
    Serial.println("Nao iniciou: os dois fins de curso estao ativos.");
    return false;
  }

  // Se ja estiver encostado em um fim, so permite sair dele.
  if (inferiorAtivo) {
    sentidoAvancoAtual = false;
  } else if (superiorAtivo) {
    sentidoAvancoAtual = true;
  } else {
    sentidoAvancoAtual = proximoSentidoAvanco;
  }

  digitalWrite(Config::PIN_DIR,
               sentidoAvancoAtual
                   ? Config::NIVEL_DIR_AVANCO
                   : (Config::NIVEL_DIR_AVANCO == HIGH ? LOW : HIGH));
  delayMicroseconds(5);  // Tempo de setup de DIR antes do primeiro STEP.

  sentidoAvancoAtual ? Serial.println("Movendo no sentido de avanco.")
                     : Serial.println("Movendo no sentido de retorno.");
  frequenciaAtualHz = kFrequenciaPartidaHz;
  inicioMovimentoMs = millis();
  proximaBordaStepUs = micros();
  stepAlto = false;
  motorMovendo = true;
  digitalWrite(Config::PIN_ENABLE_MOTOR_N, Config::NIVEL_MOTOR_HABILITADO);
  atualizarLeds();
  return true;
}

void atualizarMotor() {
  if (!motorMovendo) {
    return;
  }

  if (falhaDriverAtiva()) {
    pararMotor("Parado: nFAULT do driver ficou ativo.", true);
    return;
  }

  const bool fimDaDirecaoAtivo =
      sentidoAvancoAtual ? fimInferiorAtivo() : fimSuperiorAtivo();
  if (fimDaDirecaoAtivo) {
    pararMotor("Parado: fim de curso atingido.", true);
    return;
  }

  const uint32_t decorridoMs = millis() - inicioMovimentoMs;
  const uint64_t incrementoHz =
      (static_cast<uint64_t>(decorridoMs) * kAceleracaoHzPorSegundo) / 1000;
  frequenciaAtualHz = static_cast<uint32_t>(min<uint64_t>(
      static_cast<uint64_t>(kFrequenciaPartidaHz) + incrementoHz,
      kFrequenciaAlvoHz));
  const uint32_t periodoStepUs = 1000000UL / frequenciaAtualHz;

  const uint32_t agoraUs = micros();
  if (static_cast<int32_t>(agoraUs - proximaBordaStepUs) < 0) {
    return;
  }

  if (!stepAlto) {
    digitalWrite(Config::PIN_STEP, HIGH);
    stepAlto = true;
    proximaBordaStepUs = agoraUs + kLarguraPulsoStepUs;
  } else {
    digitalWrite(Config::PIN_STEP, LOW);
    stepAlto = false;
    proximaBordaStepUs = agoraUs + periodoStepUs - kLarguraPulsoStepUs;
  }
}

void configurarPinos() {
  pinMode(Config::PIN_ENABLE_MOTOR_N, OUTPUT);
  digitalWrite(Config::PIN_ENABLE_MOTOR_N, Config::NIVEL_MOTOR_DESABILITADO);
  pinMode(Config::PIN_STEP, OUTPUT);
  digitalWrite(Config::PIN_STEP, LOW);
  pinMode(Config::PIN_DIR, OUTPUT);
  pinMode(Config::PIN_FALHA_DRIVER_N, Config::MODO_FALHA_DRIVER);
  pinMode(Config::PIN_FIM_SUPERIOR, Config::MODO_FIM);
  pinMode(Config::PIN_FIM_INFERIOR, Config::MODO_FIM);
  pinMode(Config::PIN_BOTAO, Config::MODO_BOTOES);
  pinMode(Config::PIN_LED_STATUS_1, OUTPUT);
  pinMode(Config::PIN_LED_STATUS_2, OUTPUT);

  leituraAnteriorBotao = digitalRead(Config::PIN_BOTAO);
  estadoEstavelBotao = leituraAnteriorBotao;
  instanteUltimaMudancaBotaoMs = millis();
}
}  // namespace

void setup() {
  configurarPinos();
  Serial.begin(115200);
  delay(300);

  Serial.printf("Teste DRV8825: alvo %.1f volta/s (%lu micropassos/volta).\n",
                kVoltasPorSegundo,
                static_cast<unsigned long>(kPulsosPorVolta));
  Serial.println("Pressione o botao para iniciar; pressione novamente para parar.");
  Serial.println("Ao iniciar de novo, o sentido sera invertido.");
  Serial.printf("nFAULT inicial: %s\n", falhaDriverAtiva() ? "ATIVO" : "livre");
}

void loop() {
  const uint32_t agoraMs = millis();

  if (pressionamentoNovo(agoraMs)) {
    if (motorMovendo) {
      pararMotor("Parado pelo botao.", true);
    } else {
      iniciarMotor();
    }
  }

  atualizarMotor();

  if (motorMovendo) {
    delayMicroseconds(10);
  } else {
    delay(2);
  }
}
