/**
 * @file    tim.h
 * @brief   Timers: TIM2 gera o PWM do LED de iluminação (PA2 = TIM2_CH3)
 *          e TIM3 gera a interrupção periódica de leitura do sensor.
 */
#ifndef TIM_H
#define TIM_H

#include <stdint.h>

/** TIM2_CH3 em PWM modo 1, 1 kHz, resolução de 0,1 % (ARR = 999). */
void tim2_pwm_inicia(void);

/** Ajusta o brilho do LED de iluminação em % (0 a 100). */
void tim2_pwm_brilho(uint8_t porcento);

/** TIM3 com interrupção de update a cada `periodo_ms` (até 6553 ms). */
void tim3_periodico_inicia(uint32_t periodo_ms);

/**
 * Retorna 1 (e limpa o pedido) se o TIM3 sinalizou um novo período desde
 * a última chamada. A ISR só levanta a flag; o trabalho fica no laço principal.
 */
uint32_t tim3_consome_evento(void);

#endif
