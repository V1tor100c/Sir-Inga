# Sir Inga — firmware de controle da bomba

Firmware de protótipo para ESP32-WROOM-32, DRV8825, AS5040, encoder EC11, dois fins de curso, buzzer e display ILI9342. A configuração de tela e a pinagem foram alinhadas à placa descrita em [sir_inga_PI1](https://github.com/SamuelCarneiroSilveira/sir_inga_PI1).

## Compilar e gravar

O ambiente principal é `esp32doit-devkit-v1`:

```sh
pio run -e esp32doit-devkit-v1
pio run -e esp32doit-devkit-v1 -t upload
pio device monitor -b 115200
```

O `platformio.ini` fixa PlatformIO Espressif32 6.10.0 e TFT_eSPI 2.5.43. A tela usa ILI9342, cores RGB invertidas conforme a placa, e SPI nos GPIO 18/19/23/5/17/16. A aplicação espera paisagem, 320 × 240; se a inicialização produzir outra dimensão, a serial mostra um aviso. Ajuste `Config::ROTACAO_TELA` se a orientação física exigir outra rotação que mantenha 320 × 240.

## Testes isolados dos componentes

Cada teste tem seu próprio environment; grave apenas o teste do componente que deseja verificar. Todos usam Serial Monitor a 115200 baud.

| Environment | O que testa |
| --- | --- |
| `Devices-MOTOR` | Uma volta no sentido de avanço e uma no de retorno; monitora nFAULT e para diante do fim de curso no sentido do movimento. |
| `Devices-ENCODER` | Leitura passiva do AS5040; gire o eixo à mão e confira aproximadamente 1024 contagens por volta e pulsos de Index. |
| `Devices-FIM` | Leitura com debounce dos fins superior e inferior, com motor desabilitado. |
| `Devices-TELA` | Diagnóstico SPI, dimensões e ciclo RGB na orientação paisagem 320 × 240. |
| `Devices-BOTOES` | Rotação e botão do EC11, LEDs de direção e bipes curto/longo. |
| `Devices-BUZZER` | Sequência de bipes do buzzer ativo. |
| `Devices-LEDS` | Pisca alternado dos dois LEDs de status. |

Exemplo de compilação e gravação do teste dos fins de curso:

```sh
pio run -e Devices-FIM
pio run -e Devices-FIM -t upload
pio device monitor -b 115200
```

`pio run` compila todos os environments, inclusive o firmware principal. O teste `Devices-MOTOR` movimenta o eixo; deixe o mecanismo em posição segura e mantenha atenção aos fins de curso.

## Comportamento

- O encoder EC11 ajusta vazão e duração; o botão avança entre as telas e inicia ou para a operação.
- A interface verifica se o volume solicitado cabe na seringa e se a vazão corresponde à faixa configurada do motor.
- O controle do motor roda em uma tarefa FreeRTOS separada. Ele gera pulsos STEP por LEDC, mede o eixo pelo AS5040 e aplica um controlador PI com rampa.
- Fim de curso, falha do driver, sentido inesperado ou ausência de movimento param o motor e são mostrados como falha.
- Durante a execução, a interface mostra vazão estimada, RPM e tempo restante.

## Pinos e polaridades da placa

| Função | GPIO | Ativo / observação |
| --- | ---: | --- |
| STEP / DIR / nENBL / nFAULT | 25 / 26 / 27 / 33 | nENBL baixo habilita; nFAULT baixo indica falha; DIR alto avança o êmbolo |
| AS5040 A / B / Index | 14 / 15 / 13 | quadratura x4; 1024 contagens por volta |
| EC11 A / B / botão | 22 / 21 / 36 | botão baixo; GPIO36 precisa do pull-up externo da placa |
| Fim superior / inferior | 34 / 39 | ativos em baixo, com pull-up externo |
| Buzzer / LEDs | 32 / 4 / 2 | buzzer e LEDs ativos em alto |
| TFT SPI CS / DC / RST / SCK / MISO / MOSI | 5 / 17 / 16 / 18 / 19 / 23 | controlador ILI9342 |

O projeto da placa informa fonte de 12 V para o DRV8825, microstepping 1/16 e VREF de 0,37 V. Confirme alimentação, jumpers e corrente no hardware antes de acionar o motor.

## Calibração mecânica pendente

Os valores geométricos atuais em `src/main/config.h` foram marcados como confirmados para esta montagem:

- `volume_seringa_ml` = 5 mL;
- `area_seringa_mm2` = 113,1 mm²;
- `fuso_avanco_mm_por_volta` = 1 mm/volta.

O cálculo do volume e da vazão depende desses parâmetros. Os limites de vazão/duração e os ganhos PI ainda precisam de validação na bancada. A direção de avanço está configurada como DIR alto, conforme medição da placa; `SINAL_ENCODER_AVANCO` está em +1 com o decodificador x4 deste firmware. Confirme que, ao mover o êmbolo para baixo, as contagens do encoder aumentam antes de fechar o ensaio de bancada.

## Primeiro ensaio de bancada

1. Com o motor desabilitado, confira a orientação da tela e a navegação pelo botão/encoder; valide a continuidade dos fins de curso com multímetro.
2. Confira nFAULT e a alimentação do DRV8825; a placa requer VM de 12 V.
3. Com o conjunto mecânico sem fluido e em posição segura, faça uma execução curta e confirme que DIR alto empurra o êmbolo e que o encoder aumenta no mesmo sentido.
4. Acione cada fim de curso manualmente durante o movimento e confirme a parada/falha.
5. Meça a área efetiva da seringa e valide vazão e volume antes de usar os parâmetros de produção.

O build foi verificado no ambiente principal. A tela, direção, calibração, parada física e vazão ainda precisam de validação na placa real.
