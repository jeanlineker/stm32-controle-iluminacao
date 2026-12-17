# Proposta: Controle Automático de Iluminação com STM32

**Disciplina:** Sistemas Embarcados · 2026
**Integrantes:** Jean e Kelvin (grupo de 2 alunos: escopo obrigatório + pelo menos 1 item opcional)

## 1. Título e objetivo

**Controle Automático de Iluminação com STM32 e sensor BH1750**

Medir a luminosidade do ambiente com o sensor digital BH1750 (I2C) e acender automaticamente
um LED de iluminação quando o valor ficar abaixo de um limite. O brilho é controlado por PWM e
fica mais forte quanto mais escuro estiver o ambiente. Dois botões ajustam o limite e um LED de
status indica operação normal ou falha do sensor. O firmware é bare-metal, sem HAL/CubeMX, e
roda em uma placa própria de 2 camadas (shield para o Blue Pill).

## 2. Divisão de tarefas

| Frente | Responsável principal | Revisor |
|---|---|---|
| Firmware: drivers (GPIO, I2C, TIM, SysTick, BH1750), aplicação, build e depuração | **Jean** | Kelvin |
| README e documentação do firmware | **Jean** | Kelvin |
| Hardware: esquemático, layout da PCB, Gerber, BOM e montagem | **Kelvin** | Jean |
| Validação e documentação: plano de testes, medições, capturas e relatório | **Jean e Kelvin** (divididos abaixo) | cruzada |

Divisão da validação:
- **Kelvin:** testes de hardware (T1, T3, T4, T14) e script de análise das capturas.
- **Jean:** plano de testes (revisado pelo Kelvin), testes de firmware e comunicação (T0, T2, T5–T13),
  sessão de GDB e redação do relatório.
- **Os dois:** conclusões e revisão final do relatório.

## 3. Diagrama de blocos

![Diagrama de blocos](diagrama-blocos.png)

## 4. Lista preliminar de componentes

