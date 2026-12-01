// Diagnostico da TFT ILI9342 em paisagem, usando a mesma biblioteca/config do firmware.
#include <Arduino.h>
#include <TFT_eSPI.h>

#include "../../main/config.h"

namespace {
TFT_eSPI tela;
constexpr uint16_t kCores[] = {TFT_RED, TFT_GREEN, TFT_BLUE};
constexpr const char *kNomesCores[] = {"VERMELHO", "VERDE", "AZUL"};
uint8_t indiceCor = 0;
uint32_t ultimaTrocaMs = 0;

void mostrarDiagnostico() {
  tela.fillScreen(kCores[indiceCor]);
  tela.drawRect(0, 0, tela.width(), tela.height(), TFT_WHITE);
  tela.setTextColor(TFT_WHITE, kCores[indiceCor]);
  tela.setTextSize(2);
  tela.setCursor(18, 24);
  tela.println("Teste TFT ILI9342");
  tela.setCursor(18, 70);
  tela.printf("Cor: %s", kNomesCores[indiceCor]);
  tela.setCursor(18, 110);
  tela.printf("Resolucao: %d x %d", tela.width(), tela.height());
  tela.setCursor(18, 150);
  tela.println("Modo SPI / RGB");
  Serial.printf("TFT: cor=%s tamanho=%dx%d\n", kNomesCores[indiceCor],
                tela.width(), tela.height());
}
}  // namespace

void setup() {
  pinMode(Config::PIN_ENABLE_MOTOR_N, OUTPUT);
  digitalWrite(Config::PIN_ENABLE_MOTOR_N, Config::NIVEL_MOTOR_DESABILITADO);
  Serial.begin(115200);
  delay(300);

  tela.init();
  tela.setRotation(Config::ROTACAO_TELA);
  const uint8_t modo = tela.readcommand8(0x0A, 1);
  Serial.printf("Teste TFT: modo 0x0A=%02X (%s), dimensoes=%dx%d\n", modo,
                modo == 0x9C ? "display responde" : "verifique SPI/RESET",
                tela.width(), tela.height());
  if (tela.width() != 320 || tela.height() != 240) {
    Serial.println("AVISO: layout esperado em paisagem, 320x240; ajuste ROTACAO_TELA.");
  }

  mostrarDiagnostico();
  ultimaTrocaMs = millis();
}

void loop() {
  const uint32_t agora = millis();
  if ((uint32_t)(agora - ultimaTrocaMs) >= 1500) {
    ultimaTrocaMs = agora;
    indiceCor = (indiceCor + 1) % (sizeof(kCores) / sizeof(kCores[0]));
    mostrarDiagnostico();
  }
}
