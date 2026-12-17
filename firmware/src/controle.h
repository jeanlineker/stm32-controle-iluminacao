/**
 * @file    controle.h
 * @brief   Lógica de controle da iluminação (independente do hardware).
 *
 * Regras:
 *  - Liga a iluminação quando lux < limite.
 *  - Desliga quando lux > limite + histerese (evita oscilação no limite).
 *  - Ligada, o brilho cresce quanto mais escuro estiver:
 *        brilho = BRILHO_MIN + (100 - BRILHO_MIN) x (limite - lux) / limite
 *    (dentro da faixa de histerese fica em BRILHO_MIN).
 *  - Botões ajustam o limite em passos de LIMITE_PASSO_LUX, saturando em
 *    [LIMITE_MIN_LUX, LIMITE_MAX_LUX].
 *  - Falha do sensor: modo seguro, iluminação em BRILHO_FALHA_PCT.
 *
 * Módulo puro: testado no host em firmware/test.
 */
#ifndef CONTROLE_H
#define CONTROLE_H

#include <stdint.h>

typedef struct {
    uint16_t limite_lux;
    uint8_t  luz_ligada;
    uint8_t  brilho_pct;
    uint8_t  falha_sensor;
} controle_t;

void controle_inicia(controle_t *c);

/** direcao > 0 aumenta, direcao < 0 diminui o limite. */
void controle_ajusta_limite(controle_t *c, int32_t direcao);

/** Nova leitura válida do sensor: decide liga/desliga e brilho. */
void controle_atualiza(controle_t *c, uint32_t lux);

/** Leitura falhou: entra no modo seguro. */
void controle_falha(controle_t *c);

#endif
