/**
 * @file    systick.c
 * @brief   SysTick: LOAD = HCLK/1000 - 1 -> 72 000 - 1 a 72 MHz (PM0056 4.5).
 */
#include "systick.h"
#include "stm32f103.h"

static volatile uint32_t ticks_ms;

void systick_inicia(uint32_t hclk_hz)
{
    SYSTICK->LOAD = (hclk_hz / 1000UL) - 1UL;   /* contador de 24 bits */
    SYSTICK->VAL  = 0;
    SYSTICK->CTRL = SYSTICK_CTRL_CLKSOURCE | SYSTICK_CTRL_TICKINT
                  | SYSTICK_CTRL_ENABLE;
}

uint32_t systick_ms(void)
{
    return ticks_ms;   /* leitura de 32 bits é atômica no Cortex-M3 */
}

void systick_espera_ms(uint32_t ms)
{
    uint32_t inicio = ticks_ms;
    while ((uint32_t)(ticks_ms - inicio) < ms) {
    }
}

/* Rotina de interrupção: mínima de propósito. */
void SysTick_Handler(void)
{
    ticks_ms++;
}
