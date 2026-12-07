# Controle Automático de Iluminação com STM32

Sistema embarcado que mede a luminosidade de um ambiente com o sensor **BH1750** (I2C) e aciona automaticamente um LED de iluminação quando a luz medida fica abaixo de um limite configurável por dois botões. Projeto final da disciplina de Sistemas Embarcados.

## Equipe

**Integrantes:** Jean e Kelvin  
**Prazo de entrega:** 15/12/2026

| Frente | Responsável principal | Revisão |
|---|---|---|
| Hardware (esquemático e layout da PCB) | _a definir_ | _a definir_ |
| Firmware (drivers e aplicação) | _a definir_ | _a definir_ |
| Validação e documentação (testes, medições e relatório) | _a definir_ | _a definir_ |

## Funcionamento

- **Entrada 1:** botão que aumenta o limite de luminosidade.
- **Entrada 2:** botão que diminui o limite de luminosidade.
- **Saída 1:** LED de iluminação, ligado quando a luminosidade medida < limite.
- **Saída 2:** LED de status do sistema.
- **Timer interno:** dispara as leituras periódicas do sensor (item opcional).
- **Barramento:** I2C com o BH1750 (endereço 0x23 ou 0x5C, conforme o pino ADDR).

## Mapa de pinos (preliminar, a confirmar no esquemático)

| Pino | Função | Nível lógico | Conector |
|---|---|---|---|
| _a definir_ | Botão aumentar limite | _a definir_ | _a definir_ |
| _a definir_ | Botão diminuir limite | _a definir_ | _a definir_ |
| _a definir_ | LED de iluminação | _a definir_ | _a definir_ |
| _a definir_ | LED de status | _a definir_ | _a definir_ |
| _a definir_ | I2C SCL | — | _a definir_ |
| _a definir_ | I2C SDA | — | _a definir_ |

## Estrutura do repositório

```
hardware/   projeto CAD, PDFs do esquemático e layout, Gerbers, 3D, BOM
firmware/   código-fonte (src, drivers, include) e Makefile
docs/       proposta, plano de testes, capturas de medição e relatório
```

## Requisitos de software

- `arm-none-eabi-gcc` (toolchain ARM livre)
- `make`
- `openocd` e `arm-none-eabi-gdb`
- Gravador/depurador SWD (ex.: ST-Link)

## Build e gravação

```bash
cd firmware
make                # gera build/firmware.elf e .bin
make flash          # grava via OpenOCD + SWD
```

## Depuração com GDB

```bash
openocd -f interface/stlink.cfg -f target/stm32f1x.cfg    # terminal 1
arm-none-eabi-gdb build/firmware.elf                      # terminal 2
(gdb) target extended-remote :3333
(gdb) monitor reset halt
(gdb) break main
(gdb) continue
```

> Os alvos `make` e `make flash` serão adicionados junto com o Makefile do firmware.

## Restrições do projeto

- GPIO e I2C configurados por acesso direto a registradores (sem HAL/CubeMX).
- Drivers separados da lógica da aplicação.

## Status

- [ ] Proposta aprovada
- [ ] Esquemático (ERC sem erros)
- [ ] Layout (DRC sem erros)
- [ ] Drivers GPIO, I2C e timer
- [ ] Integração e depuração com GDB
- [ ] Validação com analisador lógico
- [ ] Relatório final

## Licença

Projeto acadêmico.
