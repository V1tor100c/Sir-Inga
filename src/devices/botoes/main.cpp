// Teste do EC11 e do buzzer ativo, usando os pinos e a tabela do exemplo da placa.
#include <Arduino.h>

#include "../../main/config.h"

namespace {
constexpr int8_t kTabelaQuadratura[16] = {
    0, -1, 1, 0, 1, 0, 0, -1,
    -1, 0, 0, 1, 0, 1, -1, 0};
constexpr uint32_t kDebounceBotaoMs = 30;

uint8_t estadoAB = 0;
int32_t transicoesEncoder = 0;
int32_t cliquesMostrados = 0;
bool botaoEstavel = false;
bool leituraBotaoAnterior = false;
uint32_t ultimaMudancaBotaoMs = 0;
uint32_t botaoApertadoDesdeMs = 0;

void bip(uint16_t duracaoMs) {
  digitalWrite(Config::PIN_BUZZER, HIGH);
  delay(duracaoMs);
  digitalWrite(Config::PIN_BUZZER, LOW);
}
}  // namespace

void setup() {
  pinMode(Config::PIN_ENABLE_MOTOR_N, OUTPUT);
  digitalWrite(Config::PIN_ENABLE_MOTOR_N, Config::NIVEL_MOTOR_DESABILITADO);
  pinMode(Config::PIN_BOTAO_ENCODER_A, INPUT);
  pinMode(Config::PIN_BOTAO_ENCODER_B, INPUT);
  pinMode(Config::PIN_BOTAO, INPUT);  // GPIO36 tem pull-up externo na placa.
  pinMode(Config::PIN_BUZZER, OUTPUT);
  pinMode(Config::PIN_LED_STATUS_1, OUTPUT);
  pinMode(Config::PIN_LED_STATUS_2, OUTPUT);
  digitalWrite(Config::PIN_BUZZER, LOW);
  digitalWrite(Config::PIN_LED_STATUS_1, LOW);
  digitalWrite(Config::PIN_LED_STATUS_2, LOW);

  Serial.begin(115200);
  delay(300);
  estadoAB = (digitalRead(Config::PIN_BOTAO_ENCODER_A) << 1) |
             digitalRead(Config::PIN_BOTAO_ENCODER_B);
  const bool botaoPremido = digitalRead(Config::PIN_BOTAO) == LOW;
  botaoEstavel = leituraBotaoAnterior = botaoPremido;
  ultimaMudancaBotaoMs = millis();

  Serial.printf("Teste EC11: A=GPIO%u B=GPIO%u SW=GPIO%u\n",
                Config::PIN_BOTAO_ENCODER_A, Config::PIN_BOTAO_ENCODER_B,
                Config::PIN_BOTAO);
  Serial.printf("Nivel inicial A/B=%u; botao=%s. Gire e pressione o encoder.\n",
                estadoAB, botaoPremido ? "pressionado" : "solto");
  bip(80);
}

void loop() {
  const uint8_t novoEstadoAB =
      (digitalRead(Config::PIN_BOTAO_ENCODER_A) << 1) |
      digitalRead(Config::PIN_BOTAO_ENCODER_B);
  if (novoEstadoAB != estadoAB) {
    transicoesEncoder += kTabelaQuadratura[(estadoAB << 2) | novoEstadoAB];
    estadoAB = novoEstadoAB;
    digitalWrite(Config::PIN_LED_STATUS_1, transicoesEncoder < 0 ? HIGH : LOW);
    digitalWrite(Config::PIN_LED_STATUS_2, transicoesEncoder > 0 ? HIGH : LOW);

    const int32_t cliques = transicoesEncoder / 4;
    if (cliques != cliquesMostrados && novoEstadoAB == 0b11) {
      Serial.printf("EC11: cliques acumulados=%ld, sentido=%s\n",
                    static_cast<long>(cliques),
                    cliques > cliquesMostrados ? "horario" : "anti-horario");
      cliquesMostrados = cliques;
    }
  }

  const uint32_t agora = millis();
  const bool leituraBotao = digitalRead(Config::PIN_BOTAO) == LOW;
  if (leituraBotao != leituraBotaoAnterior) {
    leituraBotaoAnterior = leituraBotao;
    ultimaMudancaBotaoMs = agora;
  }
  if (leituraBotao != botaoEstavel &&
      (uint32_t)(agora - ultimaMudancaBotaoMs) >= kDebounceBotaoMs) {
    botaoEstavel = leituraBotao;
    if (botaoEstavel) {
      botaoApertadoDesdeMs = agora;
      Serial.println("Botao EC11 pressionado");
    } else {
      const uint32_t duracao = agora - botaoApertadoDesdeMs;
      const bool cliqueLongo = duracao >= 1000;
      Serial.printf("Botao EC11 solto apos %lu ms: clique %s\n",
                    static_cast<unsigned long>(duracao),
                    cliqueLongo ? "longo" : "curto");
      bip(cliqueLongo ? 400 : 60);
    }
  }
  delayMicroseconds(200);
}
