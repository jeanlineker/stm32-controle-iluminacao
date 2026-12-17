/**
 * @file    clock.c
 * @brief   Clock de 72 MHz por acesso direto aos registradores do RCC.
 *
 * Sequência (RM0008, seção 7.2):
 *  1. Liga o HSE (cristal de 8 MHz do Blue Pill) e espera HSERDY.
 *  2. Ajusta a latência da Flash para 2 wait states (48 < SYSCLK <= 72 MHz)
 *     e liga o prefetch buffer.
 *  3. Prescalers: AHB /1, APB1 /2 (máx. 36 MHz), APB2 /1.
 *  4. PLL: fonte HSE, multiplicador x9 -> 72 MHz. Espera PLLRDY.
 *  5. Seleciona o PLL como SYSCLK e confirma em SWS.
 */
#include "clock.h"
#include "stm32f103.h"

#define HSE_TIMEOUT  0x20000UL

static uint32_t sysclk_hz = 8000000UL;   /* HSI após o reset */

int clock_inicia_72mhz(void)
{
    uint32_t espera;

    RCC->CR |= RCC_CR_HSEON;
    for (espera = 0; (RCC->CR & RCC_CR_HSERDY) == 0U; espera++) {
        if (espera > HSE_TIMEOUT) {
            RCC->CR &= ~RCC_CR_HSEON;
            return -1;                      /* segue no HSI de 8 MHz */
        }
    }

    FLASH->ACR = FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY_2;

    RCC->CFGR = RCC_CFGR_HPRE_DIV1 | RCC_CFGR_PPRE1_DIV2 | RCC_CFGR_PPRE2_DIV1
              | RCC_CFGR_PLLSRC_HSE | RCC_CFGR_PLLMUL9;

    RCC->CR |= RCC_CR_PLLON;
    while ((RCC->CR & RCC_CR_PLLRDY) == 0U) {
    }

    RCC->CFGR |= RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS_Msk) != RCC_CFGR_SWS_PLL) {
    }

    sysclk_hz = 72000000UL;
    return 0;
}

uint32_t clock_sysclk_hz(void)
{
    return sysclk_hz;
}
