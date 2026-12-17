/**
 * @file    systick.h
 * @brief   Base de tempo de 1 ms com o SysTick do Cortex-M3.
 */
#ifndef SYSTICK_H
#define SYSTICK_H

#include <stdint.h>

/** Programa o SysTick para interromper a cada 1 ms. */
void systick_inicia(uint32_t hclk_hz);

/** Milissegundos desde a inicialização (estoura em ~49 dias). */
uint32_t systick_ms(void);

/** Espera ativa (usar só na inicialização). */
void systick_espera_ms(uint32_t ms);

#endif
