# Relatório: Controle Automático de Iluminação com STM32

**Integrantes:** Jean (firmware e README) · Kelvin (hardware) · validação e documentação divididas entre os dois
**Repositório:** https://github.com/jeanlineker/stm32-controle-iluminacao

> **Como usar este relatório.** As partes de projeto (seções 1 a 4) já estão escritas. Os
> campos **"Obtido"** e as figuras de medição (seção 5) devem ser preenchidos com os dados reais,
> depois de executar o [plano de testes](../plano-de-testes.md). Não invente valores: se um
> teste falhar, registre o que aconteceu e o que foi corrigido.
> Os itens marcados com ⬜ ainda não foram medidos ou dependem dos arquivos de hardware do Kelvin.

## 1. Resumo

O sistema mede a luminosidade com um BH1750 (I2C, 100 kHz) a cada 200 ms e controla por PWM o
brilho de um LED de iluminação: acende abaixo de um limite, com brilho maior quanto mais
escuro, e apaga acima do limite + 20 lx de histerese. Dois botões ajustam o limite (50 a
1000 lx, passos de 50 lx) e um LED verde indica operação normal (1 Hz) ou falha do sensor
(5 Hz). O firmware é bare-metal (registradores, sem HAL/CubeMX) e roda em um Blue Pill
encaixado em uma placa própria de 2 camadas.

## 2. Hardware

### 2.1 Esquemático

Esquemático em PDF: [`hardware/pdf/Esquematico.pdf`](../../hardware/pdf/Esquematico.pdf); projeto KiCad em
[`hardware/cad/`](../../hardware/cad/).
⬜ Os cálculos de consumo, queda de tensão, pull-ups e resistores dos LEDs ainda precisam ser anexados (Kelvin).

### 2.2 Layout

| Vista superior | F.Cu | B.Cu (plano de GND) |
|---|---|---|
| ![](../../hardware/3d/layout-topo.png) | ver [`Layout.pdf`](../../hardware/pdf/Layout.pdf) | ![](../../hardware/3d/layout-bcu.png) |

Placa de 82 × 68 mm, 2 camadas, 1 via de sinal. Toda a face inferior é plano de GND e a superior
leva os sinais (0,30 mm) e o +3V3 (0,50 mm). As folgas seguem as regras da JLCPCB com margem.

### 2.3 ERC e DRC

| Verificação | Resultado esperado | Obtido |
|---|---|---|
| ERC do KiCad 10.0.8 | 0 erros | **0 erros, 0 avisos** (`docs/capturas/erc.txt`) |
| DRC do KiCad 10.0.8 (zona preenchida) | 0 erros | **0 violações, 0 pads sem conexão** (`docs/capturas/drc.txt`, `drc.json`) |
| Paridade esquemático × PCB | 0 divergências | **0 divergências** |

O KiCad listou checagens padrão ignoradas: ausência de *courtyard*, trilha não centrada na via, perfil de *tuning*, filtros de footprint e tipo de footprint (DRC), e rótulo global único, quatro pontos unidos, modelo SPICE e filtros de footprint (ERC).

## 3. Firmware

### 3.1 Arquitetura

```
src/main.c        laço principal: app_executa() + WFI
src/app.c         integração: botões -> limite, TIM3 -> leitura -> controle -> PWM
src/controle.c    regra de liga/desliga com histerese e cálculo do brilho (pura)
src/debounce.c    debounce por contagem de amostras estáveis (puro)
drivers/          clock, systick, gpio, i2c, tim, bh1750 (só registradores)
include/          stm32f103.h (mapa de registradores escrito à mão) e config.h
```

Interrupções: SysTick (1 ms, contador), TIM3 (200 ms, só levanta uma flag). O I2C roda por
polling no laço principal, com timeout de 5 ms em cada espera de flag.

### 3.2 Resultados de compilação

| Item | Valor |
|---|---|
| Flash usada | 2816 B (text) + 4 B (data) no GCC do Ubuntu; 2780 B + 4 B no xPack GCC 15.2.1 (Windows). Medido com `arm-none-eabi-size` (`docs/capturas/t0_*.txt`) |
| RAM estática | 76 B de .bss + 1 KB de pilha reservada |
| Testes unitários (`make test`) | 60 verificações, 0 falhas |

## 4. Protocolo I2C (BH1750)

| Item | Valor |
|---|---|
| Endereço | 0x23 (ADDR = GND): 0x46 na escrita, 0x47 na leitura |
| Taxa | 100 kHz (Sm): CCR = 180, TRISE = 37 com PCLK1 = 36 MHz |
| Inicialização | `S 46 A 01 A P` (Power On) · `S 46 A 07 A P` (Reset) · `S 46 A 10 A P` (contínuo H-Res) |
| Leitura (a cada 200 ms) | `S 47 A MSB A LSB N P` (o mestre dá NACK no último byte) |
| Conversão | lux = valor bruto / 1,2 (em inteiros: bruto × 5 / 6) |
| Duração de uma leitura | 4 bytes × 9 bits / 100 kHz ≈ 0,36 ms (+ START/STOP) |

## 5. Validação

> Preencher com as medições reais. Figuras em `docs/capturas/`.

