# Plano de testes (requisito 3.7)

Cada teste tem **método**, **instrumento**, **critério de sucesso** e **responsável**. Os resultados
medidos vão para a tabela da seção 5 do [relatório](relatorio/relatorio.md) e as evidências
(prints, CSVs, fotos) para [`docs/capturas/`](capturas/), com o nome indicado na coluna *Evidência*.

> Regra do grupo: **não se preenche resultado sem medição**. Se um teste falhar, registra-se o que
> aconteceu e o que foi corrigido.

## 1. Como os testes foram divididos

A divisão segue a proposta (Kelvin = hardware, Jean = firmware e comunicação) e, dentro dela, o que
cada teste exige para rodar:

| Grupo | O que precisa | Responsável | Testes |
|---|---|---|---|
| **A. Só PC** | toolchain instalado | Jean | T0 |
| **B. Placa/protoboard + gravador** | Blue Pill, ST-Link, módulo BH1750 | Jean | T2, T5, T6, T7, T8, T9, T10, T11, T12, T13 |
| **C. Hardware da placa** | placa montada ou protoboard equivalente, multímetro, **arquivos do Kelvin** | Kelvin | T1, T3, T4, T14 |

- Os testes do grupo **B** não dependem dos arquivos de CAD do Kelvin. Podem ser feitos já, na
  protoboard, com a mesma pinagem do [mapa de pinos](../README.md#-mapa-de-pinos).
- Os testes do grupo **C** (e a repetição de T5–T12 na placa final) dependem do hardware do Kelvin.
- Todos revisam todos: quem não executou o teste confere a captura e assina o relatório.

## 2. Estado atual

| ID | Depende dos arquivos do Kelvin? | Status |
|---|---|---|
| T0 | Não | ✅ feito (60/60) |
| T2, T4, T10, T13 | Não (protoboard) | ✅ feitos (`capturas/bancada_2026-12-18.txt`) |
| T3, T9 | Não | ✅ feitos (LED verde pisca; histerese provada em 18/12) |
| T11, T12 | Não | parciais: faltam LED a 5 Hz e analisador lógico |
| T1, T5–T8 | Não | ⬜ multímetro, analisador lógico e luxímetro |
| T14 | Sim | ✅ ERC/DRC sem erros (`capturas/erc.txt`, `drc.txt`) |

## 3. Testes

### T0: Testes unitários da lógica (Jean) ✅
- **Método:** `make test` roda no PC os testes de `controle.c` e `debounce.c`.
- **Critério:** 0 falhas. **Evidência:** `capturas/t0_testes_unitarios.txt`.

### T1: Tensão de alimentação com carga (Kelvin)
- **Método:** firmware rodando, LEDs acesos (PWM 100 %), medir 3V3 entre o pad 3V3 e GND.
- **Instrumento:** multímetro. **Critério:** 3,3 V ± 5 % (3,135 a 3,465 V).
- **Evidência:** `capturas/t1_3v3.jpg`.

### T2: Gravação via SWD (Jean)
- **Método:** `make flash` com ST-Link.
- **Critério:** saída do OpenOCD contém `Verified OK`. **Evidência:** `capturas/t2_flash.txt`.

### T3: Saídas digitais (Kelvin)
- **Método:** no GDB, escrever no BSRR: `set *(unsigned*)0x40010810 = 0x8` acende D2 (PA3);
  `= 0x80000` apaga. Repetir para PA2 (D1).
- **Critério:** cada LED obedece ao comando; corrente medida de acordo com o cálculo (D1 ≈ 1,5 mA, D2 ≈ 1,3 mA).
- **Evidência:** `capturas/t3_saidas.jpg` (foto ou print do GDB).

### T4: Entradas digitais e debounce (Kelvin)
- **Método:** (a) pressionar o botão + 20 vezes e ler `contagem_mais` no GDB; repetir para −.
  (b) osciloscópio ou analisador lógico em PA0, medindo a trepidação ao apertar.
- **Critério:** exatamente 20 eventos por botão; trepidação medida < 20 ms (tempo de debounce).
- **Evidência:** `capturas/t4_botao.png`.

### T5: Taxa do I2C (Jean)
- **Método:** analisador lógico em PB6/PB7 (SCL/SDA), medir a frequência do SCL durante um quadro.
- **Critério:** 100 kHz ± 10 %. **Evidência:** `capturas/t5_t6_i2c.png`.
- **Apoio:** `validacao/scripts/analisa_captura.py i2c captura.csv`.

### T6: Quadro I2C (Jean)
- **Método:** decodificador I2C do analisador lógico.
- **Critério:** `S 0x46 A` (comandos de início) e, na leitura, `S 0x47 A MSB A LSB N P` (NACK do mestre no último byte).
- **Evidência:** `capturas/t5_t6_i2c.png`.

### T7: Período de leitura (Jean)
- **Método:** medir o intervalo entre dois quadros de leitura consecutivos.
- **Critério:** 200 ms ± 1 %. **Evidência:** `capturas/t7_periodo.png`.

### T8: Lux medido × referência (Jean)
- **Método:** três condições (sensor coberto, luz ambiente, lanterna a 20 cm), comparando `lux_atual`
  (GDB) com um luxímetro de referência (aplicativo de celular calibrado, se não houver instrumento).
- **Critério:** erro < 20 %. **Evidência:** tabela 5.1 do relatório e foto do luxímetro.

### T9: Controle liga/desliga com histerese (Jean)
- **Método:** variar a luz sobre o sensor e acompanhar `brilho_atual` e PA2.
- **Critério:** liga com `lux < limite`; desliga com `lux > limite + 20 lx`; sem oscilação entre os dois.
- **Evidência:** `capturas/t9_controle.png`.

### T10: Ajuste do limite (Jean)
- **Método:** apertar + e − repetidamente, lendo `limite_lux`.
- **Critério:** passo de 50 lx; satura em 50 e em 1000 lx. **Evidência:** print do GDB.

### T11: Falha do sensor (Jean)
- **Método:** desconectar o BH1750 com o sistema rodando e reconectar depois.
- **Critério:** LED de status a 5 Hz, luz em 100 %, `estado_app = APP_ERRO_SENSOR`; ao reconectar,
  retoma sozinho (anotar o tempo). **Evidência:** `capturas/t11_falha.png`.

### T12: PWM (Jean)
- **Método:** analisador lógico em PA2.
- **Critério:** frequência 1 kHz ± 1 %; duty igual a `brilho_atual` ± 2 pontos percentuais.
- **Evidência:** `capturas/t12_pwm.png`.

### T13: Sessão de GDB (Jean)
- **Método:** seguir o [roteiro](depuracao-gdb.md): breakpoint, `bt`, registradores e variáveis.
- **Critério:** registradores iguais à tabela "Valores esperados". **Evidência:** `capturas/t13_gdb.txt` (log da sessão).

### T14: ERC e DRC no KiCad (Kelvin)
- **Método:** ERC no esquemático e DRC no layout, com as regras da fabricante.
- **Critério:** 0 erros (avisos justificados por escrito). **Evidência:** `capturas/erc.rpt`, `capturas/drc.rpt`.

## 4. Repetição na placa final

Quando a placa do Kelvin estiver montada (ou, se não for fabricada, validada apenas no projeto),
repetir T3, T5, T7 e T12 nela e anotar diferenças em relação à protoboard (por exemplo,
tempo de subida do I2C com o layout real).
