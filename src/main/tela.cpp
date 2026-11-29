#include "tela.h"

#include <Arduino.h>

#include "config.h"

namespace {
constexpr int16_t kLargura = 320;
constexpr int16_t kAltura = 240;
constexpr uint16_t kCorFundo = 0x0000;
constexpr uint16_t kCorTexto = 0xFFFF;
constexpr uint16_t kCorRealce = 0x07FF;
constexpr uint16_t kCorAlerta = 0xFD20;
constexpr uint16_t kCorErro = 0xF800;
constexpr uint16_t kCorSucesso = 0x07E0;
constexpr uint16_t kCorEscura = 0x7BEF;
constexpr uint16_t kCorCianoEscuro = 0x03EF;
constexpr uint16_t kCorAzul = 0x001F;
constexpr uint16_t kCorVerdeEscuro = 0x03E0;
constexpr uint16_t kCorVinho = 0x7800;
}

Tela::Tela(TFT_eSPI& display) : display_(display) {}

void Tela::iniciar() {
  display_.init();
  display_.setRotation(Config::ROTACAO_TELA);
  if (display_.width() != kLargura || display_.height() != kAltura) {
    Serial.printf("[tela] AVISO: rotacao %u resultou em %dx%d; layout espera 320x240\n",
                  Config::ROTACAO_TELA,
                  display_.width(),
                  display_.height());
  }
  display_.setTextWrap(true);
  display_.fillScreen(kCorFundo);
}

void Tela::desenharBase(const char* titulo, uint16_t corCabecalho) {
  display_.fillScreen(kCorFundo);
  display_.fillRect(0, 0, kLargura, 38, corCabecalho);
  display_.setTextColor(kCorTexto);
  display_.setTextSize(2);
  display_.setCursor(12, 10);
  display_.print(titulo);
  display_.drawFastHLine(0, kAltura - 24, kLargura, kCorEscura);
}

void Tela::desenharMensagem(const char* mensagem, uint16_t cor) {
  display_.setTextColor(cor);
  display_.setTextSize(2);
  display_.setCursor(16, 72);
  display_.print(mensagem != nullptr ? mensagem : "");
}

void Tela::desenharVazao(float vazaoMlPorHora, int16_t y) {
  display_.setTextColor(kCorTexto);
  display_.setTextSize(2);
  display_.setCursor(18, y);
  display_.print("Vazao: ");
  display_.print(vazaoMlPorHora, 1);
  display_.print(" mL/h");
}

void Tela::Inicio() {
  desenharBase("SIR INGA", kCorCianoEscuro);
  display_.setTextColor(kCorTexto);
  display_.setTextSize(2);
  display_.setCursor(24, 88);
  display_.println("Bomba de seringa");
  display_.setTextColor(kCorRealce);
  display_.setCursor(24, 142);
  display_.println("Pressione o encoder para iniciar");
}

void Tela::ConfiguracaoVazao(float vazaoMlPorHora) {
  desenharBase("CONFIGURAR VAZAO", kCorAzul);
  display_.setTextColor(kCorTexto);
  display_.setTextSize(2);
  display_.setCursor(18, 58);
  display_.println("Vazao (mL/h)");
  display_.setTextColor(kCorRealce);
  display_.setTextSize(4);
  display_.setCursor(40, 110);
  display_.print(vazaoMlPorHora, 0);
  display_.setTextSize(2);
  display_.setTextColor(kCorTexto);
  display_.setCursor(18, 184);
  display_.println("Gire: ajustar  Pressione: seguir");
}

void Tela::ConfirmacaoVazao(float vazaoMlPorHora, bool confirmarSelecionado) {
  desenharBase("CONFIRMAR VAZAO", kCorAzul);
  desenharVazao(vazaoMlPorHora, 72);

  display_.setTextSize(2);
  display_.setTextColor(confirmarSelecionado ? kCorRealce : kCorTexto);
  display_.setCursor(28, 132);
  display_.print(confirmarSelecionado ? "> Confirmar" : "  Confirmar");
  display_.setTextColor(confirmarSelecionado ? kCorTexto : kCorRealce);
  display_.setCursor(28, 164);
  display_.print(confirmarSelecionado ? "  Retornar" : "> Retornar");
}

