/**
 * @file    gpio.c
 * @brief   Configuração de pinos escrevendo diretamente em CRL/CRH.
 */
#include "gpio.h"

void gpio_habilita_clocks(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN | RCC_APB2ENR_AFIOEN;
    (void)RCC->APB2ENR;   /* leitura de volta: garante o clock antes do 1º acesso */
}

void gpio_configura(GPIO_TypeDef *porta, uint32_t pino, gpio_modo_t modo)
{
    volatile uint32_t *reg = (pino < 8U) ? &porta->CRL : &porta->CRH;
    uint32_t desloc = (pino & 7U) * 4U;
    uint32_t valor = *reg;

    valor &= ~(0xFUL << desloc);
    valor |= ((uint32_t)modo & 0xFUL) << desloc;
    *reg = valor;
}
