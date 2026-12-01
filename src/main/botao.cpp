#include "botao.h"

Botao *Botao::instancia_ = nullptr;

Botao::Botao(uint8_t pino,
             uint8_t pino_encoderA,
             uint8_t pino_encoderB,
             uint8_t modoPino,
             uint8_t nivelPressionado,
             uint32_t debounceMs)
    : pino_(pino),
      pino_encoderA_(pino_encoderA),
      pino_encoderB_(pino_encoderB),
      modoPino_(modoPino),
      nivelPressionado_(nivelPressionado),
      debounceMs_(debounceMs) {}

void Botao::iniciar() {
  pinMode(pino_, modoPino_);
  pinMode(pino_encoderA_, INPUT);
  pinMode(pino_encoderB_, INPUT);

  // Assume o nivel atual como inicial; nao gera clique falso ao ligar.
  leituraAnterior_Botao = digitalRead(pino_);
  estadoEstavel_ = leituraAnterior_Botao;
  instanteUltimaMudanca_ = millis();
  iniciado_ = true;

  instancia_ = this;
  estadoAnteriorEncoder_ = static_cast<uint8_t>(lerEncoder());
  transicoesEncoder_ = 0;
  attachInterrupt(digitalPinToInterrupt(pino_encoderA_), interrupcaoEncoder,
                  CHANGE);
  attachInterrupt(digitalPinToInterrupt(pino_encoderB_), interrupcaoEncoder,
                  CHANGE);
}

EventoBotao Botao::atualizar(uint32_t agoraMs) {
  if (!iniciado_) {
    return EventoBotao::Nenhum;
  }

  const EventoBotao eventoRotacao = lerRotacao();
  if (eventoRotacao != EventoBotao::SemGirar) {
    return eventoRotacao;
  }

  const uint8_t leituraAtual = digitalRead(pino_);
  if (leituraAtual != leituraAnterior_Botao) {
    leituraAnterior_Botao = leituraAtual;
    instanteUltimaMudanca_ = agoraMs;
  }

  // Subtracao sem sinal continua correta quando millis() retorna a zero.
  if ((uint32_t)(agoraMs - instanteUltimaMudanca_) < debounceMs_ ||
      leituraAtual == estadoEstavel_) {
    return EventoBotao::Nenhum;
  }

  estadoEstavel_ = leituraAtual;
  return estadoEstavel_ == nivelPressionado_
             ? EventoBotao::Pressionado
             : EventoBotao::Solto;
}

int Botao::lerEncoder(){
  int A = digitalRead(pino_encoderA_);
  int B = digitalRead(pino_encoderB_);
  return (A << 1) | B;
}

void IRAM_ATTR Botao::interrupcaoEncoder() {
  if (instancia_ != nullptr) {
    instancia_->atualizarEncoder();
  }
}

void IRAM_ATTR Botao::atualizarEncoder() {
  portENTER_CRITICAL_ISR(&muxEncoder_);

  const uint8_t estadoAtual = static_cast<uint8_t>(
      (digitalRead(pino_encoderA_) << 1) | digitalRead(pino_encoderB_));
  const uint8_t estadoAnterior = estadoAnteriorEncoder_;
  const uint8_t mudancas = estadoAnterior ^ estadoAtual;

  // O EC11 usa quadratura: cada transicao valida muda apenas A ou B.
  // O sentido depende do estado do outro canal no instante da transicao.
  if (mudancas == 0b10) {
    const int8_t sentidoCanalA = (estadoAnterior & 0b01) != 0 ? 1 : -1;
    const int8_t sentidoTransicaoA = (estadoAtual & 0b10) != 0 ? 1 : -1;
    transicoesEncoder_ += sentidoCanalA * sentidoTransicaoA;
  } else if (mudancas == 0b01) {
    const int8_t sentidoCanalB = (estadoAnterior & 0b10) != 0 ? -1 : 1;
    const int8_t sentidoTransicaoB = (estadoAtual & 0b01) != 0 ? 1 : -1;
    transicoesEncoder_ += sentidoCanalB * sentidoTransicaoB;
  }

  // Se os dois bits mudarem juntos, a transicao e invalida e e descartada.
  estadoAnteriorEncoder_ = estadoAtual;
  portEXIT_CRITICAL_ISR(&muxEncoder_);
}

EventoBotao Botao::lerRotacao() {
  // Mantem os eventos acumulados durante desenho da tela ou outras pausas.
  // Um clique completo do EC11 corresponde a quatro transicoes quadratura.
  constexpr int32_t transicoesPorClique = 4;
  EventoBotao evento = EventoBotao::SemGirar;

  portENTER_CRITICAL(&muxEncoder_);
  if (transicoesEncoder_ >= transicoesPorClique) {
    transicoesEncoder_ -= transicoesPorClique;
    evento = EventoBotao::Horario;
  } else if (transicoesEncoder_ <= -transicoesPorClique) {
    transicoesEncoder_ += transicoesPorClique;
    evento = EventoBotao::AntiHorario;
  }
  portEXIT_CRITICAL(&muxEncoder_);

  return evento;
}
