/**
 * @file    tim.c
 * @brief   TIM2 (PWM) e TIM3 (base de tempo) por registradores.
 *
 * Clock dos timers do APB1 = 72 MHz (APB1 /2 -> timers x2, RM0008 7.2).
 *
 * TIM2 (PWM):   PSC = 71   -> 1 MHz;   ARR = 999  -> 1 kHz
 *               CCR3 = brilho% x 10   (PWM modo 1: saída alta enquanto CNT < CCR3)
 * TIM3 (200 ms): PSC = 7199 -> 10 kHz; ARR = 1999 -> 200 ms
 */
#include "tim.h"
#include "gpio.h"
#include "config.h"
#include "stm32f103.h"

#define TIM2_PSC   ((TIMCLK_APB1_HZ / 1000000UL) - 1UL)                 /* 71  */
#define TIM2_ARR   ((1000000UL / PWM_FREQ_HZ) - 1UL)                    /* 999 */
#define TIM3_PSC   ((TIMCLK_APB1_HZ / 10000UL) - 1UL)                   /* 7199 */

static volatile uint32_t tim3_eventos;

void tim2_pwm_inicia(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;

    gpio_configura(GPIOA, PINO_LED_LUZ, GPIO_ALT_PP_2MHZ);   /* PA2 = TIM2_CH3 */

    TIM2->PSC  = TIM2_PSC;
    TIM2->ARR  = TIM2_ARR;
    TIM2->CCR3 = 0;
    TIM2->CCMR2 = (TIM2->CCMR2 & ~TIM_CCMR2_OC3M_Msk) | TIM_CCMR2_OC3M_PWM1
                | TIM_CCMR2_OC3PE;
    TIM2->CCER |= TIM_CCER_CC3E;
    TIM2->CR1  |= TIM_CR1_ARPE;
    TIM2->EGR   = TIM_EGR_UG;          /* carrega PSC/ARR/CCR3 dos shadows */
    TIM2->CR1  |= TIM_CR1_CEN;
}

void tim2_pwm_brilho(uint8_t porcento)
{
    if (porcento > 100U) {
        porcento = 100U;
    }
    /* 100 % -> CCR3 = ARR + 1 = 1000: saída sempre alta. */
    TIM2->CCR3 = ((uint32_t)porcento * (TIM2_ARR + 1UL)) / 100UL;
}

void tim3_periodico_inicia(uint32_t periodo_ms)
{
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;

    TIM3->PSC  = TIM3_PSC;                   /* 10 kHz -> 0,1 ms por contagem */
    TIM3->ARR  = (periodo_ms * 10UL) - 1UL;  /* 200 ms -> 1999               */
    TIM3->EGR  = TIM_EGR_UG;
    TIM3->SR   = 0;                          /* UG também levanta UIF        */
    TIM3->DIER = TIM_DIER_UIE;

    nvic_prioridade(TIM3_IRQn, 2);
    nvic_habilita(TIM3_IRQn);

    TIM3->CR1 |= TIM_CR1_CEN;
}

uint32_t tim3_consome_evento(void)
{
    uint32_t houve;

    desabilita_irq();
    houve = (tim3_eventos != 0U);
    tim3_eventos = 0;
    habilita_irq();
    return houve;
}

void TIM3_IRQHandler(void)
{
    if (TIM3->SR & TIM_SR_UIF) {
        TIM3->SR = ~TIM_SR_UIF;   /* rc_w0: escrever 0 só no bit UIF */
        tim3_eventos++;
    }
}
