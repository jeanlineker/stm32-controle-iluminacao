/**
 * @file    clock.h
 * @brief   Configuração da árvore de clock: HSE 8 MHz -> PLL x9 -> 72 MHz.
 */
#ifndef CLOCK_H
#define CLOCK_H

#include <stdint.h>

/**
 * Configura SYSCLK = 72 MHz, AHB = 72 MHz, APB1 = 36 MHz, APB2 = 72 MHz.
 * @return 0 se o PLL travou com o HSE; -1 se o HSE não partiu e o sistema
 *         continua no HSI de 8 MHz (situação de falha registrada pela app).
 */
int clock_inicia_72mhz(void);

/** Frequência atual do núcleo em Hz (72 MHz ou 8 MHz em caso de falha). */
uint32_t clock_sysclk_hz(void);

#endif