void Tela::ConfiguracaoTempo(uint8_t tempoMinutos) {
  desenharBase("CONFIGURAR TEMPO", kCorAzul);
  display_.setTextColor(kCorTexto);
  display_.setTextSize(2);
  display_.setCursor(18, 72);
  display_.println("Duracao da infusao");
  display_.setTextSize(4);
  display_.setTextColor(kCorRealce);
  display_.setCursor(75, 118);
  display_.print(tempoMinutos);
  display_.setTextSize(2);
  display_.print(" min");
  display_.setTextSize(1);
  display_.setTextColor(kCorTexto);
  display_.setCursor(18, 184);
  display_.println("Gire: ajustar  Pressione: confirmar");
}

void Tela::Confirmacao(float vazaoMlPorHora, uint8_t tempoMinutos) {
  desenharBase("CONFIRMAR PARAMETROS", kCorAzul);
  desenharVazao(vazaoMlPorHora, 82);
  display_.setTextColor(kCorTexto);
  display_.setTextSize(2);
  display_.setCursor(18, 122);
  display_.print("Tempo: ");
  display_.print(tempoMinutos);
  display_.println(" min");
  display_.setTextSize(1);
  display_.setCursor(18, 184);
  display_.println("Confira os parametros antes de continuar");
}

void Tela::ConfiguracaoValida(float vazaoMlPorHora, uint8_t tempoMinutos) {
  desenharBase("CONFIGURACAO VALIDA", kCorVerdeEscuro);
  desenharVazao(vazaoMlPorHora, 76);
  display_.setTextColor(kCorTexto);
  display_.setTextSize(2);
  display_.setCursor(18, 116);
  display_.print("Tempo: ");
  display_.print(tempoMinutos);
  display_.println(" min");
  display_.setTextColor(kCorRealce);
  display_.setCursor(18, 184);
  display_.println("Pressione para iniciar");
}

void Tela::ConfiguracaoInvalida(const char* mensagem) {
  desenharBase("CONFIGURACAO INVALIDA", kCorVinho);
  desenharMensagem(mensagem != nullptr ? mensagem : "Verifique os valores", kCorAlerta);
}

void Tela::Execucao(float vazaoAlvoMlPorHora,
                    float vazaoEstimadaMlPorHora,
                    float rpmMedido,
                    uint8_t tempoRestanteMinutos) {
  desenharBase("INFUSAO EM ANDAMENTO", kCorVerdeEscuro);
  desenharVazao(vazaoAlvoMlPorHora, 54);
  display_.setTextColor(kCorTexto);
  display_.setTextSize(2);
  display_.setCursor(18, 88);
  display_.print("Estimada: ");
  display_.print(vazaoEstimadaMlPorHora, 1);
  display_.println(" mL/h");
  display_.setCursor(18, 120);
  display_.print("Eixo: ");
  display_.print(rpmMedido, 1);
  display_.println(" RPM");
  display_.setCursor(18, 152);
  display_.print("Restante: ");
  display_.print(tempoRestanteMinutos);
  display_.println(" min");
  display_.setTextColor(kCorAlerta);
  display_.setTextSize(1);
  display_.setCursor(18, 188);
  display_.println("Pressione o encoder para parar");
}


void Tela::Falha(const char* mensagem) {
  desenharBase("FALHA", kCorVinho);
  desenharMensagem(mensagem != nullptr ? mensagem : "Verifique o sistema", kCorErro);
  display_.setTextColor(kCorTexto);
  display_.setTextSize(1);
  display_.setCursor(16, 184);
  display_.println("Elimine a causa e pressione para reconhecer");
}

void Tela::Obstrucao() {
  desenharBase("OBSTRUCAO", kCorVinho);
  desenharMensagem("Verifique o caminho do fluido", kCorErro);
  display_.setTextColor(kCorTexto);
  display_.setTextSize(1);
  display_.setCursor(16, 184);
  display_.println("Alarme e parada sao tratados pela aplicacao");
}

void Tela::Concluido() {
  desenharBase("CONCLUIDO", kCorVerdeEscuro);
  desenharMensagem("Operacao finalizada", kCorSucesso);
}