| Ref. | Componente | Qtd | Datasheet |
|---|---|---|---|
| U1 | Blue Pill (STM32F103C8T6) | 1 | [STM32F103x8/xB (DS5319)](https://www.st.com/resource/en/datasheet/stm32f103c8.pdf) |
| — | Módulo BH1750FVI (GY-302) | 1 | [ROHM BH1750FVI](https://www.mouser.com/datasheet/2/348/bh1750fvi-e-186247.pdf) |
| J1 | Barra fêmea 1x5, 2,54 mm | 1 | — |
| — | Barra fêmea 1x20, 2,54 mm (soquete do U1) | 2 | — |
| R1, R2 | Resistor 4,7 kΩ 1/4 W | 2 | [Yageo CFR](https://www.yageo.com/upload/media/product/productsearch/datasheet/lr/Yageo_LR_CFR_1.pdf) |
| R3, R4 | Resistor 10 kΩ 1/4 W | 2 | idem |
| R5 | Resistor 330 Ω 1/4 W | 1 | idem |
| R6 | Resistor 1 kΩ 1/4 W | 1 | idem |
| SW1, SW2 | Chave táctil Omron B3F-1000 | 2 | [Omron B3F](https://omronfs.omron.com/en_US/ecb/products/pdf/en-b3f.pdf) |
| D1 | LED branco 5 mm | 1 | [Kingbright WP7113QWC/D](https://www.digikey.ca/en/products/detail/kingbright/WP7113QWC-D/26231031) |
| D2 | LED verde 5 mm | 1 | [Kingbright WP7113GD](https://www.digikey.com/en/products/detail/kingbright/WP7113GD/1747662) |
| C1 | Capacitor cerâmico 100 nF | 1 | Vishay K104K15X7RF5TL2 |
| — | ST-Link V2 (gravador/depurador) | 1 | — |

A BOM completa, com códigos de fabricante e links, está em [`hardware/bom.csv`](../../hardware/bom.csv).

## 5. Microcontrolador escolhido

**STM32F103C8T6 (Cortex-M3, 72 MHz, 64 KB de Flash, 20 KB de RAM, LQFP48), no módulo Blue Pill.**

- **Periféricos:** tem tudo o que o projeto usa (I2C1, TIM2 com saída PWM, TIM3, SysTick, GPIO) e
  ainda sobram SPI, UART, ADC e DMA para os itens opcionais.
- **Encapsulamento:** no Blue Pill, o LQFP48 vem soldado junto com o cristal, o LDO e o conector SWD.
  Isso evita soldar um LQFP à mão e mantém o foco no projeto da placa e no firmware.
- **Disponibilidade e custo:** é o kit STM32 mais barato e fácil de achar no Brasil. O manual
  RM0008 é bem documentado e há muito material de bare-metal.
- **Ferramentas livres:** `arm-none-eabi-gcc`, OpenOCD e GDB suportam o chip sem nada proprietário.

## 6. Barramento e dispositivo externo

**I2C1 (PB6 = SCL, PB7 = SDA), 100 kHz, com o sensor BH1750 no endereço 0x23.**

O sensor já devolve a medida em unidades proporcionais a lux (1 lx de resolução no modo H-Res),
o que deixa o protocolo simples de verificar no analisador lógico: 1 byte de comando na
escrita e 2 bytes na leitura.

## 7. Critérios de sucesso

| O que será demonstrado | Como será testado |
|---|---|
| Liga a luz abaixo do limite e desliga acima de limite + 20 lx | Cobrir e descobrir o sensor; ler `lux_atual` e `brilho_atual` no GDB |
| Brilho proporcional à escuridão | Analisador lógico em PA2: duty do PWM em função do lux |
| Ajuste do limite pelos botões (passo de 50 lx, de 50 a 1000 lx) | 20 pressionamentos geram 20 eventos (`contagem_mais` no GDB) |
| I2C correto | Captura com decodificador: endereço 0x23, ACK, 100 kHz ± 10 % |
| Leitura periódica | Intervalo entre quadros de leitura: 200 ms ± 1 % |
| Robustez | Desconectar o sensor: LED de status a 5 Hz, luz em modo seguro, retomada automática |
| Depuração | Breakpoint, registradores dos periféricos e variáveis no GDB via SWD |

O plano completo está em [`docs/plano-de-testes.md`](../plano-de-testes.md).

## 8. Item opcional escolhido

**Uso de timer na leitura e na atuação:** o TIM3 gera a interrupção de 200 ms que dispara a
leitura do sensor e o TIM2 gera o PWM de 1 kHz do LED de iluminação.

## 9. Cronograma

| Semana | Etapa | Jean | Kelvin |
|---|---|---|---|
| 1 | Proposta aprovada | Texto, objetivo, critérios | Diagrama de blocos, componentes, custo |
| 2 | Base do firmware / esquemático | Toolchain, Makefile, linker, startup, clock, GPIO | Esquemático completo, ERC |
| 3 | Barramento / layout | Driver I2C + BH1750, primeira leitura | Layout da PCB, DRC, Gerber, BOM |
| 4 | Integração | TIM2/TIM3, debounce, aplicação, testes no PC | Montagem na protoboard / placa, testes T1, T3, T4 |
| 5 | Validação | T5–T11, capturas, sessão de GDB | Plano de testes, análise das capturas |
| 6 | Entrega | README, relatório, ensaio da defesa | Revisão do relatório, ensaio da defesa |

## 10. Custo estimado

Valores de referência em lojas nacionais e na JLCPCB (dezembro de 2026). Os preços variam
bastante entre fornecedores, então confira antes de comprar.

| Item | Estimativa |
|---|---|
| Blue Pill STM32F103C8T6 | R$ 35 a 60 |
| Módulo BH1750 (GY-302) | R$ 15 a 45 |
| Resistores, LEDs, botões e capacitor | R$ 10 a 15 |
| Barras fêmea (2 × 1x20 + 1 × 1x5) | R$ 6 a 10 |
| PCB (5 unidades na JLCPCB + frete) | R$ 70 a 130 |
| **Total da placa** | **R$ 136 a 260** |
| ST-Link V2 (ferramenta, se o grupo não tiver) | R$ 30 a 50 |