| ID | Esperado | Obtido | OK? |
|---|---|---|---|
| T0 | 0 falhas | 60 verificações, 0 falhas | ✅ |
| T1 | 3,3 V ± 5 % | ST-Link mediu 3,25 V (referência); ⬜ medir com multímetro | ⬜ |
| T2 | `Verified OK` | `Verified OK` (`capturas/bancada_2026-12-18.txt`) | ✅ |
| T3 | LEDs respondem ao BSRR | PA3 responde ao BSRR e o LED verde pisca (1 Hz com sensor ok, 5 Hz com falha) depois de refeita a solda do pino A3; D1 (branco) acende com o PWM | ✅ |
| T4 | eventos = apertos; trepidação < 20 ms | **20/20** eventos (botão +, com a placa zerada às 11:01:55), 0 no botão −; antes, 26/26 numa rodada extra; ⬜ trepidação no analisador | ✅ |
| T5 | 100 kHz ± 10 % | ⬜ ___ kHz | ⬜ |
| T6 | 0x23 + ACK, 2 bytes, NACK final | ⬜ | ⬜ |
| T7 | 200 ms ± 1 % | ⬜ ___ ms | ⬜ |
| T8 | erro < 20 % | ⬜ ver tabela 5.1 | ⬜ |
| T9 | liga < limite, desliga > limite + 20 | limite 200: liga com lux 0; desliga com lux 428 (lanterna); com lux 214 (faixa 200–220) **permanece apagada por 17 s** e, se já estava acesa, permanece acesa (20 %) | ✅ |
| T10 | passo 50; 50 ≤ limite ≤ 1000 | passo de 50 lx; satura em 50 e em 1000 | ✅ |
| T11 | 5 Hz + modo seguro, retoma sozinho | modo seguro (luz 100 %) e retomada automática confirmados várias vezes; ⬜ LED de status a 5 Hz e tempo de retomada | ⬜ |
| T12 | 1 kHz; duty = brilho | `CCR3` = 0, 420 e 1000 (0 %, 42 % e 100 %); 42 % confere com a fórmula (lux 214, limite 300); ⬜ frequência e duty no analisador | ⬜ |
| T13 | registradores conforme a tabela | todos conforme a tabela (GPIOB CRL = `0xEE484444`, ver nota); ⬜ sessão completa com breakpoint | ✅ |
| T14 | ERC/DRC sem erros | 0 erros / 0 avisos (KiCad 10.0.8) | ✅ |

**Nota T13:** `GPIOB->CRL` lido como `0xEE484444`: PB6/PB7 estão certos (`0xE`) e o nibble de PB4 vale `0x8` porque esse pino é o NJTRST do SWJ (o chip o configura com pull após o reset). O roteiro de GDB foi corrigido.

### 5.1 Lux medido × referência (T8)

| Condição | Luxímetro (lx) | `lux_atual` (lx) | Erro (%) |
|---|---|---|---|
| Sensor coberto | ⬜ | ⬜ | ⬜ |
| Luz ambiente da sala | ⬜ | ⬜ | ⬜ |
| Lanterna a 20 cm | ⬜ | ⬜ | ⬜ |

### 5.2 Capturas

- Figura 1: quadro de leitura do I2C decodificado (`t5_t6_i2c.png`). ⬜
- Figura 2: período de 200 ms entre leituras (`t7_periodo.png`). ⬜
- Figura 3: PWM em PA2 com o sensor coberto e descoberto (`t9_controle.png`, `t12_pwm.png`). ⬜
- Figura 4: trepidação do botão e resposta ao debounce (`t4_botao.png`). ⬜
- Figura 5: falha e retomada do sensor (`t11_falha.png`). ⬜

## 6. Conclusões

⬜ *Preencher depois dos testes: compare cada resultado com o esperado e explique as
diferenças (por exemplo, erro do luxímetro do celular, tolerância do cristal, capacitância
real do barramento). Possíveis melhorias: driver de MOSFET para uma lâmpada real, leitura do
I2C por interrupção ou DMA, modo de baixo consumo entre leituras e fabricação da placa.*

## 7. Contribuição de cada integrante

**Jean:** responsável principal pelo firmware. Escreveu o mapa de registradores
(`stm32f103.h`), o startup e o linker script, o Makefile e a configuração do OpenOCD, os
drivers de clock, SysTick, GPIO, I2C (com recuperação de barramento e timeouts), TIM2/TIM3 e
BH1750, a lógica de controle e o debounce, os testes unitários, o script de GDB e o roteiro de
depuração. Também escreveu o README, o texto da proposta e este relatório. Escreveu o plano de testes. Na validação, ficou com os
testes de comunicação e firmware (T0, T2, T5–T13). Revisou o esquemático e o layout.

**Kelvin:** responsável principal pelo hardware. Fez o esquemático, o layout de 2 camadas com
plano de GND, o símbolo e o footprint do Blue Pill, as regras de DRC, os Gerbers, a furação, a BOM e as
renderizações, com ERC e DRC executados no KiCad. ⬜ Cálculos de consumo, queda de tensão e pull-ups: a anexar.
Na proposta, fez o diagrama de blocos, a lista de componentes e o custo. Na validação, escreveu o script de análise das capturas e ficou com os
testes de hardware (T1, T3, T4, T14). Revisou os drivers de GPIO e I2C.

> ⬜ O parágrafo do Kelvin deve ser **revisado por ele** depois do commit dos arquivos, para refletir o que ele de fato fez.

**Os dois:** conclusões, revisão cruzada do relatório e ensaio da defesa oral.
