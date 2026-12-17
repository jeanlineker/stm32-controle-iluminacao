/**
 * @file    controle.c
 */
#include "controle.h"
#include "config.h"

void controle_inicia(controle_t *c)
{
    c->limite_lux = LIMITE_INICIAL_LUX;
    c->luz_ligada = 0;
    c->brilho_pct = 0;
    c->falha_sensor = 0;
}

void controle_ajusta_limite(controle_t *c, int32_t direcao)
{
    if (direcao > 0) {
        c->limite_lux = (c->limite_lux + LIMITE_PASSO_LUX > LIMITE_MAX_LUX)
                      ? LIMITE_MAX_LUX
                      : (uint16_t)(c->limite_lux + LIMITE_PASSO_LUX);
    } else if (direcao < 0) {
        c->limite_lux = (c->limite_lux < LIMITE_MIN_LUX + LIMITE_PASSO_LUX)
                      ? LIMITE_MIN_LUX
                      : (uint16_t)(c->limite_lux - LIMITE_PASSO_LUX);
    }
}

static uint8_t calcula_brilho(uint32_t lux, uint32_t limite)
{
    if (lux >= limite) {
        return BRILHO_MIN_PCT;            /* dentro da histerese */
    }
    return (uint8_t)(BRILHO_MIN_PCT
                     + ((100U - BRILHO_MIN_PCT) * (limite - lux)) / limite);
}

void controle_atualiza(controle_t *c, uint32_t lux)
{
    c->falha_sensor = 0;

    if (!c->luz_ligada && lux < c->limite_lux) {
        c->luz_ligada = 1;
    } else if (c->luz_ligada && lux > (uint32_t)c->limite_lux + HISTERESE_LUX) {
        c->luz_ligada = 0;
    }

    c->brilho_pct = c->luz_ligada ? calcula_brilho(lux, c->limite_lux) : 0U;
}

void controle_falha(controle_t *c)
{
    c->falha_sensor = 1;
    c->luz_ligada = 1;
    c->brilho_pct = BRILHO_FALHA_PCT;
}
