# Hardware: cálculos e decisões de projeto

Placa de suporte (shield de 2 camadas, 82 × 68 mm) para o Blue Pill STM32F103C8T6 e o sensor BH1750
(GY-302). Projeto KiCad em [`cad/`](cad/README.md), PDFs em [`pdf/`](pdf/), Gerber em [`gerber/`](gerber/),
BOM em [`bom.csv`](bom.csv).

> **Status:** os valores marcados com *(confirmar)* vêm de valores típicos de datasheet ou de estimativa e devem
> ser conferidos com o componente real. As medições da placa montada (teste T1) entram na seção 6.

## 1. Alimentação

A placa é alimentada **somente pelo USB do Blue Pill** (5 V). O regulador de 3,3 V, o desacoplamento do MCU, o
cristal, o reset e o boot estão no módulo. A placa de suporte usa a linha 3V3 (pinos 20 e 38 do módulo) para o sensor,
as pull-ups do I2C e os botões. Nunca alimentar por duas fontes ao mesmo tempo.

## 2. Cálculos

### 2.1 Consumo na linha de 3,3 V (pior caso)

| Carga | Fórmula / fonte | Corrente |
|---|---|---|
| STM32F103 a 72 MHz, periféricos ligados | DS5319, consumo em *run mode* (típico) *(confirmar)* | 36 mA |
| BH1750 | datasheet ROHM, I_CC típico | 0,12 mA |
| LED D1 branco (PWM 100 %) | (3,3 − Vf) / R5 = (3,3 − 3,0) / 330 Ω, com Vf = 3,0 V *(confirmar)* | 0,9 mA |
| LED D2 verde | (3,3 − Vf) / R6 = (3,3 − 2,2) / 1 kΩ, com Vf = 2,2 V *(confirmar)* | 1,1 mA |
| Pull-ups do I2C (R1, R2), as duas linhas em nível baixo | 2 × 3,3 V / 4,7 kΩ | 1,4 mA |
| Botões (R3, R4), os dois apertados | 2 × 3,3 V / 10 kΩ | 0,66 mA |
| LED de energia do Blue Pill | estimativa *(confirmar na variante comprada)* | 1 mA |
| **Total (pior caso)** | soma | **≈ 41 mA** |

Com margem de 10 %, usar **≈ 45 mA**. O limite da porta USB é 500 mA, e o regulador do módulo (tipicamente 800 mA,
*confirmar*) trabalha com folga de mais de 10×.

### 2.2 Potência no regulador do módulo (LDO)

- Corrente de repouso do LDO estimada em 5 mA *(confirmar)*, então a corrente de entrada é I_5V ≈ 41 + 5 = **46 mA**.
- Dissipação: P = (5 V − 3,3 V) × 41 mA + 5 V × 5 mA ≈ 70 mW + 25 mW = **≈ 95 mW**. Com R_θJA ≈ 90 °C/W (encapsulamento
  SOT-223 típico), a elevação é de cerca de 9 °C: sem problema térmico.

### 2.3 Queda de tensão

**Na trilha de +3V3** (resistência R = ρ · L / (w · t)):

- ρ = 1,72 × 10⁻⁸ Ω·m, espessura t = 35 µm (cobre de 1 oz), largura w = 0,50 mm.
- Comprimento do trecho mais longo, do pino do módulo até J1/R1: **L ≈ 80 mm** *(confirmar medindo no KiCad)*.
- R = 1,72 × 10⁻⁸ × 0,080 / (0,50 × 10⁻³ × 35 × 10⁻⁶) ≈ **0,079 Ω**.
- A corrente que passa por essa trilha é só a da placa de suporte (sensor, pull-ups, botões), cerca de 2,2 mA; o MCU está
  dentro do módulo. Queda: ΔV = 2,2 mA × 0,079 Ω ≈ **0,17 mV**.
- Mesmo supondo, por exagero, os 43 mA totais passando por ela: ΔV ≈ **3,4 mV (0,1 %)**.

**No cabo USB:** resistência típica de 0,1 a 0,3 Ω *(usar 0,2 Ω; confirmar com o cabo usado)*: ΔV = 46 mA × 0,2 Ω ≈ **9 mV**.
Como o LDO regula a saída, só importa que a entrada fique acima de 3,3 V + queda de dropout (≈ 1,1 V), isto é, ≥ 4,4 V.
A tensão de entrada fica em torno de 4,99 V: margem de mais de 0,5 V.

**Plano de GND (B.Cu):** cobre contínuo de 35 µm, resistência desprezível (da ordem de miliohms): queda < 0,1 mV.

**Critério de aceitação:** 3,3 V ± 5 % (3,135 a 3,465 V) nos pinos do sensor, medido em T1.

### 2.4 Pull-ups do I2C (R1 e R2)

