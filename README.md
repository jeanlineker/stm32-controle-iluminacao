<div align="center">

# 💡 Controle Automático de Iluminação com STM32

**Mede a luminosidade com um BH1750 (I2C) e controla por PWM o brilho de um LED de iluminação**
**STM32F103C8T6 (Blue Pill) · BH1750 · I2C · TIM2/TIM3 · bare-metal, sem HAL**

![MCU](https://img.shields.io/badge/MCU-STM32F103C8T6-03234B?logo=stmicroelectronics)
![Linguagem](https://img.shields.io/badge/linguagem-C11-A8B9CC?logo=c)
![Toolchain](https://img.shields.io/badge/toolchain-arm--none--eabi--gcc-blue)
![Debug](https://img.shields.io/badge/debug-OpenOCD%20%2B%20GDB-orange)
![CAD](https://img.shields.io/badge/CAD-KiCad%2010-314CB0?logo=kicad)
![Status](https://img.shields.io/badge/status-validação%20em%20bancada-yellow)

<img src="hardware/3d/vista-3d.png" width="560" alt="Vista 3D da placa">

</div>

---

## 📑 Sumário

1. [Visão geral](#-visão-geral)
2. [Funcionalidades](#-funcionalidades)
3. [Arquitetura do sistema](#-arquitetura-do-sistema)
4. [Hardware](#-hardware)
5. [Mapa de pinos](#-mapa-de-pinos)
6. [Barramento I2C e protocolo do BH1750](#-barramento-i2c-e-protocolo-do-bh1750)
7. [Firmware](#-firmware)
8. [Estrutura do repositório](#-estrutura-do-repositório)
9. [Como compilar, gravar e depurar](#-como-compilar-gravar-e-depurar)
10. [Validação](#-validação)
11. [Atendimento aos requisitos](#-atendimento-aos-requisitos)
12. [Equipe](#-equipe)
13. [Fluxo de trabalho no Git](#-fluxo-de-trabalho-no-git)
14. [Referências](#-referências)

---

## 🔎 Visão geral

Sistema embarcado completo, do esquemático ao firmware. Ele **mede a luminosidade** com o
sensor digital **BH1750** e **acende automaticamente** um LED de iluminação quando a medida
fica abaixo de um limite que o usuário ajusta em dois botões. Abaixo do limite, o brilho
(PWM) cresce quanto mais escuro estiver.

O hardware é um **shield de 2 camadas para o Blue Pill**: o módulo encaixa em duas barras
fêmea e a placa traz os botões, os LEDs e o conector do sensor.

**Premissas de projeto:**
- Nenhuma "caixa preta": clock, GPIO, I2C, timers, SysTick e NVIC são configurados **direto nos
  registradores**. Até o mapa de registradores ([`stm32f103.h`](firmware/include/stm32f103.h)) foi escrito à mão a partir do RM0008.
- Toolchain 100 % livre: `arm-none-eabi-gcc`, `make`, OpenOCD e GDB.
- Firmware modular: drivers separados da lógica, e a lógica testada no PC.
- Hardware reprodutível: um único script gera esquemático, PCB, Gerber, BOM e PDFs, e verifica tudo antes de gravar.

---

## ✨ Funcionalidades

| Recurso | Descrição |
|---|---|
| 📈 Leitura de luminosidade | BH1750 via I2C a cada 200 ms (disparo pelo TIM3), resultado em lux |
| 🔆 Controle automático | Liga quando `lux < limite` e desliga quando `lux > limite + 20 lx` (histerese) |
| 🌗 Brilho proporcional | PWM de 1 kHz no TIM2_CH3: de 20 % (logo abaixo do limite) a 100 % (escuro total) |
| 🔘 Ajuste do limite | Botão **+** e botão **−**, em passos de 50 lx, de 50 a 1000 lx |
| 🧹 Debounce | 20 amostras estáveis de 1 ms (SysTick) |
| 🚦 LED de status | 1 Hz em operação normal, 5 Hz com falha do sensor |
| 🛟 Modo seguro | Se o sensor falhar, a luz vai a 100 % e o sistema tenta reconectar a cada 200 ms |
| 🔧 I2C robusto | Timeout em todas as esperas, recuperação do barramento (9 pulsos de SCL) e reset do periférico |

### Parâmetros (em [`firmware/include/config.h`](firmware/include/config.h))

| Parâmetro | Valor | Observação |
|---|---|---|
| Limite inicial | 300 lx | Iluminação típica de ambiente interno |
| Passo de ajuste | 50 lx | Por pressionamento |
| Faixa do limite | 50 a 1000 lx | Satura nos extremos |
| Histerese | 20 lx | Evita oscilação perto do limite |
| Período de leitura | 200 ms | Maior que o tempo de conversão do BH1750 (máx. 180 ms) |
| PWM | 1 kHz | Acima da percepção de cintilação |

---

## 🧩 Arquitetura do sistema

### Diagrama de blocos

![Diagrama de blocos](docs/proposta/diagrama-blocos.svg)

### Fluxo da aplicação

```mermaid
flowchart TD
    A[Reset] --> B["Clock 72 MHz (HSE x9), SysTick 1 ms, GPIO"]
    B --> C["TIM2 PWM 1 kHz · I2C1 100 kHz · BH1750: Power On, Reset, H-Res contínuo"]
    C --> D["TIM3: interrupção a cada 200 ms"]
    D --> E{Laço principal}
    E -->|"a cada 1 ms"| F["Debounce de PA0/PA1"]
    F -->|"botão aceito"| G["limite ± 50 lx (50..1000)"]
    E -->|"flag do TIM3"| H{Sensor OK?}
    H -->|não| I["Tenta reiniciar I2C + BH1750"]
    H -->|sim| J["Lê 2 bytes: lux = bruto / 1,2"]
    J -->|falha| K["ERRO: luz 100 %, status 5 Hz"]
    J -->|ok| L{"lux vs limite"}
    L -->|"< limite"| M["Liga: brilho 20..100 %"]
    L -->|"> limite + 20"| N["Desliga"]
    E --> O["Pisca status (1 Hz / 5 Hz)"]
    E --> P["WFI: dorme até a próxima interrupção"]
```

---

## 🔌 Hardware

> Projeto KiCad e instruções para abrir/verificar em **[`hardware/cad/README.md`](hardware/cad/README.md)**;
> relatório de layout em [`hardware/pdf/Relatorio_Layout.pdf`](hardware/pdf/Relatorio_Layout.pdf).
>
> ⬜ **Ainda falta (Kelvin):** memória de cálculo de consumo e queda de tensão, e a decisão sobre a proteção das entradas.

| Vista superior | Vista inferior (plano de GND) |
|---|---|
| <img src="hardware/3d/layout-topo.png" width="420"> | <img src="hardware/3d/layout-bcu.png" width="420"> |

Esquemático: [`hardware/pdf/Esquematico.pdf`](hardware/pdf/Esquematico.pdf) · Layout: [`hardware/pdf/Layout.pdf`](hardware/pdf/Layout.pdf)

| Ref. | Componente | Função |
|---|---|---|
| U1 | Blue Pill STM32F103C8T6 (em 2 barras fêmea 1x20) | MCU Cortex-M3 72 MHz; traz LDO, cristal, reset, BOOT e SWD |
| J1 + módulo | BH1750FVI (GY-302) em barra fêmea 1x5 | Sensor de luminosidade I2C, 1 a 65535 lx |
| R1, R2 | 4,7 kΩ | Pull-ups do I2C |
| R3, R4 | 10 kΩ | Pull-up dos botões (botão liga ao GND) |
| R5 / R6 | 330 Ω / 1 kΩ | Limitação de corrente de D1 / D2 |
| SW1, SW2 | Omron B3F-1000 | Botões + e − |
| D1 / D2 | LED 5 mm branco / verde | Iluminação (PWM) / status |
| C1 | 100 nF | Desacoplamento junto ao sensor |

BOM completa com códigos de fabricante e links: [`hardware/bom.csv`](hardware/bom.csv).

**Resumo dos cálculos**

| Item | Resultado |
|---|---|
| Consumo total em 3,3 V | ≈ 43 mA → LDO dissipa ≈ 73 mW; queda no cabo USB ≈ 9 mV |
| Pull-ups do I2C | faixa válida de 0,97 a 11,8 kΩ → **4,7 kΩ** (t_r ≈ 400 ns). R1/R2 são DNP se o GY-302 já tiver pull-ups (em geral 10 kΩ; em paralelo dá ≈ 3,2 kΩ, ainda na faixa) |
| Corrente dos LEDs | D1 ≈ 1,5 mA, D2 ≈ 1,3 mA (limite de 25 mA por pino) |
| Botões | 0,33 mA pressionado; ativo em nível baixo |

**PCB:** 82 × 68 mm, 2 camadas, 1 via de sinal; face inferior inteira é **plano de GND**; trilhas
de 0,30 mm (sinais) e 0,50 mm (+3V3); regras da JLCPCB com folga. KiCad 10.0.8: **ERC 0 erros/0 avisos; DRC 0 violações, 0 pads sem conexão e 0 divergências esquemático × PCB**
([`erc.txt`](docs/capturas/erc.txt), [`drc.txt`](docs/capturas/drc.txt), [`drc.json`](docs/capturas/drc.json); as checagens padrão ignoradas estão listadas nos relatórios).

---

## 📍 Mapa de pinos

| Pino | Função | Configuração (CRL) | Nível lógico | Conector / componente |
|---|---|---|---|---|
| PA0 | Botão **+** | Entrada flutuante (`0x4`) + pull-up externo 10 kΩ | Ativo em 0 (repouso 3,3 V) | SW1, R3 |
| PA1 | Botão **−** | Entrada flutuante (`0x4`) + pull-up externo 10 kΩ | Ativo em 0 (repouso 3,3 V) | SW2, R4 |
| PA2 | LED de iluminação (TIM2_CH3) | AF push-pull 2 MHz (`0xA`) | PWM 0–3,3 V, 1 kHz | R5, D1 |
| PA3 | LED de status | Saída push-pull 2 MHz (`0x2`) | Ativo em 1 | R6, D2 |
| PB6 | I2C1_SCL | AF open-drain 2 MHz (`0xE`) | 3,3 V, pull-up 4,7 kΩ | J1.3, R1 |
| PB7 | I2C1_SDA | AF open-drain 2 MHz (`0xE`) | 3,3 V, pull-up 4,7 kΩ | J1.4, R2 |
| 3V3 (pad 20) | Alimentação das cargas | — | 3,3 V | J1.1, SW1, SW2, R1, R2, C1 |
| GND (pads 19/39/40) | Terra | — | — | Plano inferior, J1.2, J1.5 (ADDR) |
| PA13 / PA14 | SWDIO / SWCLK | Padrão após o reset | 3,3 V | Conector SWD do Blue Pill |

---

## 📡 Barramento I2C e protocolo do BH1750

| Parâmetro | Valor |
|---|---|
| Periférico | I2C1 (PB6/PB7, sem remapeamento) |
| Modo | Standard mode, **100 kHz** |
| PCLK1 | 36 MHz → `I2C_CR2.FREQ = 36` |
| `I2C_CCR` | 36 MHz / (2 × 100 kHz) = **180** |
| `I2C_TRISE` | 1000 ns × 36 MHz + 1 = **37** |
| Endereço | **0x23** (ADDR em GND) → 0x46 (W) / 0x47 (R) |

| Comando | Código | Uso |
|---|---|---|
| Power On | `0x01` | Inicialização |
| Reset | `0x07` | Zera o registrador de dados |
| Continuously H-Resolution Mode | `0x10` | Medição contínua, 1 lx, ~120 ms (máx. 180 ms) |

```
Escrita de comando:  S | 0x46 | A | CMD | A | P
Leitura da medida:   S | 0x47 | A | MSB | A (mestre) | LSB | N (mestre) | P
Conversão:           lux = ((MSB << 8) | LSB) / 1,2      (no firmware: bruto × 5 / 6)
```

A leitura de 2 bytes segue a sequência do RM0008 §26.3.3 (POS = 1 e NACK programado antes de
limpar ADDR), que evita o problema de byte extra descrito na errata ES096.

---

## 🧠 Firmware

### Camadas

```
┌──────────────────────────────────────────────────────────┐
│ Aplicação     src/main.c · src/app.c                     │  integração, estados, LED de status
├──────────────────────────────────────────────────────────┤
│ Lógica pura   src/controle.c · src/debounce.c            │  testada no PC (make test)
├──────────────────────────────────────────────────────────┤
│ Dispositivo   drivers/bh1750.c                           │  comandos e conversão para lux
├──────────────────────────────────────────────────────────┤
│ Periféricos   drivers/clock · systick · gpio · i2c · tim │  só acesso a registradores
├──────────────────────────────────────────────────────────┤
│ Registradores include/stm32f103.h (escrito à mão)        │  RCC, FLASH, GPIO, AFIO, I2C, TIM, NVIC
└──────────────────────────────────────────────────────────┘
```

### Periféricos e registradores

| Periférico | Registradores | Uso |
|---|---|---|
| RCC / FLASH | `CR`, `CFGR`, `APB1ENR`, `APB2ENR`, `APB1RSTR`, `ACR` | 72 MHz (HSE 8 MHz × 9), 2 wait states, clocks e reset do I2C |
| GPIOA / GPIOB | `CRL`, `IDR`, `ODR`, `BSRR`, `BRR` | Botões, LEDs, pinos do I2C e recuperação do barramento |
| I2C1 | `CR1`, `CR2`, `CCR`, `TRISE`, `DR`, `SR1`, `SR2` | Comunicação com o BH1750 |
| TIM2 | `PSC=71`, `ARR=999`, `CCMR2`, `CCER`, `CCR3` | PWM de 1 kHz no PA2 |
| TIM3 | `PSC=7199`, `ARR=1999`, `DIER`, `SR` | Interrupção a cada 200 ms |
| SysTick | `LOAD=71999`, `CTRL` | Base de tempo de 1 ms |
| NVIC | `ISER`, `IP` | Habilita `TIM3_IRQn` (29) |

### Decisões

- **ISRs mínimas:** o SysTick só conta milissegundos e o TIM3 só levanta uma flag. A transação I2C (~0,4 ms) roda no laço principal.
- **Timeouts em tudo:** nenhuma espera por flag do I2C pode travar o sistema (5 ms no máximo).
- **Primeira leitura descartada:** depois de (re)iniciar o sensor, o primeiro valor ainda é o registrador zerado.
- **WFI no laço:** o núcleo dorme entre interrupções.
- **Uso de memória:** ≈ 2,8 KB de Flash e 76 B de RAM estática (+ 1 KB de pilha reservada).

---

## 📂 Estrutura do repositório

```
stm32-controle-iluminacao/
├── firmware/
│   ├── Makefile                 # make | size | flash | debug-server | gdb | test | clean
│   ├── openocd.cfg              # ST-Link V2 + STM32F1 via SWD
│   ├── stm32f103c8.ld           # linker script (64 KB Flash, 20 KB RAM)
│   ├── startup/startup_stm32f103.c   # vetores e Reset_Handler (em C)
│   ├── include/                 # stm32f103.h (registradores) e config.h (pinos/parâmetros)
│   ├── drivers/                 # clock, systick, gpio, i2c, tim, bh1750
│   ├── src/                     # main, app, controle, debounce
│   ├── test/testes.c            # testes unitários da lógica (rodam no PC)
│   └── gdb/sessao.gdb           # roteiro de depuração
├── hardware/
│   ├── cad/                     # projeto KiCad 10 (.kicad_pro/.sch/.pcb), bibliotecas locais, netlist e README do projeto
│   ├── pdf/                     # esquemático, layout e relatório de layout em PDF
│   ├── gerber/                  # Gerber + furação (+ mapas) e o .zip para a fábrica
│   ├── 3d/                      # renderizações da placa
│   └── bom.csv                  # lista de materiais com links
├── docs/
│   ├── proposta/                # proposta + diagrama de blocos
│   ├── plano-de-testes.md       # testes T0–T14 com critérios de sucesso
│   ├── depuracao-gdb.md         # roteiro da sessão de GDB e valores esperados
│   ├── capturas/                # evidências das medições (analisador lógico, multímetro)
│   └── relatorio/relatorio.md   # relatório final
├── validacao/scripts/analisa_captura.py   # mede I2C/PWM/bordas a partir do CSV do analisador
├── .github/workflows/build.yml  # CI: compila e roda os testes a cada push
├── LICENSE
└── README.md
```

---

## 🛠️ Como compilar, gravar e depurar

### Pré-requisitos

| Ferramenta | Instalação (Ubuntu/Debian) |
|---|---|
| arm-none-eabi-gcc | `sudo apt install gcc-arm-none-eabi` |
| make | `sudo apt install make` |
| OpenOCD | `sudo apt install openocd` |
| GDB | `sudo apt install gdb-multiarch` |

**Linux é o ambiente de referência**, mas o `Makefile` também funciona no Windows, sem WSL.
No Windows (PowerShell, sem administrador):

```powershell
winget install --id ezwinports.make --scope user
winget install --id BrechtSanders.WinLibs.POSIX.UCRT --scope user   # gcc nativo, só para "make test"
# Toolchain ARM: baixe o zip "win32-x64" de https://github.com/xpack-dev-tools/arm-none-eabi-gcc-xpack/releases
# e o OpenOCD de https://github.com/xpack-dev-tools/openocd-xpack/releases; descompacte e ponha as pastas bin no PATH.
```

No Windows o GDB padrão é `arm-none-eabi-gdb` (vem no pacote xPack); em outros sistemas, `gdb-multiarch`.
Para trocar: `make gdb GDB=meu-gdb`. O resultado de `make size` varia um pouco com a versão do GCC
(2816 B no GCC do Ubuntu, 2780 B no xPack GCC 15.2.1).

### Ligação do ST-Link V2 ao conector SWD do Blue Pill

| ST-Link | Blue Pill |
|---|---|
| SWDIO | DIO |
| SWCLK | CLK (DCLK) |
| GND | GND |
| 3.3V | 3.3 |

> Com o ST-Link alimentando a placa pelo 3,3 V, **não** ligue o USB do Blue Pill ao mesmo tempo.

### Compilar

```bash
git clone https://github.com/jeanlineker/stm32-controle-iluminacao.git
cd stm32-controle-iluminacao/firmware
make            # build/firmware.elf, .bin, .hex e .map + uso de memória
make test       # testes da lógica no PC (gcc nativo)
make clean
```

Sem o GCC da ARM instalado, também compila com LLVM: `make TOOLCHAIN=llvm` (clang + ld.lld).

### Gravar

```bash
make flash      # openocd -f openocd.cfg -c "program build/firmware.elf verify reset exit"
```

> 💡 Blue Pills com chip clone (CKS32/CS32) devolvem outro IDCODE ("UNEXPECTED idcode").
> Descomente `set CPUTAPID 0x2ba01477` em [`firmware/openocd.cfg`](firmware/openocd.cfg).

### Depurar

```bash
make debug-server   # terminal 1
make gdb            # terminal 2: conecta, grava, reseta e cria os breakpoints
```

Dentro do GDB: `continue`, `estado`, `regs_gpio`, `regs_i2c`, `regs_tim`. O roteiro completo
e os valores esperados de cada registrador estão em [`docs/depuracao-gdb.md`](docs/depuracao-gdb.md).

### Verificar o hardware (ERC/DRC)

Com o KiCad 10 instalado, na pasta `hardware/cad`:

```bash
kicad-cli sch erc --exit-code-violations -o ../../docs/capturas/erc.txt Iluminacao_Automatica.kicad_sch
kicad-cli pcb drc --schematic-parity --refill-zones --exit-code-violations -o ../../docs/capturas/drc.txt Iluminacao_Automatica.kicad_pcb
```

---

## ✅ Validação

O plano completo, com método, instrumento e critério de cada teste, está em
[`docs/plano-de-testes.md`](docs/plano-de-testes.md). Os resultados vão para o
[relatório](docs/relatorio/relatorio.md) e as evidências para [`docs/capturas/`](docs/capturas/).

| ID | Teste | Critério |
|---|---|---|
| T0 | Testes unitários (`make test`) | 0 falhas (**atual: 60/60 ✅**) |
| T1 | Tensão de 3V3 com carga | 3,3 V ± 5 % |
| T2 | Gravação via SWD | `Verified OK` |
| T3 | Saídas pelo BSRR (GDB) | LEDs obedecem |
| T4 | 20 pressionamentos | exatamente 20 eventos |
| T5–T7 | I2C no analisador lógico | 100 kHz ± 10 %; 0x23 + ACK; 200 ms ± 1 % |
| T8 | Lux × luxímetro | erro < 20 % |
| T9–T10 | Controle e ajuste do limite | histerese de 20 lx; passo de 50 lx; 50–1000 lx |
| T11 | Sensor desconectado | status 5 Hz, luz 100 %, retomada automática |
| T12 | PWM | 1 kHz; duty = brilho |
| T13 | Sessão de GDB | registradores conforme a tabela |
| T14 | ERC/DRC no KiCad | 0 erros (**atual: 0 erros ✅**, ver `docs/capturas/`) |

**Quem executa cada teste:** Jean faz T0, T2 e T5–T13 (firmware e comunicação); Kelvin faz T1, T3, T4 e T14
(hardware). Já executados na bancada (ver [`docs/capturas/bancada_2026-12-18.txt`](docs/capturas/bancada_2026-12-18.txt)): T0, T2, T4, T10, T13 e T14. T9, T11 e T12 estão parciais, T3 aguarda o LED verde, e T1 e T5–T8 dependem de multímetro, analisador lógico e luxímetro; os
demais podem ser feitos já na protoboard. Detalhes e status de cada um em
[`docs/plano-de-testes.md`](docs/plano-de-testes.md).

Para tirar os números das capturas (script do Kelvin, ⬜ ainda não enviado):
`python3 validacao/scripts/analisa_captura.py i2c captura.csv`.

---

## 📋 Atendimento aos requisitos

| Requisito do enunciado | Onde está | Situação |
|---|---|---|
| 3.1 STM32 justificado, toolchain livre, Makefile, GDB/OpenOCD, Git + README | [proposta](docs/proposta/proposta.md#5-microcontrolador-escolhido), `firmware/` | ✅ |
| 3.2 Esquemático em blocos, alimentação, consumo e queda de tensão, proteções, ERC | `hardware/cad`, `hardware/pdf`, [ERC](docs/capturas/erc.txt) | ✅ esquemático e ERC · ⬜ cálculo de consumo/queda de tensão e proteção das entradas |
| 3.3 Layout 2 camadas, plano de terra, DRC, regras da fabricante, CAD/PDF/Gerber/BOM/3D | `hardware/` | ✅ |
| 3.4 ≥ 2 saídas e ≥ 2 entradas, mapa de pinos, registradores, debounce justificado | `drivers/gpio.c`, `src/debounce.c`, [mapa](#-mapa-de-pinos) | ✅ |
| 3.5 Barramento com dispositivo real, protocolo, pull-ups, captura | `drivers/i2c.c`, [protocolo](#-barramento-i2c-e-protocolo-do-bh1750) | ✅ · ⬜ capturas |
| 3.6 Integração GPIO + barramento, modularidade, sessão de GDB | `src/app.c`, `gdb/sessao.gdb`, [roteiro](docs/depuracao-gdb.md) | ✅ · ⬜ demonstrar |
| 3.7 Plano de testes, relatório, contribuição de cada um | [plano](docs/plano-de-testes.md), [relatório](docs/relatorio/relatorio.md) | ✅ plano e estrutura · ⬜ medições e contribuição final |
| Opcional (2 alunos ⇒ ≥ 1): **timer** na leitura (TIM3) e na atuação (TIM2 PWM) | `drivers/tim.c` | ✅ |

⬜ = ainda falta resultado ou depende dos arquivos do Kelvin.

---

## 👥 Equipe

| Integrante | GitHub | Responsável principal | Revisão |
|---|---|---|---|
| Jean | [@jeanlineker](https://github.com/jeanlineker) | **Firmware** (drivers, aplicação, build, depuração) e **README** | Hardware |
| Kelvin | [@KelvinROS](https://github.com/KelvinROS) | **Hardware** (esquemático, layout, Gerber, BOM, cálculos, proteção das entradas) | Firmware |

**Validação e documentação** ficam divididas entre os dois. Kelvin cuida dos testes de hardware
(T1, T3, T4, T14) e do script de análise das capturas. Jean cuida do plano de testes (que já está escrito,
para o Kelvin revisar), dos testes de comunicação e firmware (T0, T2, T5–T13), da sessão de GDB e da
redação do relatório. As conclusões são feitas em conjunto.

---

## 🌿 Fluxo de trabalho no Git

- `main`: versão estável. Cada integrante faz commits com a **própria conta** (o histórico é usado na avaliação).
- Branches por tarefa: `fw/driver-i2c`, `hw/layout`, `docs/relatorio`...; Pull Request revisado pelo outro integrante.
- Mensagens no formato `tipo(escopo): descrição`. Exemplos:
  - `feat(i2c): adiciona leitura de 2 bytes com POS/NACK`
  - `fix(gpio): corrige nibble de PA2 no CRL`
  - `hw(pcb): reposiciona C1 junto ao J1`
  - `docs(relatorio): adiciona captura do T7`

---

## 📚 Referências

- STMicroelectronics: *RM0008 Reference Manual* (STM32F101/102/103/105/107)
- STMicroelectronics: *DS5319 Datasheet STM32F103x8/xB*
- STMicroelectronics: *PM0056 Cortex-M3 Programming Manual*
- STMicroelectronics: *ES096 Errata sheet* (limitações do I2C)
- ROHM: *BH1750FVI Datasheet*
- NXP: *UM10204 I2C-bus specification and user manual*
- Omron: *B3F Tactile Switch Datasheet*
- JLCPCB: *PCB Manufacturing Capabilities*

---

<div align="center">
Projeto acadêmico · Disciplina de Sistemas Embarcados · 2026
</div>
