#pragma once

#include <TFT_eSPI.h>
#include <stdint.h>

// Camada de apresentacao. Recebe o driver configurado pelo codigo da placa
// e desenha as telas da aplicacao sem controlar a maquina de estados.
class Tela {
 public:
  explicit Tela(TFT_eSPI& display);

  void iniciar();

  void Inicio();
  void ConfiguracaoVazao(float vazaoMlPorHora);
  void ConfirmacaoVazao(float vazaoMlPorHora, bool confirmarSelecionado);
  void ConfiguracaoTempo(uint8_t tempoMinutos);
  void Confirmacao(float vazaoMlPorHora, uint8_t tempoMinutos);
  void ConfiguracaoValida(float vazaoMlPorHora, uint8_t tempoMinutos);
  void ConfiguracaoInvalida(const char* mensagem);
  void Execucao(float vazaoAlvoMlPorHora,
                float vazaoEstimadaMlPorHora,
                float rpmMedido,
                uint8_t tempoRestanteMinutos);
  // void Invalido(const char* mensagem);
  void Falha(const char* mensagem);
  void Obstrucao();
  void Concluido();

 private:
  TFT_eSPI& display_;

  void desenharBase(const char* titulo, uint16_t corCabecalho);
  void desenharMensagem(const char* mensagem, uint16_t cor);
  void desenharVazao(float vazaoMlPorHora, int16_t y);
};
