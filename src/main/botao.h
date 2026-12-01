#pragma once

#include "config.h"

// Evento emitido uma vez quando o estado eletrico do botao estabiliza.
enum class EventoBotao : uint8_t {
  Nenhum,
  Pressionado,
  Solto,
  Horario,
  AntiHorario,
  SemGirar
};

class Botao {
 public:
  // modoPino e nivelPressionado dependem de como o botao foi ligado.
  // Com INPUT_PULLUP, normalmente nivelPressionado e LOW.
  explicit Botao(uint8_t pino_botao,
                 uint8_t pino_encoderA,
                 uint8_t pino_encoderB,
                 uint8_t modoPino = INPUT_PULLUP,
                 uint8_t nivelPressionado = LOW,
                 uint32_t debounceMs = 30);

  void iniciar();

  EventoBotao atualizar(uint32_t agoraMs = millis());

  Botao(const Botao &) = delete;
  Botao &operator=(const Botao &) = delete;

 private:
  static void IRAM_ATTR interrupcaoEncoder();
  void IRAM_ATTR atualizarEncoder();

  uint8_t pino_;
  uint8_t pino_encoderA_;
  uint8_t pino_encoderB_;
  uint8_t modoPino_;
  uint8_t nivelPressionado_;
  uint32_t debounceMs_;
  Stream* entradaSerial_ = nullptr;
  uint32_t instanteUltimaMudanca_ = 0;
  uint8_t leituraAnterior_Botao = HIGH;
  uint8_t estadoEstavel_ = HIGH;
  bool iniciado_ = false;

  portMUX_TYPE muxEncoder_ = portMUX_INITIALIZER_UNLOCKED;
  volatile uint8_t estadoAnteriorEncoder_ = 0;
  volatile int32_t transicoesEncoder_ = 0;

  int lerEncoder();
  EventoBotao lerRotacao();

  // A interface usa uma instancia do encoder EC11.
  static Botao *instancia_;
};
