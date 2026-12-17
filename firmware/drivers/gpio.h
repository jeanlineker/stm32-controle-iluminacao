/**
 * @file    gpio.h
 * @brief   Driver de GPIO por registradores (CRL/CRH, IDR, BSRR, BRR).
 *
 * No STM32F1 cada pino tem 4 bits de configuração: MODE[1:0] e CNF[1:0]
 * (RM0008, seção 9.2.1/9.2.2). Os valores abaixo já são o nibble completo
 * (CNF << 2 | MODE).
 */
#ifndef GPIO_H
#define GPIO_H

#include <stdint.h>
#include "stm32f103.h"

typedef enum {
    GPIO_ENTRADA_ANALOGICA   = 0x0, /* CNF=00 MODE=00                     */
    GPIO_ENTRADA_FLUTUANTE   = 0x4, /* CNF=01 MODE=00 (pull externo)      */
    GPIO_ENTRADA_PULL        = 0x8, /* CNF=10 MODE=00 (ODR escolhe up/down) */
    GPIO_SAIDA_PP_2MHZ       = 0x2, /* CNF=00 MODE=10                     */
    GPIO_SAIDA_OD_2MHZ       = 0x6, /* CNF=01 MODE=10                     */
    GPIO_ALT_PP_2MHZ         = 0xA, /* CNF=10 MODE=10 (ex.: saída de timer) */
    GPIO_ALT_OD_2MHZ         = 0xE  /* CNF=11 MODE=10 (ex.: I2C)          */
} gpio_modo_t;

/** Liga o clock do GPIOA, GPIOB e do AFIO no barramento APB2. */
void gpio_habilita_clocks(void);

/** Escreve o nibble de configuração do pino em CRL (0..7) ou CRH (8..15). */
void gpio_configura(GPIO_TypeDef *porta, uint32_t pino, gpio_modo_t modo);

static inline void gpio_liga(GPIO_TypeDef *porta, uint32_t pino)
{
    porta->BSRR = 1UL << pino;
}

static inline void gpio_desliga(GPIO_TypeDef *porta, uint32_t pino)
{
    porta->BRR = 1UL << pino;
}

static inline void gpio_alterna(GPIO_TypeDef *porta, uint32_t pino)
{
    /* BSRR: bits 0..15 ligam, 16..31 desligam — escrita única e atômica. */
    uint32_t ligado = porta->ODR & (1UL << pino);
    porta->BSRR = ligado ? (1UL << (pino + 16U)) : (1UL << pino);
}

static inline uint32_t gpio_le(const GPIO_TypeDef *porta, uint32_t pino)
{
    return (porta->IDR >> pino) & 1UL;
}

#endif
