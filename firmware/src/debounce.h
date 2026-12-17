/**
 * @file    debounce.h
 * @brief   Debounce por software com contador de amostras estáveis.
 *
 * Amostragem a cada 1 ms (SysTick). Uma mudança de nível só é aceita depois
 * de DEBOUNCE_MS amostras seguidas iguais. Chaves tácteis como a B3F-1000
 * trepidam tipicamente 1 a 5 ms (datasheet Omron: bounce <= 5 ms), então
 * 20 ms dão margem de 4x sem atraso perceptível ao usuário.
 *
 * Módulo puro (sem registradores): testado no host em firmware/test.
 */
#ifndef DEBOUNCE_H
#define DEBOUNCE_H

#include <stdint.h>

typedef struct {
    uint8_t estavel;    /* último nível aceito (0 ou 1)        */
    uint8_t contador;   /* amostras seguidas diferentes dele   */
} debounce_t;

static inline void debounce_inicia(debounce_t *d, uint8_t nivel_inicial)
{
    d->estavel = nivel_inicial ? 1U : 0U;
    d->contador = 0;
}

/**
 * Converte o nível lido no pino em "apertado" (1) ou "solto" (0).
 * @param nivel_ativo nível do pino com o botão apertado (0 = ativo em nível baixo).
 */
static inline uint8_t debounce_nivel_para_apertado(uint8_t nivel, uint8_t nivel_ativo)
{
    return ((nivel ? 1U : 0U) == (nivel_ativo ? 1U : 0U)) ? 1U : 0U;
}

/**
 * Processa uma amostra.
 * @param amostra 1 = botão apertado, 0 = solto (quem chama já corrige a polaridade do hardware).
 * @return 1 apenas na amostra em que um pressionamento (0 -> 1) é aceito.
 */
uint8_t debounce_atualiza(debounce_t *d, uint8_t amostra, uint8_t amostras_estaveis);

#endif
