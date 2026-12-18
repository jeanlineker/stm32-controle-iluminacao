# Roteiro da sessão de depuração com GDB (requisito 3.6)

> Responsável: **Jean**. Usado no teste T13 e na defesa oral.

## Preparação

```bash
cd firmware
make                 # gera build/firmware.elf com símbolos (-g3)
make debug-server    # terminal 1: OpenOCD escutando na porta 3333
make gdb             # terminal 2: GDB + gdb/sessao.gdb
```

O script [`firmware/gdb/sessao.gdb`](../firmware/gdb/sessao.gdb) conecta ao OpenOCD, grava o
firmware, reseta o chip e cria dois breakpoints:
`app_processa_leitura` (a cada 200 ms) e `controle_ajusta_limite` (a cada botão aceito).
Ele também define os comandos `estado`, `regs_gpio`, `regs_i2c` e `regs_tim`.

## Roteiro (cerca de 5 minutos)

| Passo | Comando | O que mostrar / explicar |
|---|---|---|
| 1 | `continue` | Para em `app_processa_leitura`: o TIM3 sinalizou 200 ms. |
| 2 | `bt` | Pilha: `main → app_executa → app_processa_leitura`. A ISR só levanta a flag. |
| 3 | `regs_i2c` | `CR2 = 36` (PCLK1 em MHz), `CCR = 180`, `TRISE = 37`: o dimensionamento de 100 kHz. |
| 4 | `next` até passar de `bh1750_le_bruto` e `print bruto` | Valor cru lido do BH1750. `print bruto * 5 / 6` dá o lux. |
| 5 | `finish` e depois `estado` | `lux_atual`, `limite_lux`, `brilho_atual`, `estado_app`. |
| 6 | `regs_tim` | TIM2: `PSC = 71`, `ARR = 999` (1 kHz) e `CCR3` = brilho × 10. TIM3: `PSC = 7199`, `ARR = 1999` (200 ms). |
| 7 | `regs_gpio` | `GPIOA->CRL = 0x44442A44` (tabela abaixo). O bit 0 do `IDR` é 1 em repouso (pull-up) e vai a 0 com o botão + apertado. |
| 8 | `set *(unsigned*)0x40010810 = 0x8` | Escrita direta no BSRR: o LED de status acende (bit 3). `= 0x80000` apaga. |
| 9 | Apertar o botão + e `continue` | Para em `controle_ajusta_limite`; `print c->limite_lux` antes e depois do `finish`. |
| 10 | `print i2c_estat` | Contadores de transações, NACKs, timeouts e reinícios do driver. |
| 11 | Retirar o sensor e `continue` | `estado_app = APP_ERRO_SENSOR`, `i2c_estat.nacks` subindo. |

## Valores esperados dos registradores

| Registrador | Endereço | Valor esperado | Por quê |
|---|---|---|---|
| `GPIOA->CRL` | `0x40010800` | `0x4444_2A44` | PA0/PA1 = `0x4` (entrada flutuante), PA2 = `0xA` (AF push-pull, 2 MHz), PA3 = `0x2` (saída push-pull, 2 MHz) |
| `GPIOB->CRL` | `0x40010C00` | `0xEE48_4444` | PB6/PB7 = `0xE` (AF open-drain, 2 MHz); PB4 = `0x8` é o NJTRST do SWJ (valor medido na bancada) |
| `I2C1->CR2` | `0x40005404` | `36` | FREQ = PCLK1 em MHz |
| `I2C1->CCR` | `0x4000541C` | `180` | 36 MHz / (2 × 100 kHz) |
| `I2C1->TRISE` | `0x40005420` | `37` | 1000 ns × 36 MHz + 1 |
| `TIM2->PSC` / `ARR` | `0x40000028` / `0x4000002C` | `71` / `999` | 72 MHz / 72 = 1 MHz; 1 MHz / 1000 = 1 kHz |
| `TIM3->PSC` / `ARR` | `0x40000428` / `0x4000042C` | `7199` / `1999` | 72 MHz / 7200 = 10 kHz; 2000 contagens = 200 ms |
| `SysTick->LOAD` | `0xE000E014` | `71999` | 72 MHz / 1000 − 1 → 1 ms |
| `RCC->CFGR` | `0x40021004` | `0x001D_040A` | PLL ×9 a partir do HSE, APB1 /2, SW = PLL (SWS = PLL) |

> Confira na defesa: `x/1xw 0x40010800` mostra o mesmo valor que `regs_gpio`.
