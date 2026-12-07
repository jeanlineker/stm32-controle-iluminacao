<div align="center">

# 💡 Controle Automático de Iluminação com STM32

**Sistema embarcado de monitoramento de luminosidade e acionamento automático de iluminação**
**STM32F103C8T6 · BH1750 · I2C · Bare-metal (sem HAL)**

![MCU](https://img.shields.io/badge/MCU-STM32F103C8T6-03234B?logo=stmicroelectronics)
![Linguagem](https://img.shields.io/badge/linguagem-C-A8B9CC?logo=c)
![Toolchain](https://img.shields.io/badge/toolchain-arm--none--eabi--gcc-blue)
![Debug](https://img.shields.io/badge/debug-OpenOCD%20%2B%20GDB-orange)
![Status](https://img.shields.io/badge/status-em%20desenvolvimento-yellow)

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
10. [Plano de testes e validação](#-plano-de-testes-e-validação)
11. [Cronograma e status](#-cronograma-e-status)
12. [Equipe](#-equipe)
13. [Fluxo de trabalho no Git](#-fluxo-de-trabalho-no-git)
14. [Referências](#-referências)

---

## 🔎 Visão geral

Este projeto implementa um sistema embarcado completo, do esquemático ao firmware, que
**mede a luminosidade de um ambiente** com o sensor digital **BH1750** e **aciona
automaticamente a iluminação** quando o valor medido fica abaixo de um limite
configurável pelo usuário por meio de dois botões.

O projeto foi desenvolvido como trabalho final da disciplina de Sistemas Embarcados e
cobre todas as etapas: definição do problema, projeto elétrico, layout da PCB,
desenvolvimento do firmware e validação com instrumentos.

**Premissas de projeto:**
- Nenhuma "caixa preta": GPIO, I2C e timer são configurados **por acesso direto aos registradores**, sem HAL/CubeMX.
- Toolchain 100% livre: `arm-none-eabi-gcc`, `make`, `OpenOCD` e `GDB`.
- Firmware modular, com drivers separados da lógica da aplicação.

---

## ✨ Funcionalidades

| Recurso | Descrição |
|---|---|
| 📈 Leitura de luminosidade | Leitura periódica do BH1750 via I2C, resultado em lux |
| 🔆 Controle automático | Liga a iluminação quando `lux < limite` e desliga quando `lux > limite + histerese` |
| 🔘 Ajuste do limite | Botão **+** aumenta e botão **−** diminui o limite, em passos fixos |
| 🧹 Debounce | Filtragem por software das entradas digitais |
| 🚦 LED de status | Pisca em 1 Hz em operação normal e em 5 Hz em caso de falha de comunicação com o sensor |
| ⏱️ Timer (opcional) | O TIM2 gera interrupções periódicas que disparam as leituras do sensor |

### Parâmetros da aplicação (valores iniciais)

| Parâmetro | Valor | Observação |
|---|---|---|
| Limite inicial | 300 lx | Iluminação típica de ambiente interno |
| Passo de ajuste | 50 lx | Por pressionamento de botão |
| Faixa do limite | 50 a 1000 lx | Saturado nos extremos |
| Histerese | 20 lx | Evita oscilação do LED perto do limite |
| Período de leitura | 200 ms | Maior que o tempo de conversão do BH1750 (máx. 180 ms) |

---

## 🧩 Arquitetura do sistema

### Diagrama de blocos

```mermaid
flowchart LR
    PWR["Alimentação<br/>5 V USB → 3,3 V (LDO)"] --> MCU
    BTN1["Botão +"] -->|PB12| MCU
    BTN2["Botão −"] -->|PB13| MCU
    MCU["STM32F103C8T6"] -->|PA8| LED1["LED iluminação"]
    MCU -->|PB14| LED2["LED status"]
    MCU <-->|"I2C1 (PB6/PB7)"| SENS["Sensor BH1750"]
    SWD["Conector SWD<br/>(ST-Link)"] <--> MCU
```

### Fluxo da aplicação

```mermaid
flowchart TD
    A[Reset] --> B["Inicializa clock (72 MHz), GPIO, I2C1, TIM2, SysTick"]
    B --> C[Configura BH1750: Power On + modo H-Res contínuo]
    C --> D{Evento?}
    D -->|"Flag do TIM2 (200 ms)"| E[Lê 2 bytes do BH1750]
    E --> F{Leitura OK?}
    F -->|Não| G[Status = ERRO, LED status em 5 Hz]
    F -->|Sim| H["lux = bruto / 1,2"]
    H --> I{lux < limite?}
    I -->|Sim| J[Liga LED iluminação]
    I -->|"lux > limite + histerese"| K[Desliga LED iluminação]
    D -->|"Botão + / − (com debounce)"| L[Ajusta limite dentro da faixa]
    G --> D
    J --> D
    K --> D
    L --> D
```

---

## 🔌 Hardware

### Componentes principais

| Ref. | Componente | Função |
|---|---|---|
| U1 | STM32F103C8T6 (LQFP48) ou módulo Blue Pill | Microcontrolador Cortex-M3, 72 MHz, 64 KB Flash, 20 KB RAM |
| U2 | BH1750FVI (módulo GY-302) | Sensor de luminosidade digital I2C, 1 a 65535 lx |
| U3 | Regulador LDO 3,3 V (ex.: AMS1117-3.3) | Regulação da alimentação |
| SW1, SW2 | Chave táctil 6×6 mm | Ajuste do limite |
| D1, D2 | LED 3 mm/0805 | Iluminação e status |
| J1 | Conector SWD 2×5 ou 1×4 | Gravação e depuração |
| — | ST-Link V2 | Programador/depurador |

A lista completa, com referências e links, está em [`hardware/bom.csv`](hardware/bom.csv).

### Dimensionamento

**Pull-ups do I2C** (modo standard, 100 kHz, VDD = 3,3 V):

- Rp mín. = (VDD − V_OL) / I_OL = (3,3 − 0,4) / 3 mA ≈ **0,97 kΩ**
- Rp máx. = t_r / (0,8473 · C_b) = 1000 ns / (0,8473 · 100 pF) ≈ **11,8 kΩ**
- **Valor escolhido: 4,7 kΩ.**

> ⚠️ O módulo GY-302 já possui pull-ups na placa. Se o módulo for usado, os pull-ups da
> placa principal não devem ser montados, para não ficarem em paralelo.

**Resistores dos LEDs:** R = (3,3 V − V_F) / I_F. Para um LED vermelho (V_F ≈ 2,0 V) a
5 mA, R ≈ 260 Ω, então o valor comercial escolhido é **270 Ω**.

**Consumo estimado:**

| Item | Corrente típica |
|---|---|
| STM32F103 a 72 MHz | ~36 mA |
| BH1750 em medição | ~0,2 mA |
| 2 LEDs | ~10 mA |
| **Total** | **~46 mA** |

Com o AMS1117 entregando 3,3 V a partir de 5 V, a dissipação fica em
(5 − 3,3) × 0,046 ≈ **78 mW**, bem abaixo do limite do encapsulamento.

### Projeto da PCB

- 2 camadas, com plano de terra contínuo na camada inferior.
- Capacitores de desacoplamento de 100 nF junto a cada par VDD/VSS e filtro LC/RC no VDDA.
- Trilhas do I2C curtas e paralelas, longe de sinais rápidos.
- Arquivos: [`hardware/`](hardware/), com o projeto CAD, os PDFs do esquemático e do layout, o Gerber e a visualização 3D.

---

## 📍 Mapa de pinos

| Pino | Função | Modo | Nível lógico | Conector |
|---|---|---|---|---|
| PB6 | I2C1_SCL | Alternate function, open-drain | 3,3 V, pull-up 4,7 kΩ | J2 (sensor) |
| PB7 | I2C1_SDA | Alternate function, open-drain | 3,3 V, pull-up 4,7 kΩ | J2 (sensor) |
| PB12 | Botão + | Entrada com pull-up | Ativo em nível baixo | SW1 |
| PB13 | Botão − | Entrada com pull-up | Ativo em nível baixo | SW2 |
| PA8 | LED iluminação | Saída push-pull, 2 MHz | Ativo em nível alto | D1 |
| PB14 | LED status | Saída push-pull, 2 MHz | Ativo em nível alto | D2 |
| PA13 | SWDIO | Depuração | 3,3 V | J1 |
| PA14 | SWCLK | Depuração | 3,3 V | J1 |
| NRST | Reset | Entrada | Ativo em nível baixo | J1 / botão de reset |
| BOOT0 | Seleção de boot | Pull-down 10 kΩ | 0 = boot pela Flash | — |

---

## 📡 Barramento I2C e protocolo do BH1750

### Configuração do barramento

| Parâmetro | Valor |
|---|---|
| Periférico | I2C1 |
| Modo | Standard mode, **100 kHz** |
| Clock do periférico (PCLK1) | 36 MHz |
| `I2C_CR2.FREQ` | 36 |
| `I2C_CCR` | 36 MHz / (2 × 100 kHz) = **180** |
| `I2C_TRISE` | 36 + 1 = **37** |
| Endereço do BH1750 | **0x23** (ADDR em nível baixo), ou 0x5C com ADDR em nível alto |

### Comandos utilizados

| Comando | Código | Descrição |
|---|---|---|
| Power On | `0x01` | Liga o sensor e o deixa aguardando comando de medição |
| Reset | `0x07` | Zera o registrador de dados |
| Continuously H-Resolution Mode | `0x10` | Medição contínua, resolução de 1 lx, ~120 ms por medição |

### Formato dos quadros

**Escrita de comando:**
```
S | 0x23 + W (0x46) | ACK | CMD | ACK | P
```

**Leitura da medição:**
```
S | 0x23 + R (0x47) | ACK | MSB | ACK (master) | LSB | NACK (master) | P
```

**Conversão:** `lux = ((MSB << 8) | LSB) / 1,2`

As capturas do analisador lógico ficam em [`validacao/`](validacao/).

---

## 🧠 Firmware

### Arquitetura em camadas

```
┌─────────────────────────────────────────┐
│  Aplicação  (src/app.c, src/main.c)     │  Lógica de limite, histerese, estados
├─────────────────────────────────────────┤
│  Driver de dispositivo (drivers/bh1750) │  Comandos e conversão para lux
├─────────────────────────────────────────┤
│  Drivers de periférico                  │  gpio · i2c · tim · systick · clock
├─────────────────────────────────────────┤
│  Registradores (CMSIS / stm32f103xb.h)  │  Acesso direto: RCC, GPIOx, I2C1, TIM2
└─────────────────────────────────────────┘
```

### Periféricos e registradores usados

| Periférico | Registradores principais | Uso |
|---|---|---|
| RCC | `CR`, `CFGR`, `APB1ENR`, `APB2ENR` | Clock de 72 MHz (HSE 8 MHz × PLL 9) e habilitação dos periféricos |
| GPIOA/GPIOB | `CRL`, `CRH`, `IDR`, `ODR`, `BSRR` | Botões, LEDs e pinos do I2C |
| I2C1 | `CR1`, `CR2`, `CCR`, `TRISE`, `DR`, `SR1`, `SR2` | Comunicação com o BH1750 |
| TIM2 | `PSC`, `ARR`, `DIER`, `SR`, `CR1` | Interrupção a cada 200 ms |
| NVIC | `ISER` | Habilita a interrupção `TIM2_IRQn` |
| SysTick | `LOAD`, `VAL`, `CTRL` | Base de tempo de 1 ms (debounce e piscar do LED de status) |

### Temporização

- **TIM2:** clock de 72 MHz, `PSC = 7199`, o que resulta em 10 kHz; com `ARR = 1999`, o período é **200 ms**.
- **Debounce:** os botões são amostrados a cada 1 ms (SysTick). Uma mudança só é aceita depois de **20 ms estáveis**, um valor acima do tempo típico de trepidação de chaves tácteis (5 a 10 ms).
- **Rotina de interrupção mínima:** a ISR do TIM2 apenas sinaliza uma flag. A leitura I2C acontece no laço principal.

### Tratamento de erros

- Todas as esperas por flags do I2C (`SB`, `ADDR`, `TXE`, `RXNE`, `BTF`) têm timeout.
- Em caso de NACK ou timeout, o driver gera STOP, devolve um código de erro e a aplicação entra no estado `ERRO`, com o LED de status em 5 Hz.
- A cada novo ciclo, a aplicação tenta reinicializar o sensor.

---

## 📂 Estrutura do repositório

```
stm32-controle-iluminacao/
├── firmware/
│   ├── Makefile
│   ├── openocd.cfg
│   ├── stm32f103c8.ld           # linker script
│   ├── startup_stm32f103.s      # vetor de interrupções e Reset_Handler
│   ├── include/                 # cabeçalhos CMSIS e de registradores
│   ├── drivers/
│   │   ├── clock.c/.h
│   │   ├── gpio.c/.h
│   │   ├── i2c.c/.h
│   │   ├── tim.c/.h
│   │   ├── systick.c/.h
│   │   └── bh1750.c/.h
│   └── src/
│       ├── main.c
│       └── app.c/.h
├── hardware/
│   ├── cad/                     # projeto (KiCad)
│   ├── pdf/                     # esquemático e layout em PDF
│   ├── gerber/
│   ├── 3d/                      # renderizações
│   └── bom.csv
├── docs/
│   ├── proposta.pdf
│   ├── diagrama-blocos.png
│   └── plano-de-testes.md
├── validacao/
│   ├── capturas/                # analisador lógico / osciloscópio
│   └── fotos/
├── relatorio/
└── README.md
```

---

## 🛠️ Como compilar, gravar e depurar

### Pré-requisitos

| Ferramenta | Versão testada | Instalação (Ubuntu/Debian) |
|---|---|---|
| arm-none-eabi-gcc | 13.x | `sudo apt install gcc-arm-none-eabi` |
| make | 4.x | `sudo apt install make` |
| OpenOCD | 0.12 | `sudo apt install openocd` |
| GDB | 12+ | `sudo apt install gdb-multiarch` |

No Windows, recomenda-se o WSL2 ou o [xPack](https://xpack-dev-tools.github.io/) para o toolchain e o OpenOCD.

### Ligação do ST-Link

| ST-Link | Placa |
|---|---|
| SWDIO | PA13 / SWDIO |
| SWCLK | PA14 / SWCLK |
| GND | GND |
| 3.3V | 3V3 |

### Compilar

```bash
git clone https://github.com/jeanlineker/stm32-controle-iluminacao.git
cd stm32-controle-iluminacao/firmware
make            # gera build/firmware.elf, .bin e .hex
make size       # mostra o uso de Flash e RAM
make clean      # remove os arquivos de build
```

### Gravar

```bash
make flash
```

Esse alvo equivale a:

```bash
openocd -f interface/stlink.cfg -f target/stm32f1x.cfg \
        -c "program build/firmware.elf verify reset exit"
```

> 💡 Placas Blue Pill com chip clone (CKS32/GD32) podem retornar um IDCODE diferente.
> Nesse caso, use `-c "set CPUTAPID 0x2ba01477"` antes de carregar `stm32f1x.cfg`.

### Depurar

Terminal 1:

```bash
make debug-server        # openocd -f interface/stlink.cfg -f target/stm32f1x.cfg
```

Terminal 2:

```bash
gdb-multiarch build/firmware.elf
(gdb) target extended-remote :3333
(gdb) monitor reset halt
(gdb) load
(gdb) break app_update
(gdb) continue
(gdb) print lux_atual                     # variável da aplicação
(gdb) print limite_lux
(gdb) print/x *(uint32_t*)0x40005414      # I2C1->SR1
(gdb) print/x *(uint32_t*)0x40010C0C      # GPIOB->ODR
(gdb) print/x *(uint32_t*)0x40000010      # TIM2->SR
```

---

## ✅ Plano de testes e validação

| ID | Teste | Método | Critério de sucesso |
|---|---|---|---|
| T1 | Alimentação | Multímetro na saída do regulador | 3,3 V ± 5% |
| T2 | Gravação e depuração | OpenOCD + GDB | Gravação verificada e breakpoint atingido |
| T3 | Saídas digitais | Escrita em `BSRR` via GDB | LEDs acendem e apagam conforme o comando |
| T4 | Entradas e debounce | Analisador lógico no botão + contador no firmware | 1 pressionamento resulta em exatamente 1 incremento (em 20 tentativas) |
| T5 | Frequência do I2C | Analisador lógico em SCL | 100 kHz ± 10% |
| T6 | Quadro I2C | Decodificador I2C do analisador | Endereço 0x23, ACK do escravo, comando 0x10 e 2 bytes lidos |
| T7 | Período de leitura | Analisador lógico (intervalo entre quadros) | 200 ms ± 1% |
| T8 | Leitura de lux | Comparação com luxímetro (ou app de celular) | Erro < 20% |
| T9 | Controle automático | Cobrir e descobrir o sensor | LED liga abaixo do limite e desliga acima de limite + histerese |
| T10 | Ajuste do limite | Botões + leitura da variável via GDB | Passo de 50 lx, saturação em 50 e 1000 lx |
| T11 | Falha do sensor | Desconectar o BH1750 em operação | LED de status em 5 Hz, sem travamento; volta ao normal ao reconectar |

Os resultados obtidos e a comparação com o esperado estão no [relatório](relatorio/).

---

## 📅 Cronograma e status

| Etapa | Responsável | Status |
|---|---|---|
| Proposta aprovada pelo professor | Jean e Kelvin | ⬜ |
| Toolchain, Makefile e primeira gravação | Kelvin | ⬜ |
| Esquemático (ERC sem erros) | Jean | ⬜ |
| Driver GPIO + debounce | Kelvin | ⬜ |
| Driver I2C + BH1750 | Kelvin | ⬜ |
| Layout da PCB (DRC sem erros), Gerber, BOM | Jean | ⬜ |
| TIM2 + aplicação integrada | Kelvin | ⬜ |
| Plano de testes | Jean | ⬜ |
| Validação com analisador lógico | Jean | ⬜ |
| Sessão de depuração com GDB | Kelvin | ⬜ |
| Relatório final | Jean | ⬜ |

Legenda: ⬜ pendente · 🟨 em andamento · ✅ concluído

O acompanhamento detalhado está nas [Issues](../../issues) e nas [Milestones](../../milestones).

---

## 👥 Equipe

| Integrante | GitHub | Responsável principal | Revisão |
|---|---|---|---|
| Jean | [@jeanlineker](https://github.com/jeanlineker) | Hardware (esquemático, layout, BOM) e Validação/Documentação | Firmware |
| Kelvin | [@usuario-do-kelvin](https://github.com/usuario-do-kelvin) | Firmware (drivers, aplicação, build, depuração) | Hardware e relatório |

---

## 🌿 Fluxo de trabalho no Git

- `main`: versão estável, protegida; recebe alterações apenas via Pull Request.
- Branches por tarefa: `hw/esquematico`, `fw/driver-i2c`, `docs/plano-testes`, e assim por diante.
- Todo Pull Request é **revisado pelo outro integrante** antes do merge.
- Mensagens de commit no formato `tipo(escopo): descrição`. Exemplos:
  - `feat(i2c): adiciona leitura com timeout`
  - `fix(gpio): corrige configuração do CRH para PB12`
  - `docs(readme): atualiza mapa de pinos`
  - `hw(pcb): reposiciona capacitores de desacoplamento`

---

## 📚 Referências

- STMicroelectronics — *RM0008: STM32F101xx/102xx/103xx/105xx/107xx Reference Manual*
- STMicroelectronics — *STM32F103x8/xB Datasheet (DS5319)*
- STMicroelectronics — *PM0056: STM32F10xxx Cortex-M3 Programming Manual*
- STMicroelectronics — *Errata sheet ES096 (limitações do periférico I2C)*
- ROHM Semiconductor — *BH1750FVI Datasheet*
- NXP — *UM10204: I2C-bus specification and user manual*

---

<div align="center">
Projeto acadêmico — Disciplina de Sistemas Embarcados · 2026
</div>