- Limite inferior (corrente de dreno de 3 mA, V_OL = 0,4 V): R_min = (3,3 − 0,4) / 3 mA ≈ **0,97 kΩ**.
- Limite superior (modo padrão, t_r ≤ 1 µs): R_max = t_r / (0,8473 × C_b). Para C_b = 100 pF, R_max ≈ **11,8 kΩ**.
- Escolha: **4,7 kΩ**. t_r = 0,8473 × 4,7 kΩ × 100 pF ≈ **0,40 µs**. A capacitância máxima do barramento para
  t_r = 1 µs é C_b = 1 µs / (0,8473 × 4,7 kΩ) ≈ **251 pF**.
- Se o GY-302 já traz pull-ups (em geral 10 kΩ), o conjunto fica em 4,7 kΩ ∥ 10 kΩ ≈ 3,2 kΩ, que ainda está na faixa
  válida (> 0,97 kΩ; corrente de dreno de 1,0 mA). Nesse caso R1 e R2 podem ficar sem montar (DNP).
- A capacitância real e o tempo de subida serão medidos com o analisador lógico/osciloscópio (T5 e T6).

### 2.5 LEDs

| LED | Resistor | Vf (confirmar) | Corrente | Limite do pino |
|---|---|---|---|---|
| D1 branco (PWM, PA2) | R5 = 330 Ω | 3,0 V | 0,9 mA | 25 mA por pino |
| D2 verde (status, PA3) | R6 = 1 kΩ | 2,2 V | 1,1 mA | 25 mA por pino |

**Atenção:** a 3,3 V a folga em D1 é pequena. Com Vf entre 3,0 e 3,2 V a corrente fica entre 0,9 e 0,3 mA e o LED pode
ficar **fraco**. A BOM já pede para verificar o brilho. Se ficar fraco, reduzir R5 (por exemplo, para uma corrente
de 3 mA com Vf = 3,0 V, R5 = 0,3 V / 3 mA = 100 Ω) ou acionar o LED por um transistor.

### 2.6 Botões

Pull-up de 10 kΩ para 3,3 V e botão ligado ao GND: **ativos em nível baixo**. Corrente com o botão apertado: 3,3 V / 10 kΩ = 0,33 mA.
Debounce por software (20 ms), porque a chave Omron B3F tem trepidação de até 5 ms (datasheet).

## 3. Proteção das entradas e saídas *(decisão do Kelvin: preencher)*

O enunciado pede proteção "conforme a necessidade". Registrar aqui o que foi feito ou a justificativa:

| Ponto | Risco | Decisão |
|---|---|---|
| PA0/PA1 (botões) | ESD ao tocar; contato mecânico | ⬜ Sugestão: resistor série de 1 kΩ + 100 nF para GND, ou justificar por que não é necessário |
| PB6/PB7 (I2C, J1) | ESD e cabo até o módulo | ⬜ Sugestão: resistor série de 100 Ω ou matriz TVS de baixa capacitância; ou justificar (módulo encaixado direto na placa) |
| PA2/PA3 (LEDs) | Sobrecorrente | Protegidos por R5 e R6 (≤ 1,1 mA, muito abaixo de 25 mA) |
| 3V3 / 5 V | Inversão de polaridade, curto | Alimentação só pelo USB do módulo, que já tem regulador; sem segunda fonte |

## 4. Regras da fabricante (JLCPCB) e DRC

Resumo dos parâmetros do projeto: FR-4 de 1,6 mm, 1 oz; trilhas de 0,30 mm (sinais) e 0,50 mm (alimentação); folga mínima de
0,25 mm (a fábrica aceita ≥ 0,10 mm); cobre a 0,50 mm da borda; via de sinal Ø 0,80 / furo 0,30 mm; furos metalizados de 0,90 e
1,00 mm; 4 furos de montagem de 3,2 mm; distância furo–furo ≥ 0,45 mm. ERC e DRC do KiCad 10.0.8 sem erros
(`../docs/capturas/erc.txt`, `drc.txt`, `drc.json`). Detalhes no [relatório de layout](pdf/Relatorio_Layout.pdf).

## 5. Montagem e conferências antes de energizar

1. Conferir com paquímetro as duas fileiras de 20 pinos da Blue Pill (2,54 mm de passo e 15,24 mm entre fileiras) e a posição do USB.
2. Conferir a ordem dos pinos do GY-302: VCC, GND, SCL, SDA, ADDR (ADDR em GND, endereço 0x23).
3. Continuidade de GND e ausência de curto entre 3V3 e GND.
4. Polaridade dos LEDs (K = cátodo) e contatos dos botões (por continuidade).
5. Alimentar somente pelo USB do Blue Pill.

## 6. Medições na placa montada *(preencher no T1)*

| Medida | Esperado | Obtido |
|---|---|---|
| Tensão 3V3 no J1 com o firmware rodando e D1 em 100 % | 3,3 V ± 5 % | ⬜ ___ V |
| Corrente total em 3V3 (multímetro em série) | ≈ 41 mA (≤ 45 mA) | ⬜ ___ mA |
| Tensão de 5 V no USB | ≈ 4,9 a 5,1 V | ⬜ ___ V |
| Corrente do LED D1 e brilho visível | ≈ 0,9 mA, brilho suficiente | ⬜ ___ mA |
| Tempo de subida de SCL/SDA | < 1 µs | ⬜ ___ µs |
