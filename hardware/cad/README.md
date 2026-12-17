# Sistema de iluminação automática — PCB Rev B

Projeto de placa de suporte (carrier) para o módulo STM32F103C8T6 Blue Pill e o sensor de iluminação BH1750 GY-302. Layout reconstruído/revisado a partir da PCB KiCad fornecida e da captura do esquemático Altium. Não constitui a versão nativa original do Altium.

## Abrir e editar

1. Extraia a pasta inteira, mantendo os arquivos e bibliotecas juntos.
2. Abra `Iluminacao_Automatica.kicad_pro` no KiCad 10.0.8 ou versão compatível. Abra os editores de esquemático e PCB a partir do projeto.
3. As bibliotecas de símbolos e footprints são locais e estão incluídas. Não é necessário instalar uma biblioteca externa para abrir o projeto.
4. Em PCB Editor, pressione B para atualizar a zona de GND se editar a placa. Execute DRC e reexporte todos os Gerbers e a furação após qualquer mudança.
5. Para reproduzir as verificações, no terminal desta pasta:
   ```
   kicad-cli sch erc --exit-code-violations -o Documentacao/ERC.txt Iluminacao_Automatica.kicad_sch
   kicad-cli pcb drc --schematic-parity --refill-zones --save-board --exit-code-violations -o Documentacao/DRC.txt Iluminacao_Automatica.kicad_pcb
   ```

## Entregáveis e fabricação

- CAD: .kicad_pro, .kicad_sch, .kicad_pcb, bibliotecas locais e tabelas.
- Documentacao/Esquematico.pdf e Layout.pdf: esquemático e layout (F.Cu, B.Cu, montagem).
- Documentacao/DRC.txt, DRC.json, ERC.txt: verificações executadas (0 violações, 0 conexões pendentes e 0 divergências de paridade; checks padrão ignorados são listados).
- Documentacao/BOM.csv: lista de materiais com referências, modelos de exemplo e links. Separador ponto e vírgula, UTF-8 BOM.
- Documentacao/Relatorio_Layout.pdf: critérios de projeto, resultados, limitações e verificações de montagem.
- Documentacao/Vista_3D.png, Vista_superior.png, Vista_inferior.png: renderizações do PCB sem componentes montados.
- Documentacao/Furacao.txt, mapas de furação e Netlist.xml: dados de apoio.
- Gerber/: 2 arquivos de cobre, 2 máscaras, 2 serigrafias, contorno, arquivos Excellon PTH e NPTH, e arquivo .gbrjob.

PCB FR-4 82 × 68 mm, 2 camadas, espessura proposta 1,6 mm, cobre nominal 1 oz, trilhas de 0,30 e 0,50 mm; regra mínima de 0,25 mm para largura/espaçamento. Plano GND em B.Cu. Fabricante de referência: [JLCPCB](https://jlcpcb.com/capabilities/Capabilities). O arquivo ZIP de Gerbers separado é destinado ao orçamento e à revisão DFM da fabricante. Não foi submetido pedido de fabricação.

## Pinagem e montagem

| Função | GPIO / pino U1 no esquema | J1 / periférico |
|---|---|---|
| SCL | PB6 / 14 | J1-3 |
| SDA | PB7 / 15 | J1-4 |
| Aumentar | PA0 / 25 | SW1 + R3 |
| Diminuir | PA1 / 26 | SW2 + R4 |
| PWM | PA2 / 27 | R5 + D1 (TIM2_CH3) |
| Status | PA3 / 28 | R6 + D2 |
| 3,3 V | 20 / 38 | J1-1 |
| GND | 19 / 39 / 40 | J1-2 / J1-5 (ADDR baixo) |

Os números U1 são próprios do símbolo do módulo, não do encapsulamento LQFP do STM32.
Botões ativos em nível baixo; LED PWM e status ativos em nível alto. A referência do sensor é o BH1750, não o VL53L0X.

## Verificações obrigatórias antes da fabricação

- Validar a pinagem do exemplar físico da Blue Pill e as dimensões da fileira, posição USB, SWD e altura e espaço dos conectores. O footprint usa 2 × 20 pinos, passo 2,54 mm e espaçamento entre fileiras de 15,24 mm.
- Conferir a ordem física do GY-302 e a compatibilidade com 3,3 V; o circuito espera VCC/GND/SCL/SDA/ADDR. A placa pressupõe o uso de soquetes compatíveis ou cabeçalhos alinhados.
- Verificar se o módulo BH1750 já contém pull-ups. R1/R2 são opcionais na montagem quando o módulo já fornece pull-ups adequados. Confirmar o tempo de subida real de SCL/SDA.
- Conferir o formato dos botões, LEDs, resistores, capacitor e encaixe das barras; o modelo de LED branco de referência pode ter brilho reduzido em 3,3 V.
- O regulador, desacoplamento do MCU, SWD, reset, boot e clock pertencem ao módulo Blue Pill. A PCB foi projetada para alimentação exclusivamente pelo USB do módulo.
- DRC/ ERC são verificações digitais. Não houve validação física, osciloscópio/analisador lógico, ensaio de continuidade, confirmação do fabricante ou fabricação. Firmware e relatório de medições não fazem parte deste pacote.
