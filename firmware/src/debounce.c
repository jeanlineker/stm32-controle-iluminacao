/**
 * @file    debounce.c
 */
#include "debounce.h"

uint8_t debounce_atualiza(debounce_t *d, uint8_t amostra, uint8_t amostras_estaveis)
{
    amostra = amostra ? 1U : 0U;

    if (amostra == d->estavel) {
        d->contador = 0;          /* trepidação: recomeça a contagem */
        return 0;
    }

    if (++d->contador < amostras_estaveis) {
        return 0;
    }

    d->estavel = amostra;
    d->contador = 0;
    return d->estavel;            /* 1 = borda de pressionamento aceita */
}
